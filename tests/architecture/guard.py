#!/usr/bin/env python3
# Architecture and task-scope guard for the five-module migration.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).

from __future__ import annotations

import argparse
import datetime as _dt
import fnmatch
import glob as _glob
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, Iterable, List, Optional, Sequence, Set, Tuple


MODEL = "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)"
HEADER_SUFFIXES = {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp", ".tpp", ".inc"}
SOURCE_SUFFIXES = HEADER_SUFFIXES | {".c", ".cc", ".cpp", ".cxx"}
SKIP_TREES = {"build", ".git", "_bmad", "_bmad-output", ".agents", ".claude", ".bmad-loop"}
EXCEPTION_MATCH_KEYS = {"rule", "target", "source", "destination", "path", "provider", "symbol", "module"}


def is_qt_header(name: str) -> bool:
    normalized = name.replace("\\", "/").lstrip("./")
    base = normalized.rsplit("/", 1)[-1]
    if normalized.lower().startswith("qt"):
        return True
    if base.endswith(".h") and base.startswith("q"):
        return True
    return re.match(r"^Q[A-Z]", base) is not None


def posix_rel(path: Path, root: Path) -> str:
    try:
        return path.resolve().relative_to(root.resolve()).as_posix()
    except Exception:
        try:
            return Path(os.path.relpath(path, root)).as_posix()
        except Exception:
            return path.as_posix()


def norm_rel(path: str) -> str:
    path = path.replace("\\", "/")
    parts: List[str] = []
    for part in path.split("/"):
        if part in ("", "."):
            continue
        if part == "..":
            if parts:
                parts.pop()
            else:
                parts.append("..")
        else:
            parts.append(part)
    return "/".join(parts) if parts else "."


def glob_match(path: str, pattern: str) -> bool:
    """Match a posix path against a glob where ** crosses directories."""
    path = path.replace("\\", "/")
    pattern = pattern.replace("\\", "/")
    regex: List[str] = ["^"]
    i = 0
    while i < len(pattern):
        c = pattern[i]
        if c == "*":
            if i + 1 < len(pattern) and pattern[i + 1] == "*":
                if i + 2 < len(pattern) and pattern[i + 2] == "/":
                    regex.append("(?:.*/)?")
                    i += 3
                else:
                    regex.append(".*")
                    i += 2
            else:
                regex.append("[^/]*")
                i += 1
        elif c == "?":
            regex.append("[^/]")
            i += 1
        else:
            regex.append(re.escape(c))
            i += 1
    regex.append("$")
    return re.match("".join(regex), path) is not None


def path_matches_any(path: str, patterns: Iterable[str]) -> bool:
    return any(glob_match(path, p) for p in patterns)


def violation(rule: str, *, target: Any = "", source: Any = "", destination: Any = "", detail: str = "", **extra: Any) -> Dict[str, Any]:
    item: Dict[str, Any] = {
        "rule": rule,
        "target": str(target),
        "source": str(source),
        "destination": str(destination),
        "detail": detail,
    }
    for key, value in extra.items():
        if value is not None:
            item[key] = str(value) if not isinstance(value, (list, dict, bool, int)) else value
    return item


def format_violation(v: Dict[str, Any]) -> str:
    detail = f" | {v['detail']}" if v.get("detail") else ""
    return (
        f"{v.get('rule', '')} | target={v.get('target', '')} | "
        f"source={v.get('source', '')} | destination={v.get('destination', '')}{detail}"
    )


# ---------------------------------------------------------------------------
# Allowlist / exceptions


def load_json(path: Path) -> Dict[str, Any]:
    with path.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def load_allowlist(path: Path) -> Dict[str, Any]:
    data = load_json(path)
    data["_path"] = str(path)
    return data


def _exception_rule_tokens(ex: Dict[str, Any]) -> Set[str]:
    return {part.strip() for part in str(ex.get("rule", "")).split("/") if part.strip()}


def _required_exception_fields(ex: Dict[str, Any], allowlist: Dict[str, Any]) -> List[str]:
    required_strings = ["id", "kind", "owner", "approved_by", "expires_on", "removal_trigger", "rule"]
    bad = [key for key in required_strings if not isinstance(ex.get(key), str) or not ex[key].strip()]
    match = ex.get("match")
    if not isinstance(match, dict) or not match:
        bad.append("match")
        return bad
    match_rules: Set[str] = set()
    match_sources: List[str] = []
    match_targets: List[str] = []
    match_valid = True
    for key, expected in match.items():
        if not isinstance(key, str) or key.strip() not in EXCEPTION_MATCH_KEYS:
            bad.append("match")
            match_valid = False
            break
        values = expected if isinstance(expected, list) else [expected]
        if not values or not all(isinstance(value, str) and value.strip() for value in values):
            bad.append("match")
            match_valid = False
            break
        if any("*" in value or "?" in value for value in values):
            bad.append("match")
            match_valid = False
            break
        if key == "rule":
            match_rules.update(str(value) for value in values)
        elif key == "source":
            match_sources.extend(str(value) for value in values)
        elif key == "target":
            match_targets.extend(str(value) for value in values)
    if "rule" not in match or not match_rules:
        bad.append("match")
    else:
        top_rules = _exception_rule_tokens(ex)
        if top_rules and not top_rules.issubset(match_rules):
            bad.append("match")
    if ex.get("kind") not in ("temporary-production-exception", "test-only-exception"):
        bad.append("kind")
    if ex.get("kind") == "test-only-exception" and match_valid:
        if not match_sources and not match_targets:
            bad.append("named source/target")
        production_targets, test_targets = _declared_target_kinds(allowlist)
        for source in match_sources:
            if not is_test_source_path(source, allowlist):
                bad.append(f"non-test source {source}")
        for target in match_targets:
            if target not in test_targets or target in production_targets:
                bad.append(f"non-test target {target}")
    return bad


def validate_allowlist_schema(allowlist: Dict[str, Any], allowlist_rel: str) -> List[Dict[str, Any]]:
    vs: List[Dict[str, Any]] = []
    def invalid(destination: str, detail: str) -> None:
        vs.append(violation("invalid-allowlist-schema", target="allowlist", source=allowlist_rel, destination=destination, detail=detail))
    schema = allowlist.get("schema")
    if isinstance(schema, bool) or schema != 1:
        invalid("schema", "schema must be version 1")
    if not isinstance(allowlist.get("owner"), str) or not allowlist["owner"].strip():
        invalid("owner", "owner must be a non-empty string")
    required_top_level = [
        "modules",
        "allowed_edges",
        "approved_exports",
        "approved_private_include_roots",
        "approved_compile_definitions",
        "approved_compile_features",
        "approved_compile_options",
        "required_test_suites",
        "exceptions",
    ]
    for key in required_top_level:
        if key not in allowlist:
            invalid(key, "required allowlist field is missing")
    modules = allowlist.get("modules")
    if not isinstance(modules, dict) or not modules:
        invalid("modules", "modules must be a non-empty object")
        modules = {}
    seen_targets: Dict[str, str] = {}
    seen_module_paths: Dict[str, str] = {}
    source_pattern_owners: Dict[str, str] = {}
    for mod_name, mod in modules.items():
        if not isinstance(mod, dict):
            invalid(f"modules.{mod_name}", "module must be an object")
            continue
        for key in ("path", "production_targets", "test_targets", "source_paths", "pure", "planned", "value_header_roots"):
            if key not in mod:
                invalid(f"modules.{mod_name}.{key}", "missing required module field")
        if "path" in mod and (not isinstance(mod["path"], str) or not mod["path"].strip()):
            invalid(f"modules.{mod_name}.path", "path must be a non-empty string")
        elif isinstance(mod.get("path"), str):
            path_value = mod["path"].strip().rstrip("/")
            if path_value in seen_module_paths:
                invalid(f"modules.{mod_name}.path", f"module path {path_value} is already declared by {seen_module_paths[path_value]}")
            else:
                seen_module_paths[path_value] = mod_name
        patterns = mod.get("source_paths")
        if isinstance(patterns, list):
            for pattern in patterns:
                if not isinstance(pattern, str) or not pattern.strip():
                    continue
                previous = source_pattern_owners.get(pattern)
                if previous is not None and previous != mod_name:
                    invalid(f"modules.{mod_name}.source_paths", f"source path glob {pattern} is also declared by {previous}")
                else:
                    source_pattern_owners[pattern] = mod_name
        for key in ("production_targets", "test_targets", "source_paths"):
            if key in mod and (not isinstance(mod[key], list) or not all(isinstance(v, str) and v.strip() for v in mod[key])):
                invalid(f"modules.{mod_name}.{key}", f"{key} must be a list of non-empty strings")
            elif key in ("production_targets", "test_targets") and isinstance(mod.get(key), list):
                for target in mod[key]:
                    if target in seen_targets:
                        invalid(f"modules.{mod_name}.{key}", f"target {target} is already declared by {seen_targets[target]}")
                    else:
                        seen_targets[target] = mod_name
        for key in ("public_header_roots", "value_header_roots", "internal_paths", "test_source_paths"):
            if key not in mod:
                continue
            value = mod[key]
            if not isinstance(value, list) or not all(isinstance(v, str) and v.strip() for v in value):
                invalid(f"modules.{mod_name}.{key}", f"{key} must be a list of non-empty strings")
                continue
            if key in ("public_header_roots", "value_header_roots"):
                for pattern in value:
                    prefix = pattern.split("*")[0].rstrip("/")
                    if not prefix or pattern.startswith(("*", "/")):
                        invalid(f"modules.{mod_name}.{key}", "header root globs need a non-empty literal path prefix")
        for key in ("pure", "planned"):
            if key in mod and not isinstance(mod[key], bool):
                invalid(f"modules.{mod_name}.{key}", f"{key} must be boolean")
    for mod_name, mod in modules.items():
        if not isinstance(mod, dict):
            continue
        for pattern in mod.get("source_paths", []) if isinstance(mod.get("source_paths"), list) else []:
            if not isinstance(pattern, str) or not pattern.strip():
                continue
            for other_name, other_path in seen_module_paths.items():
                if other_name != mod_name and path_matches_any(other_path, [pattern]):
                    invalid(f"modules.{mod_name}.source_paths", f"source path glob {pattern} overlaps module {other_name} path {other_path}")
    allowed_module_paths = {mod.get("path", "") for mod in modules.values() if isinstance(mod, dict)}
    edges = allowlist.get("allowed_edges")
    if not isinstance(edges, list):
        invalid("allowed_edges", "allowed_edges must be a list")
        edges = []
    seen_edges: Set[Tuple[Any, Any]] = set()
    for index, edge in enumerate(edges):
        if not isinstance(edge, dict):
            invalid(f"allowed_edges[{index}]", "edge must be an object")
            continue
        src, dst = edge.get("from"), edge.get("to")
        if src not in modules or dst not in modules:
            invalid(f"allowed_edges[{index}]", "edge endpoints must name declared modules")
        if (src, dst) in seen_edges:
            invalid(f"allowed_edges[{index}]", f"duplicate edge {src} -> {dst}")
        seen_edges.add((src, dst))
        if "visibility" in edge and edge["visibility"] not in ("private", "public"):
            invalid(f"allowed_edges[{index}].visibility", "visibility must be 'private' or 'public'")
    for key in ("approved_exports", "approved_private_include_roots"):
        value = allowlist.get(key, {})
        if not isinstance(value, dict) or not all(isinstance(k, str) and isinstance(v, list) and all(isinstance(p, str) and p.strip() for p in v) for k, v in value.items()):
            invalid(key, f"{key} must map target names to lists of non-empty paths")
            continue
        for target in value:
            if target not in seen_targets:
                invalid(f"{key}.{target}", f"{key} names an undeclared target")
    for key in ("approved_compile_definitions", "approved_compile_features", "approved_compile_options", "required_test_suites"):
        value = allowlist.get(key, [])
        if not isinstance(value, list) or not all(isinstance(item, str) and item.strip() for item in value):
            invalid(key, f"{key} must be a list of non-empty strings")
    if not isinstance(allowlist.get("exceptions", []), list):
        invalid("exceptions", "exceptions must be a list")
    return vs


def _exception_rules(ex: Dict[str, Any]) -> Set[str]:
    match = ex.get("match", {})
    if not isinstance(match, dict):
        return set()
    rules = match.get("rule")
    if isinstance(rules, list):
        return {str(rule) for rule in rules}
    if rules is None:
        return set()
    return {str(rules)}


def is_test_source_path(source: str, allowlist: Dict[str, Any]) -> bool:
    """Return whether a repository-relative source path is a test source."""
    raw = str(source or "").replace("\\", "/")
    if raw.startswith("/") or (len(raw) >= 2 and raw[1] == ":"):
        return False
    source = norm_rel(raw)
    if source == ".." or source.startswith("../"):
        return False
    if source.startswith("tests/"):
        return True
    for mod in allowlist.get("modules", {}).values():
        if not isinstance(mod, dict):
            continue
        patterns = mod.get("test_source_paths", [])
        if isinstance(patterns, list) and path_matches_any(source, patterns):
            return True
    return False


def _declared_target_kinds(allowlist: Dict[str, Any]) -> Tuple[Set[str], Set[str]]:
    production: Set[str] = set()
    test: Set[str] = set()
    for mod in allowlist.get("modules", {}).values():
        if not isinstance(mod, dict):
            continue
        production.update(str(t) for t in mod.get("production_targets", []) if isinstance(t, str))
        test.update(str(t) for t in mod.get("test_targets", []) if isinstance(t, str))
    return production, test


def is_test_consumer_violation(v: Dict[str, Any], allowlist: Dict[str, Any]) -> bool:
    """Classify a violation's consumer as test or production.

    A violation targets a test consumer when its target is a declared test
    target, or when the target is not a declared production target and its
    source is a test source. Unknown targets with production sources stay
    production so test-only exceptions never suppress them.
    """
    target = str(v.get("target") or "")
    production_targets, test_targets = _declared_target_kinds(allowlist)
    if target in test_targets:
        return True
    if target in production_targets:
        return False
    return is_test_source_path(str(v.get("source") or ""), allowlist)


def exception_kind_allows(ex: Dict[str, Any], v: Dict[str, Any], allowlist: Dict[str, Any]) -> bool:
    kind = ex.get("kind")
    is_test = is_test_consumer_violation(v, allowlist)
    if kind == "test-only-exception":
        return is_test
    if kind == "temporary-production-exception":
        return not is_test
    return False


def apply_exceptions(
    violations: List[Dict[str, Any]],
    allowlist: Dict[str, Any],
    today: _dt.date,
    allowlist_rel: str,
    active_rules: Optional[Set[str]] = None,
) -> List[Dict[str, Any]]:
    out: List[Dict[str, Any]] = []
    valid: List[Dict[str, Any]] = []
    exceptions = allowlist.get("exceptions", [])
    if not isinstance(exceptions, list):
        out.append(violation("unapproved-exception", target="allowlist", source=allowlist_rel, destination="exceptions", detail="exceptions must be a list"))
        exceptions = []

    seen_ids: Set[str] = set()
    for index, ex in enumerate(exceptions):
        if not isinstance(ex, dict):
            out.append(violation("unapproved-exception", target=f"exception[{index}]", source=allowlist_rel, destination="exceptions", detail="exception entry is not an object"))
            continue
        missing = _required_exception_fields(ex, allowlist)
        ex_id = str(ex.get("id", f"exception[{index}]"))
        if ex_id in seen_ids:
            missing.append("unique id")
        seen_ids.add(ex_id)
        approved_problem: Optional[str] = None
        expires: Optional[_dt.date] = None
        if missing:
            approved_problem = "missing or empty: " + ", ".join(missing)
        else:
            try:
                expires = _dt.date.fromisoformat(str(ex["expires_on"]))
            except Exception:
                approved_problem = f"invalid expires_on date: {ex.get('expires_on')!r}"
            if approved_problem is None and expires is not None:
                if expires < today:
                    out.append(violation(
                        "expired-exception",
                        target=ex_id,
                        source=allowlist_rel,
                        destination=ex.get("rule", ""),
                        detail=f"expired on {ex['expires_on']} (checked {today.isoformat()})",
                    ))
                    # Expired exceptions remain validated for reporting but must not grant access.
                    continue
        if approved_problem is not None:
            out.append(violation(
                "unapproved-exception",
                target=ex_id,
                source=allowlist_rel,
                destination=ex.get("rule", ""),
                detail=approved_problem,
            ))
            continue
        valid.append(ex)

    domain_valid = [
        ex for ex in valid
        if active_rules is None or (_exception_rules(ex) & active_rules)
    ]

    used: Set[str] = set()
    for v in violations:
        matched = None
        for ex in domain_valid:
            if exception_matches(ex, v, allowlist):
                matched = ex
                used.add(str(ex["id"]))
                break
        if matched:
            # Suppressed by an approved, current exception.
            continue
        out.append(v)

    for ex in domain_valid:
        if str(ex["id"]) not in used:
            out.append(violation(
                "unused-exception",
                target=ex["id"],
                source=allowlist_rel,
                destination=ex.get("rule", ""),
                detail="approved exception did not match any current violation",
            ))
    return out


def exception_matches(ex: Dict[str, Any], v: Dict[str, Any], allowlist: Dict[str, Any]) -> bool:
    if not exception_kind_allows(ex, v, allowlist):
        return False
    match = ex.get("match", {})
    if not isinstance(match, dict) or not match:
        return False
    for key, expected in match.items():
        actual = v.get(key)
        if isinstance(expected, list):
            if not any(_match_value(key, actual, item) for item in expected):
                return False
            continue
        if not _match_value(key, actual, expected):
            return False
    return True


def _match_value(key: str, actual: Any, expected: Any) -> bool:
    actual_text = str(actual) if actual is not None else None
    expected_text = str(expected)
    if key == "symbol":
        if actual_text == expected_text:
            return True
        return bool(actual_text and expected_text.startswith("chaos::") and actual_text.startswith(expected_text + "::"))
    if key == "destination" and expected_text.startswith("chaos::"):
        if actual_text == expected_text:
            return True
        return bool(actual_text and actual_text.startswith(expected_text + "::"))
    return actual_text == expected_text if isinstance(expected, str) else actual == expected


# ---------------------------------------------------------------------------
# Minimal CMake model


@dataclass
class Command:
    name: str
    args: List[str]
    file: Path
    line: int


@dataclass
class Target:
    name: str
    kind: str
    cmake_file: Path
    qt: bool = False
    sources: List[str] = field(default_factory=list)
    links: List[Tuple[str, str]] = field(default_factory=list)
    includes: List[Tuple[str, str]] = field(default_factory=list)
    compile_definitions: List[Tuple[str, str]] = field(default_factory=list)
    compile_features: List[Tuple[str, str]] = field(default_factory=list)
    compile_options: List[Tuple[str, str]] = field(default_factory=list)


@dataclass
class BuildModel:
    root: Path
    targets: Dict[str, Target] = field(default_factory=dict)
    tests: Set[str] = field(default_factory=set)
    qt_files: Dict[str, List[str]] = field(default_factory=dict)
    cmake_files: List[Path] = field(default_factory=list)
    aliases: Dict[str, str] = field(default_factory=dict)
    imported_locations: Dict[str, List[str]] = field(default_factory=dict)
    imported_links: Dict[str, List[str]] = field(default_factory=dict)
    imported_targets: Set[str] = field(default_factory=set)


def _strip_cmake_comments(text: str) -> str:
    result: List[str] = []
    i = 0
    n = len(text)
    in_quote = False
    escaped = False
    while i < n:
        char = text[i]
        if escaped:
            result.append(char)
            escaped = False
            i += 1
            continue
        if char == "\\":
            result.append(char)
            escaped = True
            i += 1
            continue
        if char == '"':
            in_quote = not in_quote
            result.append(char)
            i += 1
            continue
        if not in_quote and char == "#":
            bracket = re.match(r"#\[(=*)\[", text[i:])
            if bracket:
                close = "]" + bracket.group(1) + "]"
                j = text.find(close, i + bracket.end())
                j = n if j == -1 else j + len(close)
                segment = text[i:j]
                result.append("".join("\n" if ch == "\n" else " " for ch in segment))
                i = j
                continue
            j = text.find("\n", i)
            j = n if j == -1 else j
            result.append(" " * (j - i))
            i = j
            continue
        result.append(char)
        i += 1
    return "".join(result)


def _split_cmake_args(content: str) -> List[str]:
    args: List[str] = []
    current: List[str] = []
    in_quote = False
    escaped = False
    paren = 0
    had_token = False
    for char in content:
        if escaped:
            current.append(char)
            escaped = False
            had_token = True
            continue
        if char == "\\":
            current.append(char)
            escaped = True
            had_token = True
            continue
        if char == '"':
            in_quote = not in_quote
            if in_quote:
                had_token = True
            continue
        if not in_quote:
            if char == "(":
                paren += 1
                current.append(char)
                had_token = True
                continue
            if char == ")":
                if paren > 0:
                    paren -= 1
                    current.append(char)
                else:
                    current.append(char)
                had_token = True
                continue
            if char.isspace() and paren == 0:
                if had_token:
                    args.append("".join(current))
                    current = []
                    had_token = False
                continue
        current.append(char)
        had_token = True
    if had_token:
        args.append("".join(current))
    return args


def parse_cmake_commands(path: Path) -> List[Command]:
    text = _strip_cmake_comments(path.read_text(encoding="utf-8", errors="replace"))
    commands: List[Command] = []
    i = 0
    line = 1
    length = len(text)
    while i < length:
        char = text[i]
        if char == "\n":
            line += 1
            i += 1
            continue
        if char.isspace():
            i += 1
            continue
        start_line = line
        m = re.match(r"([A-Za-z_][A-Za-z0-9_]*)", text[i:])
        if not m:
            if char == "\n":
                line += 1
            i += 1
            continue
        name = m.group(1).lower()
        i += m.end()
        while i < length and text[i].isspace():
            if text[i] == "\n":
                line += 1
            i += 1
        if i >= length or text[i] != "(":
            continue
        i += 1
        depth = 1
        in_quote = False
        escaped = False
        start = i
        while i < length and depth > 0:
            c = text[i]
            if c == "\n":
                line += 1
            if escaped:
                escaped = False
                i += 1
                continue
            if c == "\\":
                escaped = True
                i += 1
                continue
            if c == '"':
                in_quote = not in_quote
                i += 1
                continue
            if not in_quote:
                if c == "(":
                    depth += 1
                elif c == ")":
                    depth -= 1
                    if depth == 0:
                        break
            i += 1
        content = text[start:i]
        if i < length and text[i] == ")":
            i += 1
        commands.append(Command(name=name, args=_split_cmake_args(content), file=path, line=start_line))
    return commands


class CMakeExecutor:
    def __init__(self, root: Path):
        self.root = root.resolve()
        self.model = BuildModel(root=self.root)
        self.globals: Dict[str, str] = {
            "PROJECT_SOURCE_DIR": str(self.root),
            "CMAKE_SOURCE_DIR": str(self.root),
            "PROJECT_BINARY_DIR": str(self.root / "build"),
            "CMAKE_BINARY_DIR": str(self.root / "build"),
            "CMAKE_PROJECT_NAME": "Chaos",
        }
        self.functions: Dict[str, Tuple[List[str], List[Command]]] = {}
        self.scopes: List[Dict[str, str]] = []
        self.processed: Set[Path] = set()
        self.current_file: Optional[Path] = None
        self.current_dir: Path = self.root
        self.global_definitions: List[str] = []
        self.global_options: List[str] = []
        self.global_includes: List[str] = []

    def lookup(self, name: str) -> str:
        for scope in reversed(self.scopes):
            if name in scope:
                return scope[name]
        if name in ("CMAKE_CURRENT_SOURCE_DIR", "CMAKE_CURRENT_LIST_DIR"):
            return str(self.current_dir)
        if name in self.globals:
            return self.globals[name]
        # Preserve unresolved variables so callers fail closed instead of
        # silently dropping a source, include root or link dependency.
        return "${" + name + "}"

    def expand(self, value: str) -> str:
        for _ in range(8):
            changed = False

            def replace(match: re.Match[str]) -> str:
                key = match.group(1)
                return self.lookup(key)

            new_value = re.sub(r"\$\{([^}]+)\}", replace, value)
            if new_value != value:
                changed = True
            value = new_value
            if not changed:
                break
        return value

    def expand_args(self, args: List[str]) -> List[str]:
        out: List[str] = []
        for arg in args:
            expanded = self.expand(arg)
            if ";" in expanded and ("${" in arg):
                out.extend(part for part in expanded.split(";") if part != "")
            else:
                out.append(expanded)
        return out

    def _unwrap_generator(self, arg: str) -> str:
        arg = arg.strip()
        for _ in range(4):
            unwrapped = re.sub(r"^\$<(?:BUILD_INTERFACE|INSTALL_INTERFACE|LINK_ONLY):(.*)>$", r"\1", arg)
            if unwrapped == arg:
                break
            arg = unwrapped
        return arg

    def norm_path_arg(self, arg: str, current_dir: Path) -> str:
        arg = self._unwrap_generator(arg)
        if not arg or "$<" in arg:
            return arg
        candidate = Path(arg)
        if not candidate.is_absolute():
            candidate = (current_dir / candidate)
        try:
            rel = candidate.resolve().relative_to(self.root)
            return rel.as_posix()
        except Exception:
            try:
                rel = Path(os.path.relpath(candidate, self.root)).as_posix()
                return norm_rel(rel)
            except Exception:
                return candidate.as_posix()

    def execute_file(self, path: Path) -> None:
        path = path.resolve()
        if not path.exists():
            return
        if path in self.processed:
            return
        self.processed.add(path)
        self.model.cmake_files.append(path)
        commands = parse_cmake_commands(path)
        old_file = self.current_file
        self.current_file = path
        self.execute(commands)
        self.current_file = old_file

    def set_var(self, var: str, value: str) -> None:
        if self.scopes:
            self.scopes[-1][var] = value
        else:
            self.globals[var] = value

    def execute(self, commands: List[Command]) -> None:
        index = 0
        while index < len(commands):
            cmd = commands[index]
            name = cmd.name
            self.current_dir = cmd.file.parent
            if name == "foreach":
                end_name = "endforeach"
                depth = 1
                body: List[Command] = []
                j = index + 1
                while j < len(commands):
                    n = commands[j].name
                    if n == "foreach":
                        depth += 1
                    elif n == end_name:
                        depth -= 1
                        if depth == 0:
                            break
                    body.append(commands[j])
                    j += 1
                args = self.expand_args(cmd.args)
                items: List[str] = []
                if args:
                    loop_var = args[0]
                    rest = args[1:]
                    if rest and rest[0] == "IN":
                        rest = rest[1:]
                        if rest and rest[0] == "LISTS":
                            for var_name in rest[1:]:
                                items.extend(part for part in self.lookup(var_name).split(";") if part)
                        else:
                            if rest and rest[0] == "ITEMS":
                                rest = rest[1:]
                            items.extend(rest)
                    elif rest and rest[0] == "RANGE":
                        numbers: List[int] = []
                        for value in rest[1:]:
                            try:
                                numbers.append(int(value))
                            except ValueError:
                                numbers.append(0)
                        if len(numbers) == 1:
                            start, stop, step = 0, numbers[0], 1
                        elif len(numbers) == 2:
                            start, stop, step = numbers[0], numbers[1], 1
                        elif len(numbers) >= 3:
                            start, stop, step = numbers[0], numbers[1], numbers[2] or 1
                        else:
                            start, stop, step = 0, -1, 1
                        if step > 0 and start <= stop:
                            items.extend(str(value) for value in range(start, min(stop, start + 10000) + 1, step))
                        elif step < 0 and start >= stop:
                            items.extend(str(value) for value in range(start, max(stop, start - 10000) - 1, step))
                    elif rest:
                        # Legacy foreach(<loop_var> <items>) form.
                        items.extend(rest)
                    for item in items:
                        scope: Dict[str, str] = {loop_var: item}
                        self.scopes.append(scope)
                        self.execute(body)
                        self.scopes.pop()
                index = j + 1
                continue
            if name in ("function", "macro"):
                end_name = "end" + name
                depth = 1
                body: List[Command] = []
                j = index + 1
                while j < len(commands):
                    n = commands[j].name
                    if n in ("function", "macro"):
                        depth += 1
                    elif n == end_name:
                        depth -= 1
                        if depth == 0:
                            break
                    body.append(commands[j])
                    j += 1
                args = self.expand_args(cmd.args)
                if args:
                    self.functions[args[0]] = (args[1:], body)
                index = j + 1
                continue
            if name in ("endfunction", "endmacro"):
                index += 1
                continue
            if name in self.functions:
                params, body = self.functions[name]
                args = self.expand_args(cmd.args)
                scope: Dict[str, str] = {}
                for p_index, param in enumerate(params):
                    scope[param] = args[p_index] if p_index < len(args) else ""
                rest = args[len(params):]
                if rest:
                    scope["ARGN"] = ";".join(rest)
                    scope["ARGC"] = str(len(args))
                self.scopes.append(scope)
                self.execute(body)
                self.scopes.pop()
                index += 1
                continue
            self.handle_command(cmd)
            index += 1

    def handle_command(self, cmd: Command) -> None:
        name = cmd.name
        self.current_dir = cmd.file.parent
        args = self.expand_args(cmd.args)
        file_rel = posix_rel(cmd.file, self.root)
        current_dir = cmd.file.parent

        if name == "set" and args:
            self.set_var(args[0], ";".join(args[1:]))
            return
        if name == "file" and args:
            action = args[0].upper()
            if action in ("GLOB", "GLOB_RECURSE") and len(args) >= 2:
                var_name = args[1]
                patterns: List[str] = []
                skip_next = False
                for token in args[2:]:
                    if skip_next:
                        skip_next = False
                        continue
                    if token in ("LIST_DIRECTORIES", "RELATIVE"):
                        skip_next = True
                        continue
                    if token == "CONFIGURE_DEPENDS":
                        continue
                    patterns.append(token)
                found_items: List[str] = []
                for pattern in patterns:
                    search = pattern if os.path.isabs(pattern) else os.path.join(str(current_dir), pattern)
                    for found in sorted(_glob.glob(search, recursive=(action == "GLOB_RECURSE"))):
                        found_items.append(self.norm_path_arg(found, self.root))
                self.set_var(var_name, ";".join(found_items))
                return
            return
        if name == "aux_source_directory" and len(args) >= 2:
            source_dir = Path(args[0])
            if not source_dir.is_absolute():
                source_dir = (current_dir / source_dir)
            found_items = []
            if source_dir.is_dir():
                for path in sorted(source_dir.iterdir()):
                    if path.is_file() and path.suffix in SOURCE_SUFFIXES:
                        found_items.append(self.norm_path_arg(str(path), self.root))
            self.set_var(args[1], ";".join(found_items))
            return
        if name == "option" and args:
            if args[0] not in self.globals and self.lookup(args[0]) == "":
                self.set_var(args[0], args[2] if len(args) > 2 else "ON")
            return
        if name == "list" and len(args) >= 2:
            action = args[0].upper()
            var = args[1]
            current = [part for part in self.lookup(var).split(";") if part]
            values = args[2:]
            if action == "APPEND":
                current.extend(values)
            elif action == "PREPEND":
                current = list(values) + current
            elif action == "REMOVE_ITEM":
                current = [part for part in current if part not in values]
            else:
                return
            self.set_var(var, ";".join(current))
            return
        if name == "include" and args:
            candidate = (current_dir / args[0]).resolve()
            if candidate.is_file():
                self.execute_file(candidate)
            return
        if name == "add_compile_definitions":
            self.global_definitions.extend(args)
            return
        if name == "add_compile_options":
            self.global_options.extend(args)
            return
        if name == "include_directories":
            for item in args:
                if item in ("BEFORE", "AFTER", "SYSTEM"):
                    continue
                self.global_includes.append(self.norm_path_arg(item, current_dir))
            return
        if name == "set_property" and len(args) >= 4 and args[0] == "TARGET" and "PROPERTY" in args:
            prop_index = args.index("PROPERTY")
            target_names = [
                item for item in args[1:prop_index]
                if item.upper() not in ("APPEND", "APPEND_STRING")
            ]
            if prop_index + 1 < len(args):
                prop = args[prop_index + 1].upper()
                values = args[prop_index + 2:]
                for target_name in target_names:
                    if prop in ("IMPORTED_LOCATION", "IMPORTED_IMPLIB") or prop.startswith(
                        ("IMPORTED_LOCATION_", "IMPORTED_IMPLIB_")
                    ):
                        self.model.imported_locations.setdefault(target_name, []).extend(values)
                    if prop == "INTERFACE_LINK_LIBRARIES" and target_name in self.model.imported_targets:
                        for value in values:
                            self._append_imported_links(target_name, value)
                    target = self.model.targets.get(target_name)
                    if target:
                        if prop == "INCLUDE_DIRECTORIES":
                            for item in values:
                                target.includes.append((self.norm_path_arg(item, current_dir), "PRIVATE"))
                        elif prop == "LINK_LIBRARIES":
                            for item in values:
                                target.links.append((self._unwrap_generator(item), "PRIVATE"))
                        elif prop == "SOURCES":
                            for item in values:
                                target.sources.append(self.norm_path_arg(item, current_dir))
            return
        if name == "set_target_properties" and len(args) >= 4 and "PROPERTIES" in args:
            prop_index = args.index("PROPERTIES")
            targets = args[:prop_index]
            prop_args = args[prop_index + 1:]
            for index in range(0, len(prop_args) - 1, 2):
                prop = prop_args[index].upper()
                value = prop_args[index + 1]
                for target_name in targets:
                    if prop in ("IMPORTED_LOCATION", "IMPORTED_IMPLIB") or prop.startswith(
                        ("IMPORTED_LOCATION_", "IMPORTED_IMPLIB_")
                    ):
                        self.model.imported_locations.setdefault(target_name, []).append(value)
                    if prop == "INTERFACE_LINK_LIBRARIES" and target_name in self.model.imported_targets:
                        self._append_imported_links(target_name, value)
            return
        if name == "add_subdirectory" and args:
            subdir = (current_dir / args[0]).resolve()
            cmake = subdir / "CMakeLists.txt"
            self.execute_file(cmake)
            return
        if name == "add_library" and args:
            target_name = args[0]
            upper_args = [item.upper() for item in args[1:]]
            if "ALIAS" in upper_args:
                if len(args) >= 3:
                    self.model.aliases[target_name] = args[2]
                return
            if "IMPORTED" in upper_args:
                self.model.imported_targets.add(target_name)
                return
            kind = args[1].upper() if len(args) > 1 and args[1].upper() in {"STATIC", "SHARED", "MODULE", "OBJECT", "INTERFACE"} else "STATIC"
            sources = args[2:] if len(args) > 2 and args[1].upper() in {"STATIC", "SHARED", "MODULE", "OBJECT", "INTERFACE"} else args[1:]
            self._add_target(target_name, kind, sources, current_dir, cmd.file)
            return
        if name in ("add_executable", "qt_add_executable") and args:
            target_name = args[0]
            upper_args = [item.upper() for item in args[1:]]
            if name == "add_executable" and "ALIAS" in upper_args:
                if len(args) >= 3:
                    self.model.aliases[target_name] = args[2]
                return
            if name == "add_executable" and "IMPORTED" in upper_args:
                self.model.imported_targets.add(target_name)
                return
            sources = args[1:]
            self._add_target(target_name, "EXECUTABLE", sources, current_dir, cmd.file)
            if name == "qt_add_executable":
                self.model.targets[target_name].qt = True
                self.model.qt_files.setdefault(file_rel, []).append(name)
            return
        if name == "target_sources" and args:
            target_name = args[0]
            target = self.model.targets.get(target_name)
            if target:
                for vis, item in self._visibility_items(args[1:]):
                    if item:
                        target.sources.append(self.norm_path_arg(item, current_dir))
            return
        if name == "target_link_libraries" and args:
            target_name = args[0]
            target = self.model.targets.get(target_name)
            if target:
                for vis, item in self._visibility_items(args[1:]):
                    item = self._unwrap_generator(item)
                    if item and item not in ("PRIVATE", "PUBLIC", "INTERFACE"):
                        target.links.append((item, vis))
            elif target_name in self.model.imported_targets:
                for vis, item in self._visibility_items(args[1:]):
                    item = self._unwrap_generator(item)
                    if item and item not in ("PRIVATE", "PUBLIC", "INTERFACE"):
                        self.model.imported_links.setdefault(target_name, []).append(item)
            return
        if name == "target_include_directories" and args:
            target_name = args[0]
            target = self.model.targets.get(target_name)
            if target:
                for vis, item in self._visibility_items(args[1:]):
                    if item:
                        target.includes.append((self.norm_path_arg(item, current_dir), vis))
            return
        if name == "target_compile_definitions" and args:
            target_name = args[0]
            target = self.model.targets.get(target_name)
            if target:
                for vis, item in self._visibility_items(args[1:]):
                    if item:
                        target.compile_definitions.append((self._unwrap_generator(item), vis))
            return
        if name == "target_compile_features" and args:
            target_name = args[0]
            target = self.model.targets.get(target_name)
            if target:
                for vis, item in self._visibility_items(args[1:]):
                    if item:
                        target.compile_features.append((self._unwrap_generator(item), vis))
            return
        if name == "target_compile_options" and args:
            target_name = args[0]
            target = self.model.targets.get(target_name)
            if target:
                for vis, item in self._visibility_items(args[1:]):
                    if item:
                        target.compile_options.append((self._unwrap_generator(item), vis))
            return
        if name == "add_test":
            expanded = args
            test_name = None
            for i, item in enumerate(expanded):
                if item == "NAME" and i + 1 < len(expanded):
                    test_name = expanded[i + 1]
                    break
                if item.startswith("NAME=") and len(item) > 5:
                    test_name = item[5:]
                    break
            if test_name is None and expanded and expanded[0] not in ("COMMAND", "WORKING_DIRECTORY", "CONFIGURATIONS"):
                # Legacy add_test(<name> <command> [<arg>...]) signature.
                test_name = expanded[0]
            if test_name:
                self.model.tests.add(test_name)
            return
        if name == "find_package" and args:
            if args[0].lower().startswith("qt"):
                self.model.qt_files.setdefault(file_rel, []).append(name + "(" + args[0] + ")")
            return
        if name.startswith("qt_") and name not in ("qt_add_executable",):
            self.model.qt_files.setdefault(file_rel, []).append(name)
            return

    def _add_target(self, name: str, kind: str, sources: List[str], current_dir: Path, file: Path) -> None:
        target = self.model.targets.get(name)
        if target is None:
            target = Target(name=name, kind=kind, cmake_file=file)
            self.model.targets[name] = target
        option_keywords = {"PRIVATE", "PUBLIC", "INTERFACE", "EXCLUDE_FROM_ALL", "WIN32", "MACOSX_BUNDLE", "IMPORTED", "ALIAS", "GLOBAL"}
        for source in sources:
            if not source or source.upper() in option_keywords:
                continue
            target.sources.append(self.norm_path_arg(source, current_dir))
        for definition in self.global_definitions:
            target.compile_definitions.append((self._unwrap_generator(definition), "PRIVATE"))
        for option in self.global_options:
            target.compile_options.append((self._unwrap_generator(option), "PRIVATE"))
        for include_dir in self.global_includes:
            target.includes.append((include_dir, "PRIVATE"))

    def _append_imported_links(self, target_name: str, value: str) -> None:
        for part in value.split(";"):
            part = self._unwrap_generator(part.strip())
            if part:
                self.model.imported_links.setdefault(target_name, []).append(part)

    def _visibility_items(self, args: List[str]) -> List[Tuple[str, str]]:
        out: List[Tuple[str, str]] = []
        vis = "PUBLIC"
        for item in args:
            if item in ("PRIVATE", "PUBLIC", "INTERFACE"):
                vis = item
            elif item in ("LINK_PRIVATE", "LINK_PUBLIC"):
                vis = "PRIVATE" if item == "LINK_PRIVATE" else "PUBLIC"
            else:
                out.append((vis, item))
        return out


def parse_build(root: Path) -> BuildModel:
    executor = CMakeExecutor(root)
    executor.execute_file(root / "CMakeLists.txt")
    return executor.model


# ---------------------------------------------------------------------------
# Graph/configure guard


def module_target_map(allowlist: Dict[str, Any]) -> Tuple[Dict[str, str], Dict[str, str]]:
    prod: Dict[str, str] = {}
    test: Dict[str, str] = {}
    for mod_name, mod in allowlist.get("modules", {}).items():
        for target in mod.get("production_targets", []):
            prod[target] = mod_name
        for target in mod.get("test_targets", []):
            test[target] = mod_name
    return prod, test


def module_primary_target(allowlist: Dict[str, Any], module_name: str) -> str:
    mod = allowlist.get("modules", {}).get(module_name, {})
    targets = mod.get("production_targets", [])
    return targets[0] if targets else module_name


def file_module(rel_path: str, allowlist: Dict[str, Any], is_test_hint: bool = False) -> Tuple[Optional[str], bool]:
    rel_path = rel_path.replace("\\", "/")
    while rel_path.startswith("./"):
        rel_path = rel_path[2:]
    # Test files map to the module directory they test.
    if rel_path.startswith("tests/"):
        parts = rel_path.split("/")
        if len(parts) >= 2:
            test_dir = parts[1]
            if test_dir in allowlist.get("modules", {}):
                return test_dir, True
            if test_dir == "architecture":
                return "integration", True
    for mod_name, mod in allowlist.get("modules", {}).items():
        patterns = list(mod.get("source_paths", []))
        if path_matches_any(rel_path, patterns):
            is_test = bool(mod.get("test_source_paths") and path_matches_any(rel_path, mod.get("test_source_paths", [])))
            return mod_name, is_test or is_test_hint
    return None, is_test_hint


def is_internal_path(rel_path: str, module_name: Optional[str], allowlist: Dict[str, Any]) -> bool:
    if module_name:
        mod = allowlist.get("modules", {}).get(module_name, {})
        patterns = list(mod.get("internal_paths", []))
        if patterns and path_matches_any(rel_path, patterns):
            return True
    return "/internal/" in f"/{rel_path}"


def _module_source_patterns(allowlist: Dict[str, Any], module_name: str) -> List[str]:
    return list(allowlist.get("modules", {}).get(module_name, {}).get("source_paths", []))


_SQLITE_PACKAGE_TARGET_RE = re.compile(r"^(?:sqlite|sqlite3)::sqlite3?$", re.IGNORECASE)
_SQLITE_LIBRARY_RE = re.compile(
    r"^(?:lib)?sqlite3(?:\.(?:so(?:\.[0-9]+)*|a|lib|dylib|dll|dll\.a))?$",
    re.IGNORECASE,
)


def unresolved_item_rule(item: str) -> Optional[str]:
    if "${" in item:
        return "unresolved-cmake-variable"
    if "$<" in item:
        return "unresolved-generator-expression"
    return None


def resolve_alias_chain(item: str, aliases: Dict[str, str]) -> List[str]:
    chain = [item]
    seen = {item}
    current = item
    while current in aliases:
        nxt = aliases[current]
        if not nxt or nxt in seen:
            break
        chain.append(nxt)
        seen.add(nxt)
        current = nxt
    return chain


def resolved_alias(item: str, aliases: Dict[str, str]) -> str:
    return resolve_alias_chain(item, aliases)[-1]


def is_sqlite_dependency(item: str) -> bool:
    name = item.strip()
    if not name:
        return False
    normalized = name.replace("\\", "/")
    base = normalized.rsplit("/", 1)[-1]
    lowered = normalized.lower()
    if lowered == "-lsqlite3":
        return True
    if _SQLITE_PACKAGE_TARGET_RE.match(name):
        return True
    if lowered in {"sqlite3-runtime", "sqlite3_runtime"}:
        return True
    return bool(_SQLITE_LIBRARY_RE.match(base))


def imported_dependency_inputs(
    item: str,
    aliases: Dict[str, str],
    imported_locations: Optional[Dict[str, List[str]]] = None,
    imported_links: Optional[Dict[str, List[str]]] = None,
) -> List[str]:
    locations = imported_locations or {}
    links = imported_links or {}
    inputs: List[str] = []
    seen: Set[str] = set()
    pending = list(resolve_alias_chain(item, aliases))
    while pending:
        candidate = pending.pop(0)
        if candidate in seen:
            continue
        seen.add(candidate)
        inputs.extend(locations.get(candidate, []))
        for link in links.get(candidate, []):
            inputs.append(link)
            pending.extend(resolve_alias_chain(link, aliases))
    return inputs


def sqlite_dependency_identity(
    item: str,
    aliases: Dict[str, str],
    imported_locations: Optional[Dict[str, List[str]]] = None,
    imported_links: Optional[Dict[str, List[str]]] = None,
    _seen: Optional[Set[str]] = None,
) -> Optional[Tuple[str, str]]:
    locations = imported_locations or {}
    links = imported_links or {}
    seen = set(_seen or set())
    chain = resolve_alias_chain(item, aliases)
    resolved = chain[-1]
    for candidate in reversed(chain):
        if candidate in seen:
            continue
        seen.add(candidate)
        if is_sqlite_dependency(candidate):
            return candidate, candidate
        for location in locations.get(candidate, []):
            if is_sqlite_dependency(location):
                return resolved, location
        for link in links.get(candidate, []):
            nested = sqlite_dependency_identity(link, aliases, locations, links, seen)
            if nested is not None:
                return nested
    return None


def graph_violations(root: Path, allowlist: Dict[str, Any], model: BuildModel) -> List[Dict[str, Any]]:
    allowlist = dict(allowlist)
    allowlist["_root"] = str(root)
    vs: List[Dict[str, Any]] = []
    prod_map, test_map = module_target_map(allowlist)
    all_known_targets = set(prod_map) | set(test_map)
    all_module_names = set(allowlist.get("modules", {}).keys())

    def rel(path: Path) -> str:
        return posix_rel(path, root)

    def cmake_rel(cmd_file: Path) -> str:
        return posix_rel(cmd_file, root)

    # Unknown targets and module assignment.
    for name, target in sorted(model.targets.items()):
        if name not in all_known_targets:
            vs.append(violation(
                "unknown-production-target",
                target=name,
                source=cmake_rel(target.cmake_file),
                destination=name,
                detail="target is not declared in the integration allowlist",
                path=name,
            ))
    for mod_name, mod in sorted(allowlist.get("modules", {}).items()):
        if mod.get("planned"):
            continue
        for key in ("production_targets", "test_targets"):
            for declared in mod.get(key, []):
                if declared not in model.targets:
                    vs.append(violation(
                        "missing-declared-target",
                        target=declared,
                        source="tests/architecture/allowlist.json",
                        destination=declared,
                        detail=f"allowlisted {key[:-1]} is not defined in the CMake model",
                        module=mod_name,
                        path=declared,
                    ))

    # Source ownership for production targets.
    for name, target in sorted(model.targets.items()):
        if name in test_map or name not in prod_map:
            continue
        mod_name = prod_map[name]
        patterns = _module_source_patterns(allowlist, mod_name)
        for source in target.sources:
            if not source or source.endswith("CMakeLists.txt"):
                continue
            unresolved_rule = unresolved_item_rule(source)
            if unresolved_rule:
                vs.append(violation(
                    unresolved_rule,
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=source,
                    detail="source entry contains an unresolved CMake variable or generator expression",
                    module=mod_name,
                ))
                continue
            if not path_matches_any(source, patterns):
                vs.append(violation(
                    "foreign-implementation-source",
                    target=name,
                    source=source,
                    destination=source,
                    detail=f"source is not owned by module {mod_name}",
                    module=mod_name,
                    path=source,
                ))

    # Source ownership for test targets.
    for name, target in sorted(model.targets.items()):
        if name in prod_map or not (name in test_map or cmake_rel(target.cmake_file).startswith("tests/")):
            continue
        mod_name = test_map.get(name) or file_module(cmake_rel(target.cmake_file), allowlist)[0]
        if not mod_name or mod_name not in allowlist.get("modules", {}):
            continue
        mod_cfg = allowlist["modules"][mod_name]
        allowed_patterns = list(mod_cfg.get("source_paths", [])) + list(mod_cfg.get("test_source_paths", [])) + [f"tests/{mod_name}/**"]
        for source in target.sources:
            if not source or source.endswith("CMakeLists.txt"):
                continue
            unresolved_rule = unresolved_item_rule(source)
            if unresolved_rule:
                vs.append(violation(
                    unresolved_rule,
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=source,
                    detail="test target source entry contains an unresolved CMake variable or generator expression",
                    module=mod_name,
                ))
                continue
            if not path_matches_any(source, allowed_patterns):
                vs.append(violation(
                    "foreign-implementation-source",
                    target=name,
                    source=source,
                    destination=source,
                    detail=f"test target source is not owned by module {mod_name}",
                    module=mod_name,
                    path=source,
                ))

    allowed_edges = {}
    for edge in allowlist.get("allowed_edges", []):
        allowed_edges[(edge.get("from"), edge.get("to"))] = edge

    graph: Dict[str, Set[str]] = {m: set() for m in all_module_names}

    # Direct links and Qt in pure targets.
    for name, target in sorted(model.targets.items()):
        from_mod = prod_map.get(name) or test_map.get(name)
        if from_mod is None:
            continue
        module = allowlist["modules"].get(from_mod, {})
        is_test_target = name in test_map or posix_rel(target.cmake_file, root).startswith("tests/")
        for item, visibility in target.links:
            unresolved_rule = unresolved_item_rule(item)
            if unresolved_rule:
                vs.append(violation(
                    unresolved_rule,
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=item,
                    detail="link dependency uses an unresolved CMake variable or generator expression",
                    module=from_mod,
                ))
                continue
            resolved_item = resolved_alias(item, model.aliases)
            if from_mod != "tools":
                import_inputs = imported_dependency_inputs(
                    item, model.aliases, model.imported_locations, model.imported_links
                )
                unresolved_import = next(
                    (ref for ref in import_inputs if unresolved_item_rule(ref)), None
                )
                if unresolved_import is not None:
                    vs.append(violation(
                        unresolved_item_rule(unresolved_import) or "unresolved-cmake-variable",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=unresolved_import,
                        detail="imported dependency uses an unresolved CMake variable or generator expression",
                        module=from_mod,
                    ))
                    continue
                sqlite_identity = sqlite_dependency_identity(
                    item, model.aliases, model.imported_locations, model.imported_links
                )
                if sqlite_identity is not None:
                    sqlite_destination, sqlite_source = sqlite_identity
                    alias_note = "" if sqlite_destination == item else f" via alias {item}"
                    import_note = (
                        ""
                        if sqlite_source == sqlite_destination
                        else f" (imported location {sqlite_source})"
                    )
                    vs.append(violation(
                        "forbidden-sqlite-link",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=sqlite_destination,
                        detail=(
                            f"module {from_mod} may not directly link SQLite dependency "
                            f"{sqlite_destination}{import_note}{alias_note}"
                        ),
                        module=from_mod,
                    ))
                    continue
            item_target = model.targets.get(resolved_item)
            to_mod = prod_map.get(resolved_item) or test_map.get(resolved_item)
            if module.get("pure") and resolved_item.lower().startswith("qt"):
                vs.append(violation(
                    "qt-in-pure-target",
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=resolved_item,
                    detail=f"pure module {from_mod} links Qt",
                    module=from_mod,
                ))
                continue
            if not is_test_target and resolved_item in test_map:
                vs.append(violation(
                    "forbidden-direct-link",
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=resolved_item,
                    detail=f"production target may not link test target {resolved_item}",
                    module=from_mod,
                ))
                continue
            if to_mod is None and (resolved_item.startswith("chaos-") or resolved_item.startswith("space-view") or resolved_item in all_known_targets):
                if resolved_item not in model.targets:
                    vs.append(violation(
                        "unknown-production-target",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=resolved_item,
                        detail="linked project target is not defined",
                        path=resolved_item,
                    ))
                    continue
            if to_mod is None:
                continue
            if to_mod == from_mod:
                continue
            if not is_test_target:
                graph[from_mod].add(to_mod)
            if is_test_target:
                vs.append(violation(
                    "forbidden-direct-link",
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=resolved_item,
                    detail=f"test target may not directly link module {to_mod} without a named test exception",
                    module=from_mod,
                ))
                continue
            edge = allowed_edges.get((from_mod, to_mod))
            if edge is None:
                vs.append(violation(
                    "forbidden-direct-link",
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=resolved_item,
                    detail=f"edge {from_mod} -> {to_mod} is not in the allowlist",
                    module=from_mod,
                ))
            else:
                required_vis = str(edge.get("visibility", "")).lower()
                if required_vis == "private" and visibility != "PRIVATE":
                    vs.append(violation(
                        "unapproved-usage-requirement",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=resolved_item,
                        detail=f"edge {from_mod} -> {to_mod} must be PRIVATE, got {visibility}",
                        module=from_mod,
                    ))
                elif required_vis == "public" and visibility != "PUBLIC":
                    vs.append(violation(
                        "unapproved-usage-requirement",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=resolved_item,
                        detail=f"edge {from_mod} -> {to_mod} must be PUBLIC, got {visibility}",
                        module=from_mod,
                    ))

    # Include roots and exported usage requirements.
    approved_exports = allowlist.get("approved_exports", {})
    approved_private = allowlist.get("approved_private_include_roots", {})
    for name, target in sorted(model.targets.items()):
        mod_name = prod_map.get(name) or test_map.get(name)
        if mod_name is None:
            continue
        module = allowlist["modules"].get(mod_name, {})
        is_test_target = name in test_map or posix_rel(target.cmake_file, root).startswith("tests/")
        for inc_path, visibility in target.includes:
            unresolved_rule = unresolved_item_rule(inc_path)
            if unresolved_rule:
                vs.append(violation(
                    unresolved_rule,
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=inc_path,
                    detail="include root contains an unresolved CMake variable or generator expression",
                    module=mod_name,
                ))
                continue
            if visibility in ("PUBLIC", "INTERFACE"):
                allowed = approved_exports.get(name, []) if not is_test_target else []
                if is_test_target:
                    allowed = approved_exports.get(name, [])
                if inc_path not in allowed:
                    vs.append(violation(
                        "unapproved-include-root",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=inc_path,
                        detail=f"{visibility} include root is not approved for {name}",
                        module=mod_name,
                        path=inc_path,
                    ))
            else:
                allowed_private = approved_private.get(name, [])
                if inc_path not in allowed_private:
                    vs.append(violation(
                        "unapproved-include-root",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=inc_path,
                        detail=f"PRIVATE include root is not approved for {name}",
                        module=mod_name,
                        path=inc_path,
                    ))
        # Exported compile definitions/features/options are usage requirements too.
        approved_definitions = set(allowlist.get("approved_compile_definitions", []))
        approved_features = set(allowlist.get("approved_compile_features", []))
        approved_options = set(allowlist.get("approved_compile_options", []))
        usage_groups = [
            (target.compile_definitions, approved_definitions, "compile definition"),
            (target.compile_features, approved_features, "compile feature"),
            (target.compile_options, approved_options, "compile option"),
        ]
        for entries, approved_items, label in usage_groups:
            for item, visibility in entries:
                if visibility in ("PUBLIC", "INTERFACE"):
                    unresolved_rule = unresolved_item_rule(item)
                    if unresolved_rule:
                        vs.append(violation(
                            unresolved_rule,
                            target=name,
                            source=cmake_rel(target.cmake_file),
                            destination=item,
                            detail=f"exported {label} contains an unresolved CMake variable or generator expression",
                            module=mod_name,
                        ))
                        continue
                    if item not in approved_items:
                        vs.append(violation(
                            "unapproved-usage-requirement",
                            target=name,
                            source=cmake_rel(target.cmake_file),
                            destination=item,
                            detail=f"exported {label} {item!r} is not approved for {name}",
                            module=mod_name,
                        ))

    # Qt discovery / autogeneration in a pure module.
    for qt_file, commands in sorted(model.qt_files.items()):
        owner_mod = None
        for mod_name, mod in allowlist.get("modules", {}).items():
            if path_matches_any(qt_file, mod.get("source_paths", [])) or qt_file == mod.get("path", ""):
                owner_mod = mod_name
                break
        if owner_mod and allowlist["modules"][owner_mod].get("pure"):
            targets_in_file = [t.name for t in model.targets.values() if posix_rel(t.cmake_file, root) == qt_file]
            for command in commands:
                vs.append(violation(
                    "qt-in-pure-target",
                    target=targets_in_file[0] if targets_in_file else module_primary_target(allowlist, owner_mod),
                    source=qt_file,
                    destination="Qt6",
                    detail=f"pure module {owner_mod} invokes Qt command {command}",
                    module=owner_mod,
                ))

    # Dependency cycles on the module graph.
    reported_cycles: Set[Tuple[str, ...]] = set()

    def dfs(node: str, stack: List[str], visiting: Set[str]) -> None:
        for nxt in sorted(graph.get(node, set())):
            if nxt in visiting:
                start = stack.index(nxt)
                cycle_nodes = list(stack[start:])
                minimum = min(cycle_nodes)
                rotate_at = cycle_nodes.index(minimum)
                canonical_nodes = cycle_nodes[rotate_at:] + cycle_nodes[:rotate_at]
                normalized = tuple(canonical_nodes + [canonical_nodes[0]])
                if normalized not in reported_cycles:
                    reported_cycles.add(normalized)
                    edge_target = None
                    edge_source = ""
                    for t in model.targets.values():
                        t_mod = prod_map.get(t.name)
                        if t_mod == node:
                            for item, _ in t.links:
                                if (prod_map.get(item) or test_map.get(item)) == nxt:
                                    edge_target = t.name
                                    edge_source = cmake_rel(t.cmake_file)
                                    break
                        if edge_target:
                            break
                    vs.append(violation(
                        "dependency-cycle",
                        target=edge_target or module_primary_target(allowlist, node),
                        source=edge_source or "CMakeLists.txt",
                        destination=" -> ".join(normalized),
                        detail="dependency cycle: " + " -> ".join(normalized),
                        module=node,
                    ))
            else:
                stack.append(nxt)
                visiting.add(nxt)
                dfs(nxt, stack, visiting)
                visiting.remove(nxt)
                stack.pop()

    for mod_name in sorted(graph):
        dfs(mod_name, [mod_name], {mod_name})

    # Required test suites.
    required = allowlist.get("required_test_suites", [])
    for suite in required:
        if suite not in model.tests:
            vs.append(violation(
                "missing-required-suite",
                target=suite,
                source="CMake test registrations",
                destination=suite,
                detail="required CTest suite is not registered",
            ))
    return vs


# ---------------------------------------------------------------------------
# Header/include/declaration guard


def _raw_string_end(text: str, start: int) -> Optional[int]:
    if start > 0 and (text[start - 1].isalnum() or text[start - 1] == "_"):
        return None
    prefix_len = None
    for prefix in ('u8R"', 'uR"', 'UR"', 'LR"', 'R"'):
        if text.startswith(prefix, start):
            prefix_len = len(prefix)
            break
    if prefix_len is None:
        return None
    paren = text.find("(", start + prefix_len)
    if paren == -1:
        return None
    delimiter = text[start + prefix_len:paren]
    if len(delimiter) > 16 or any(ch in delimiter for ch in " \t\r\n\\()"):
        return None
    close = ")" + delimiter + '"'
    end = text.find(close, paren + 1)
    return len(text) if end == -1 else end + len(close)


def strip_cpp_comments_and_strings(text: str) -> str:
    out: List[str] = []
    i = 0
    n = len(text)
    state = "code"
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state == "code":
            raw_end = _raw_string_end(text, i)
            if raw_end is not None:
                out.append("".join("\n" if ch == "\n" else " " for ch in text[i:raw_end]))
                i = raw_end
                continue
            if c == "/" and nxt == "/":
                state = "line"
                out.append("  ")
                i += 2
                continue
            if c == "/" and nxt == "*":
                state = "block"
                out.append("  ")
                i += 2
                continue
            if c == '"':
                state = "string"
                out.append(" ")
                i += 1
                continue
            if c == "'":
                state = "char"
                out.append(" ")
                i += 1
                continue
            out.append(c)
            i += 1
        elif state == "line":
            if c == "\n":
                state = "code"
                out.append("\n")
            else:
                out.append(" ")
            i += 1
        elif state == "block":
            if c == "*" and nxt == "/":
                state = "code"
                out.append("  ")
                i += 2
            else:
                out.append("\n" if c == "\n" else " ")
                i += 1
        elif state in ("string", "char"):
            if c == "\\":
                out.append("  ")
                i += 2
                continue
            if (state == "string" and c == '"') or (state == "char" and c == "'"):
                state = "code"
                out.append(" ")
            else:
                out.append("\n" if c == "\n" else " ")
            i += 1
    return "".join(out)


def strip_cpp_comments(text: str) -> str:
    out: List[str] = []
    i = 0
    n = len(text)
    state = "code"
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state == "code":
            raw_end = _raw_string_end(text, i)
            if raw_end is not None:
                out.append("".join("\n" if ch == "\n" else " " for ch in text[i:raw_end]))
                i = raw_end
                continue
            if c == "/" and nxt == "/":
                state = "line"
                out.append("  ")
                i += 2
                continue
            if c == "/" and nxt == "*":
                state = "block"
                out.append("  ")
                i += 2
                continue
            if c == '"':
                state = "string"
                out.append(c)
                i += 1
                continue
            if c == "'":
                state = "char"
                out.append(c)
                i += 1
                continue
            out.append(c)
            i += 1
        elif state == "line":
            if c == "\n":
                state = "code"
                out.append("\n")
            else:
                out.append(" ")
            i += 1
        elif state == "block":
            if c == "*" and nxt == "/":
                state = "code"
                out.append("  ")
                i += 2
            else:
                out.append("\n" if c == "\n" else " ")
                i += 1
        elif state in ("string", "char"):
            if c == "\\" and nxt:
                out.append(c)
                out.append(nxt)
                i += 2
                continue
            out.append(c)
            if (state == "string" and c == '"') or (state == "char" and c == "'"):
                state = "code"
            i += 1
    return "".join(out)


@dataclass
class IncludeDirective:
    kind: str  # "quote", "angle" or "computed"
    name: str
    line: int


def parse_includes(path: Path, text: Optional[str] = None) -> List[IncludeDirective]:
    out: List[IncludeDirective] = []
    if text is None:
        text = path.read_text(encoding="utf-8", errors="replace")
    stripped = strip_cpp_comments(text)
    for index, line in enumerate(stripped.splitlines(), start=1):
        m = re.match(r"^\s*#\s*include\s*([<\"])([^>\"]+)[>\"]", line)
        if m:
            out.append(IncludeDirective(kind="quote" if m.group(1) == '"' else "angle", name=m.group(2), line=index))
            continue
        m = re.match(r"^\s*#\s*include\s+([A-Za-z_]\w*)\b", line)
        if m:
            out.append(IncludeDirective(kind="computed", name=m.group(1), line=index))
    return out


class HeaderIndex:
    def __init__(self, root: Path, allowlist: Dict[str, Any], model: BuildModel):
        self.root = root.resolve()
        self.allowlist = allowlist
        self.model = model
        self.prod_map, self.test_map = module_target_map(allowlist)
        self.file_owner: Dict[str, str] = {}
        self.file_test: Dict[str, bool] = {}
        self.test_sources: Set[str] = set()
        production_sources: Set[str] = set()
        for name, target in model.targets.items():
            if name in self.prod_map:
                for source in target.sources:
                    production_sources.add(source)
        for name, target in model.targets.items():
            if name in self.test_map or posix_rel(target.cmake_file, self.root).startswith("tests/"):
                for source in target.sources:
                    if source not in production_sources:
                        self.test_sources.add(source)
        self.project_files: List[str] = []
        scan_bases: Set[Path] = {self.root / "src", self.root / "tests", self.root / "cli"}
        for mod in allowlist.get("modules", {}).values():
            mod_path = mod.get("path", "") if isinstance(mod, dict) else ""
            if isinstance(mod_path, str) and mod_path:
                scan_bases.add(self.root / mod_path.split("*")[0].rstrip("/"))
            for pattern in mod.get("source_paths", []) if isinstance(mod, dict) else []:
                prefix = pattern.split("*")[0].rstrip("/")
                if prefix:
                    scan_bases.add(self.root / prefix)
        for base in sorted(scan_bases):
            if not base.exists() or not base.is_dir():
                continue
            for path in base.rglob("*"):
                if not path.is_file() or path.suffix not in SOURCE_SUFFIXES:
                    continue
                rel_path = posix_rel(path, self.root)
                if rel_path.startswith("tests/architecture/fixtures/"):
                    continue
                if any(part in SKIP_TREES for part in Path(rel_path).parts):
                    continue
                rel_path = posix_rel(path, self.root)
                self.project_files.append(rel_path)
                is_test = rel_path in self.test_sources or rel_path.startswith("tests/")
                mod, hint_test = file_module(rel_path, allowlist, is_test_hint=is_test)
                if mod:
                    self.file_owner[rel_path] = mod
                    self.file_test[rel_path] = bool(is_test or hint_test)
        self.project_files = sorted(set(self.project_files))
        self.type_owner: Dict[str, Set[str]] = {}
        self._violations: List[Dict[str, Any]] = []
        self._read_failure_keys: Set[Tuple[str, str]] = set()
        self._scan_types()

    def abs_path(self, rel_path: str) -> Path:
        return (self.root / rel_path).resolve()

    def _note_read_failure(self, rel_path: str, source_rel: str, exc: Exception) -> None:
        key = (source_rel, rel_path)
        if key in self._read_failure_keys:
            return
        self._read_failure_keys.add(key)
        mod = self.file_owner.get(rel_path) or self.file_owner.get(source_rel)
        target_name = self.violation_target(source_rel)
        self._violations.append(violation(
            "source-read-failure",
            target=target_name,
            source=source_rel,
            destination=rel_path,
            detail=f"could not read source for verification: {exc}",
            module=mod or "",
            path=rel_path,
        ))

    def _scan_types(self) -> None:
        for rel_path in sorted(self.project_files):
            mod = self.file_owner.get(rel_path)
            if not mod:
                continue
            try:
                stripped = strip_cpp_comments_and_strings(self.abs_path(rel_path).read_text(encoding="utf-8", errors="replace"))
            except Exception:
                continue
            for m in re.finditer(
                r"\b(?:class|struct|enum(?:\s+(?:class|struct))?|union)\s+"
                r"(?:(?:alignas\s*\([^)]*\)|\[\[[^\]]*\]\])\s+)*"
                r"([A-Za-z_]\w*)\s*(?:final\s*)?(?:[:{])",
                stripped,
            ):
                self.type_owner.setdefault(m.group(1), set()).add(mod)

    def targets_for_file(self, rel_path: str) -> List[Target]:
        matches = []
        for target in self.model.targets.values():
            if rel_path in target.sources:
                matches.append(target)
        return matches

    def consumer_target(self, rel_path: str) -> Optional[str]:
        test_targets: List[Target] = []
        production_targets: List[Target] = []
        for target in self.targets_for_file(rel_path):
            if posix_rel(target.cmake_file, self.root).startswith("tests/") or target.name in self.test_map:
                test_targets.append(target)
            else:
                production_targets.append(target)
        # A source shared by a production target and a test target (for example
        # the application and probe entry point) stays a production consumer;
        # a test-only source uses its test target when it has one, and an
        # untargeted test source has no production consumer to fall back to.
        if production_targets:
            return production_targets[0].name
        if test_targets:
            return test_targets[0].name
        if self.file_test.get(rel_path, False):
            return None
        mod = self.file_owner.get(rel_path)
        if mod:
            return module_primary_target(self.allowlist, mod)
        return None

    def violation_target(self, rel_path: str) -> str:
        target_name = self.consumer_target(rel_path)
        if target_name:
            return target_name
        if self.file_test.get(rel_path, False):
            return rel_path
        mod = self.file_owner.get(rel_path)
        if mod:
            return module_primary_target(self.allowlist, mod)
        return rel_path

    def exported_include_roots(self, target: Target, include_private: bool = False) -> List[str]:
        roots: List[str] = []
        for path, vis in target.includes:
            if include_private or vis in ("PUBLIC", "INTERFACE"):
                roots.append(path)
        return roots

    def usage_include_roots(self, target: Target, consumer_only: bool = False) -> List[str]:
        roots: List[str] = []
        seen: Set[str] = set()

        def visit(t: Target, transitive: bool) -> None:
            if t.name in seen and transitive:
                return
            if transitive:
                seen.add(t.name)
            for path, vis in t.includes:
                if (not consumer_only and not transitive) or vis in ("PUBLIC", "INTERFACE"):
                    if path not in roots:
                        roots.append(path)
            for item, vis in t.links:
                linked = self.model.targets.get(self.model.aliases.get(item, item))
                follows_private = not transitive and not consumer_only
                if linked and (follows_private or vis in ("PUBLIC", "INTERFACE")):
                    visit(linked, True)

        visit(target, False)
        return roots

    def module_usage_roots(self, module_name: str, consumer_only: bool = False) -> List[str]:
        mod = self.allowlist.get("modules", {}).get(module_name, {})
        roots: List[str] = []
        for target_name in mod.get("production_targets", []):
            target = self.model.targets.get(target_name)
            if target:
                for p in self.usage_include_roots(target, consumer_only=consumer_only):
                    if p not in roots:
                        roots.append(p)
        return roots

    def resolve_include(self, including_rel: str, include: IncludeDirective, consumer_target: Optional[Target]) -> Tuple[Optional[Path], Optional[str], str]:
        roots: List[str] = []
        if consumer_target is not None:
            roots = self.usage_include_roots(consumer_target)
        if not roots:
            mod = self.file_owner.get(including_rel)
            if mod:
                roots = self.module_usage_roots(mod)
        # Also permit project include roots from approved exports as a last resort
        # for headers not directly declared as target sources.
        search_roots: List[Path] = []
        if include.kind == "quote":
            search_roots.append(self.abs_path(including_rel).parent)
        for root_rel in roots:
            search_roots.append((self.root / root_rel).resolve())
        # Current flat layout fallback: if CMake exports project src, roots already include it.
        for base in search_roots:
            lexical = base / include.name
            if lexical.exists() and lexical.is_file():
                real = lexical.resolve()
                rel_real = posix_rel(real, self.root)
                note = ""
                try:
                    if lexical.is_symlink() or any(parent.is_symlink() for parent in lexical.parents):
                        note = "resolved through symlink"
                except Exception:
                    pass
                return real, rel_real, note
        # Relative path with .. outside roots may still exist on disk: check direct lexical existence.
        if include.kind == "quote":
            candidate = (self.abs_path(including_rel).parent / include.name)
            if candidate.exists() and candidate.is_file():
                real = candidate.resolve()
                return real, posix_rel(real, self.root), "resolved relative include"
        return None, None, ""

    def provider_for(self, rel_real: str) -> Optional[str]:
        mod, _ = file_module(rel_real, self.allowlist)
        return mod

    def _project_prefixes(self) -> Set[str]:
        prefixes = {"chaos/", "simulation/", "interaction/", "tools/", "gui/", "source-interaction/", "cli/"}
        for mod_name, mod in self.allowlist.get("modules", {}).items():
            if mod_name:
                prefixes.add(mod_name + "/")
            mod_path = mod.get("path", "") if isinstance(mod, dict) else ""
            if isinstance(mod_path, str) and mod_path:
                base = mod_path.rstrip("/").split("/")[-1]
                if base:
                    prefixes.add(base + "/")
        return prefixes

    def is_project_include(self, include: IncludeDirective) -> bool:
        normalized = include.name.replace("\\", "/")
        if any(normalized.startswith(prefix) for prefix in self._project_prefixes()):
            return True
        if include.kind == "quote" and normalized.endswith(tuple(sorted(HEADER_SUFFIXES))):
            return True
        return False

    def scan_violations(self) -> List[Dict[str, Any]]:
        vs: List[Dict[str, Any]] = []
        self._violations = vs
        self._read_failure_keys = set()
        allowlist = self.allowlist
        allowed_edges = {(e.get("from"), e.get("to")) for e in allowlist.get("allowed_edges", [])}

        for rel_path in sorted(self.project_files):
            mod = self.file_owner.get(rel_path)
            if not mod:
                continue
            is_test = self.file_test.get(rel_path, False)
            target_name = self.violation_target(rel_path)
            target_obj = self.model.targets.get(target_name)
            module = allowlist["modules"].get(mod, {})
            path_obj = self.abs_path(rel_path)
            try:
                raw_text = path_obj.read_text(encoding="utf-8", errors="replace")
            except Exception as exc:
                self._note_read_failure(rel_path, rel_path, exc)
                continue
            stripped = strip_cpp_comments_and_strings(raw_text)

            # Direct includes, resolved includes, internal boundaries and Qt-in-pure.
            for include in parse_includes(path_obj, raw_text):
                if include.kind == "computed":
                    vs.append(violation(
                        "unresolved-project-include",
                        target=target_name,
                        source=rel_path,
                        destination=include.name,
                        detail=f"computed or macro include at line {include.line} is not a literal path that can be verified",
                        module=mod,
                    ))
                    continue
                resolved, resolved_rel, resolution_note = self.resolve_include(rel_path, include, target_obj)
                if module.get("pure") and is_qt_header(include.name) and resolved is None:
                    vs.append(violation(
                        "qt-in-pure-target",
                        target=target_name,
                        source=rel_path,
                        destination=include.name,
                        detail=f"pure module {mod} includes Qt header at line {include.line}",
                        module=mod,
                    ))
                    continue
                if resolved is None:
                    if self.is_project_include(include):
                        vs.append(violation(
                            "unresolved-project-include",
                            target=target_name,
                            source=rel_path,
                            destination=include.name,
                            detail=f"include at line {include.line} could not be resolved with declared usage roots",
                            module=mod,
                        ))
                    continue
                if resolved_rel is None:
                    continue
                provider = self.provider_for(resolved_rel)
                internal = is_internal_path(resolved_rel, provider, allowlist)
                note_suffix = f" ({resolution_note})" if resolution_note else ""
                if provider is None:
                    vs.append(violation(
                        "unapproved-resolved-include",
                        target=target_name,
                        source=rel_path,
                        destination=resolved_rel,
                        detail=f"include at line {include.line} resolves outside declared module paths{note_suffix}",
                        module=mod,
                        path=resolved_rel,
                    ))
                    continue
                if resolved_rel.startswith("tests/") and not is_test:
                    vs.append(violation(
                        "forbidden-test-include",
                        target=target_name,
                        source=rel_path,
                        destination=resolved_rel,
                        detail=f"production source includes test-only header at line {include.line}{note_suffix}",
                        module=mod,
                        provider=provider,
                        path=resolved_rel,
                    ))
                    continue
                if internal and provider != mod:
                    vs.append(violation(
                        "forbidden-internal-include",
                        target=target_name,
                        source=rel_path,
                        destination=resolved_rel,
                        detail=f"include '{include.name}' at line {include.line} resolves to another module's internal header{note_suffix}",
                        module=mod,
                        provider=provider,
                        path=resolved_rel,
                    ))
                    continue
                if internal and provider == mod and rel_path in self.public_headers():
                    # handled by public closure too; report direct public->internal
                    vs.append(violation(
                        "internal-header-in-public-closure",
                        target=target_name,
                        source=rel_path,
                        destination=resolved_rel,
                        detail=f"public header includes internal header at line {include.line}{note_suffix}",
                        module=mod,
                        path=resolved_rel,
                    ))
                    continue
                if provider and provider != mod:
                    if is_test:
                        vs.append(violation(
                            "forbidden-direct-include",
                            target=target_name,
                            source=rel_path,
                            destination=resolved_rel,
                            detail=f"test consumer includes module {provider} at line {include.line} without a named test exception{note_suffix}",
                            module=mod,
                            provider=provider,
                            path=resolved_rel,
                        ))
                    elif (mod, provider) not in allowed_edges:
                        vs.append(violation(
                            "forbidden-direct-include",
                            target=target_name,
                            source=rel_path,
                            destination=resolved_rel,
                            detail=f"edge {mod} -> {provider} has no direct include permission at line {include.line}{note_suffix}",
                            module=mod,
                            provider=provider,
                            path=resolved_rel,
                        ))
                    else:
                        # Check the resolved header is inside a declared export root of the provider.
                        provider_exports: List[str] = []
                        for target_name_p in allowlist["modules"].get(provider, {}).get("production_targets", []):
                            pt = self.model.targets.get(target_name_p)
                            if pt:
                                for p in self.exported_include_roots(pt):
                                    if p not in provider_exports:
                                        provider_exports.append(p)
                        if not any(self._under_root(resolved_rel, root_rel) for root_rel in provider_exports):
                            vs.append(violation(
                                "unapproved-export-boundary",
                                target=target_name,
                                source=rel_path,
                                destination=resolved_rel,
                                detail=f"header is resolved outside {provider} approved exports at line {include.line}{note_suffix}",
                                module=mod,
                                path=resolved_rel,
                            ))

            # Qualified references (including using-directives and aliases naming a module).
            ref_symbols: Dict[str, List[int]] = {}

            def add_qualified_reference(raw_path: str, line_no: int) -> None:
                parts = [part.strip() for part in raw_path.split("::") if part.strip()]
                if not parts:
                    return
                provider_ns = parts[0].replace("-", "_")
                provider = {"source_interaction": "source-interaction"}.get(provider_ns, provider_ns)
                if provider not in allowlist.get("modules", {}):
                    return
                symbol = "chaos::" + "::".join(parts)
                ref_symbols.setdefault(symbol, []).append(line_no)

            qualified_path = r"([A-Za-z_]\w*(?:\s*::\s*[A-Za-z_]\w*)*)"
            for m in re.finditer(r"(?<![A-Za-z0-9_:])(?:::)?chaos\s*::\s*([A-Za-z_]\w*(?:\s*::\s*[A-Za-z_]\w*)+)", stripped):
                line_no = stripped.count("\n", 0, m.start()) + 1
                add_qualified_reference(m.group(1), line_no)
            for pattern in (
                rf"\busing\s+namespace\s+(?:::)?chaos\s*::\s*{qualified_path}\s*;",
                rf"\busing\s+(?:::)?chaos\s*::\s*{qualified_path}\s*;",
                rf"\bnamespace\s+[A-Za-z_]\w*\s*=\s*(?:::)?chaos\s*::\s*{qualified_path}\s*;",
            ):
                for m in re.finditer(pattern, stripped):
                    line_no = stripped.count("\n", 0, m.start()) + 1
                    add_qualified_reference(m.group(1), line_no)
            for m in re.finditer(r"\busing\s+namespace\s+(?:::)?chaos\s*;", stripped):
                line_no = stripped.count("\n", 0, m.start()) + 1
                vs.append(violation(
                    "forbidden-qualified-reference",
                    target=target_name,
                    source=rel_path,
                    destination="chaos",
                    detail=f"using-directive imports the root chaos namespace at line {line_no}",
                    module=mod,
                    symbol="chaos",
                    provider="chaos",
                ))
            for m in re.finditer(r"\bnamespace\s+(?:::)?chaos\s*\{", stripped):
                line_no = stripped.count("\n", 0, m.start()) + 1
                vs.append(violation(
                    "forbidden-qualified-reference",
                    target=target_name,
                    source=rel_path,
                    destination="chaos",
                    detail=f"unqualified root chaos namespace declaration at line {line_no}",
                    module=mod,
                    symbol="chaos",
                    provider="chaos",
                ))
            for symbol, lines in sorted(ref_symbols.items()):
                provider_ns = symbol.split("::")[1].replace("-", "_")
                provider = {"source_interaction": "source-interaction"}.get(provider_ns, provider_ns)
                if provider == mod:
                    continue
                lines_text = ",".join(str(n) for n in sorted(set(lines)))
                if is_test:
                    vs.append(violation(
                        "forbidden-qualified-reference",
                        target=target_name,
                        source=rel_path,
                        destination=symbol,
                        detail=f"test consumer names module {provider} at lines {lines_text} without a named test exception",
                        module=mod,
                        symbol=symbol,
                        provider=provider,
                    ))
                elif (mod, provider) not in allowed_edges:
                    vs.append(violation(
                        "forbidden-qualified-reference",
                        target=target_name,
                        source=rel_path,
                        destination=symbol,
                        detail=f"edge {mod} -> {provider} forbids qualified references/calls at lines {lines_text}",
                        module=mod,
                        symbol=symbol,
                        provider=provider,
                    ))

            # Forward declarations.
            seen_forward: Set[str] = set()
            for m in re.finditer(r"\b(?:class|struct|enum(?:\s+(?:class|struct))?|union)\s+([A-Za-z_]\w*)\s*(?::\s*[A-Za-z_][\w:\s*<>]*)?\s*;", stripped):
                declared = m.group(1)
                owners = self.type_owner.get(declared, set())
                foreign_owners = sorted(owner for owner in owners if owner != mod)
                if not foreign_owners or declared in seen_forward:
                    continue
                seen_forward.add(declared)
                line_no = stripped.count("\n", 0, m.start()) + 1
                if is_test or any((mod, owner) not in allowed_edges for owner in foreign_owners):
                    owner_label = ",".join(foreign_owners)
                    vs.append(violation(
                        "forbidden-forward-declaration",
                        target=target_name,
                        source=rel_path,
                        destination=declared,
                        detail=f"forward declaration of {owner_label} type {declared} at line {line_no}",
                        module=mod,
                        symbol=declared,
                        provider=foreign_owners[0],
                    ))
            for m in re.finditer(r"\bnamespace\s+(?:::)?chaos\s*::\s*([A-Za-z_]\w*)(?:\s*::\s*[A-Za-z_]\w*)*\s*\{", stripped):
                provider_ns = m.group(1).replace("-", "_")
                provider = {"source_interaction": "source-interaction"}.get(provider_ns, provider_ns)
                if provider not in allowlist.get("modules", {}) or provider == mod:
                    continue
                key = f"namespace:chaos::{m.group(1)}"
                if key in seen_forward:
                    continue
                seen_forward.add(key)
                line_no = stripped.count("\n", 0, m.start()) + 1
                if is_test or (mod, provider) not in allowed_edges:
                    vs.append(violation(
                        "forbidden-forward-declaration",
                        target=target_name,
                        source=rel_path,
                        destination=key,
                        detail=f"foreign namespace declaration at line {line_no}",
                        module=mod,
                        symbol=key,
                        provider=provider,
                    ))

        self._check_public_closures()
        return vs

    def _under_root(self, rel_path: str, root_rel: str) -> bool:
        root_rel = root_rel.rstrip("/")
        if not root_rel or root_rel == ".":
            return True
        return rel_path == root_rel or rel_path.startswith(root_rel + "/")

    def public_headers(self) -> Set[str]:
        result: Set[str] = set()
        for mod_name, mod in self.allowlist.get("modules", {}).items():
            patterns = list(mod.get("public_header_roots", [])) + list(mod.get("value_header_roots", []))
            if not patterns:
                continue
            for rel_path in self.project_files:
                if self.file_owner.get(rel_path) == mod_name and path_matches_any(rel_path, patterns):
                    result.add(rel_path)
        return result

    def value_headers(self) -> Set[str]:
        result: Set[str] = set()
        for mod_name, mod in self.allowlist.get("modules", {}).items():
            patterns = list(mod.get("value_header_roots", []))
            if not patterns:
                continue
            for rel_path in self.project_files:
                if self.file_owner.get(rel_path) == mod_name and path_matches_any(rel_path, patterns):
                    result.add(rel_path)
        return result

    def _closure(self, start_rel: str) -> Tuple[Set[str], List[Tuple[str, str, IncludeDirective]]]:
        visited: Set[str] = set()
        edges: List[Tuple[str, str, IncludeDirective]] = []
        queue = [start_rel]
        while queue:
            current = queue.pop(0)
            if current in visited:
                continue
            visited.add(current)
            path_obj = self.abs_path(current)
            mod = self.file_owner.get(current)
            try:
                includes = parse_includes(path_obj)
            except Exception as exc:
                self._note_read_failure(current, current, exc)
                continue
            for include in includes:
                resolved = None
                if include.kind == "quote":
                    candidate = path_obj.parent / include.name
                    if candidate.exists() and candidate.is_file():
                        resolved = candidate.resolve()
                if resolved is None:
                    for root_rel in (self.module_usage_roots(mod) if mod else []):
                        candidate = (self.root / root_rel).resolve() / include.name
                        if candidate.exists() and candidate.is_file():
                            resolved = candidate.resolve()
                            break
                if resolved is None:
                    continue
                rel_resolved = posix_rel(resolved, self.root)
                edges.append((current, rel_resolved, include))
                if rel_resolved not in visited:
                    queue.append(rel_resolved)
        return visited, edges

    def _check_public_closures(self) -> None:
        vs = self._violations
        public = self.public_headers()
        values = self.value_headers()
        value_patterns_by_mod: Dict[str, List[str]] = {
            m: list(md.get("value_header_roots", [])) for m, md in self.allowlist.get("modules", {}).items()
        }
        for public_rel in sorted(public):
            mod = self.file_owner.get(public_rel)
            if not mod:
                continue
            target_name = self.violation_target(public_rel)
            closure, edges = self._closure(public_rel)
            for rel_file in sorted(closure):
                if rel_file == public_rel:
                    continue
                provider = self.provider_for(rel_file)
                if is_internal_path(rel_file, provider, self.allowlist) or rel_file not in public:
                    offending_edge = next((e for e in edges if e[1] == rel_file), None)
                    source_for = offending_edge[0] if offending_edge else public_rel
                    detail = f"resolved include closure reaches internal header"
                    if rel_file not in public and not is_internal_path(rel_file, provider, self.allowlist):
                        detail = "resolved include closure reaches a header outside public roots"
                    if offending_edge:
                        detail += f" via '{offending_edge[2].name}' at line {offending_edge[2].line}"
                    vs.append(violation(
                        "internal-header-in-public-closure",
                        target=target_name,
                        source=source_for,
                        destination=rel_file,
                        detail=detail,
                        module=mod,
                        path=rel_file,
                    ))
                    continue
                if provider and provider != mod:
                    provider_mod = self.allowlist.get("modules", {}).get(provider, {})
                    value_roots = list(provider_mod.get("value_header_roots", []))
                    if value_roots and not path_matches_any(rel_file, value_roots):
                        offending_edge = next((e for e in edges if e[1] == rel_file), None)
                        source_for = offending_edge[0] if offending_edge else public_rel
                        detail = "resolved public closure reaches a provider header outside its approved value root"
                        if offending_edge:
                            detail += f" via '{offending_edge[2].name}' at line {offending_edge[2].line}"
                        vs.append(violation(
                            "provider-operation-header-in-public-closure",
                            target=target_name,
                            source=source_for,
                            destination=rel_file,
                            detail=detail,
                            module=mod,
                            provider=provider,
                            path=rel_file,
                        ))
            if public_rel in values:
                allowed_value_patterns = value_patterns_by_mod.get(mod, [])
                for rel_file in sorted(closure):
                    if not path_matches_any(rel_file, allowed_value_patterns):
                        offending_edge = next((e for e in edges if e[1] == rel_file), None)
                        source_for = offending_edge[0] if offending_edge else public_rel
                        vs.append(violation(
                            "operational-declaration-in-value-closure",
                            target=target_name,
                            source=source_for,
                            destination=rel_file,
                            detail="shared value closure includes a non-value header",
                            module=mod,
                            path=rel_file,
                        ))
                    try:
                        content = strip_cpp_comments_and_strings(self.abs_path(rel_file).read_text(encoding="utf-8", errors="replace"))
                    except Exception as exc:
                        self._note_read_failure(rel_file, public_rel, exc)
                        continue
                    # Data-only headers must not declare/define callable operations.
                    pattern = re.compile(
                        r"(?:^|[;{}])\s*"
                        r"(?!using\b|typedef\b|return\b|if\b|for\b|while\b|switch\b|static_assert\b|sizeof\b|alignof\b)"
                        r"[A-Za-z_~][\w:<>,\s*&~]*?(?<![A-Za-z0-9_])(~?[A-Za-z_]\w*)\s*\([^;{}]*\)\s*"
                        r"(?:const\s*)?(?:noexcept(?:\s*\([^)]*\))?\s*)?"
                        r"(?:override\s*|final\s*)?"
                        r"(?:->\s*[^;{}]+?)?"
                        r"(?:(?:=\s*(?:default|delete))|(?:\{|;))"
                    )
                    for match in pattern.finditer(content):
                        symbol = match.group(1)
                        if symbol in {"if", "for", "while", "switch", "static_assert", "decltype", "noexcept"}:
                            continue
                        line_no = content.count("\n", 0, match.start()) + 1
                        vs.append(violation(
                            "operational-declaration-in-value-closure",
                            target=target_name,
                            source=public_rel,
                            destination=rel_file,
                            detail=f"callable/operational declaration '{symbol}' at line {line_no}",
                            module=mod,
                            symbol=symbol,
                            path=rel_file,
                        ))

    def compile_public_headers(self) -> List[Dict[str, Any]]:
        vs: List[Dict[str, Any]] = []
        public = sorted(self.public_headers())
        if not public:
            return vs
        for public_rel in public:
            mod = self.file_owner.get(public_rel)
            if not mod:
                continue
            mod_cfg = self.allowlist["modules"].get(mod, {})
            include_root = None
            for root_rel in mod_cfg.get("public_header_roots", []) + mod_cfg.get("value_header_roots", []):
                # convert glob anchor to directory prefix before **
                prefix = root_rel.split("*")[0].rstrip("/")
                if self._under_root(public_rel, prefix):
                    candidate = public_rel[len(prefix):].lstrip("/") if prefix else public_rel
                    if candidate == public_rel and not prefix:
                        continue
                    include_root = prefix
                    break
            if include_root is None:
                # infer root: everything before chaos/ in path
                marker = "/chaos/"
                if marker in "/" + public_rel:
                    include_root = ("/" + public_rel).split(marker)[0].lstrip("/")
            if not include_root:
                continue
            include_name = public_rel[len(include_root):].lstrip("/")
            # Usage requirements: exported include roots of module's production target(s).
            inc_dirs: List[str] = []
            extra_flags: List[str] = []
            for target_name in mod_cfg.get("production_targets", []):
                t = self.model.targets.get(target_name)
                if t:
                    for p in self.usage_include_roots(t, consumer_only=True):
                        if p not in inc_dirs:
                            inc_dirs.append(p)
                    for item, vis in t.compile_definitions:
                        if vis in ("PUBLIC", "INTERFACE"):
                            extra_flags.extend(["-D" + part for part in shlex.split(item)])
                    for item, vis in t.compile_options:
                        if vis in ("PUBLIC", "INTERFACE"):
                            extra_flags.extend(shlex.split(item))
            if not inc_dirs:
                inc_dirs = [include_root]
            with tempfile.TemporaryDirectory(prefix="chaos-header-") as tmp:
                src = Path(tmp) / "consumer.cpp"
                src.write_text(f'#include "{include_name}"\nint main() {{ return 0; }}\n', encoding="utf-8")
                try:
                    cxx_command = shlex.split(os.environ.get("CXX", "c++")) or ["c++"]
                except ValueError as exc:
                    cxx_command = []
                    compiler_error = f"invalid CXX command: {exc}"
                else:
                    compiler_error = ""
                cmd = [*cxx_command, "-std=c++17", "-fsyntax-only", *extra_flags]
                for inc in inc_dirs:
                    cmd.extend(["-I", str((self.root / inc).resolve())])
                cmd.append(str(src))
                compile_target = self.violation_target(public_rel)
                if compiler_error:
                    vs.append(violation(
                        "public-header-compile-failure",
                        target=compile_target,
                        source=public_rel,
                        destination=include_name,
                        detail=compiler_error,
                        module=mod,
                    ))
                    continue
                try:
                    proc = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
                    if proc.returncode != 0:
                        first = (proc.stderr or proc.stdout).strip().splitlines()
                        msg = first[0] if first else f"exit {proc.returncode}"
                        vs.append(violation(
                            "public-header-compile-failure",
                            target=compile_target,
                            source=public_rel,
                            destination=include_name,
                            detail=f"standalone compile failed: {msg}",
                            module=mod,
                        ))
                except subprocess.TimeoutExpired:
                    vs.append(violation(
                        "public-header-compile-failure",
                        target=compile_target,
                        source=public_rel,
                        destination=include_name,
                        detail="standalone compile timed out after 30 seconds",
                        module=mod,
                    ))
                except OSError as exc:
                    vs.append(violation(
                        "public-header-compile-failure",
                        target=compile_target,
                        source=public_rel,
                        destination=include_name,
                        detail=f"could not start compiler {cxx_command!r}: {exc}",
                        module=mod,
                    ))
        return vs


def header_violations(root: Path, allowlist: Dict[str, Any], model: BuildModel, compile_headers: bool = True) -> List[Dict[str, Any]]:
    allowlist = dict(allowlist)
    allowlist["_root"] = str(root)
    index = HeaderIndex(root, allowlist, model)
    vs = index.scan_violations()
    if compile_headers:
        vs.extend(index.compile_public_headers())
    return vs


# ---------------------------------------------------------------------------
# Scope guard


def git(root: Path, *args: str, check: bool = True) -> subprocess.CompletedProcess:
    result = subprocess.run(["git", "-C", str(root), *args], capture_output=True, text=True)
    if check and result.returncode != 0:
        raise RuntimeError(f"git {' '.join(args)} failed: {result.stderr.strip()}")
    return result


def _parse_name_status_z(output: str) -> List[Tuple[str, str, Optional[str]]]:
    tokens = output.split("\0")
    if tokens and tokens[-1] == "":
        tokens.pop()
    result: List[Tuple[str, str, Optional[str]]] = []
    i = 0
    while i < len(tokens):
        status = tokens[i]
        i += 1
        if not status:
            continue
        code = status[0]
        if code in ("R", "C"):
            if i + 1 < len(tokens):
                old = tokens[i]
                new = tokens[i + 1]
                i += 2
                result.append((status, old, new))
        else:
            if i < len(tokens):
                path = tokens[i]
                i += 1
                result.append((status, path, None))
    return result


def _path_allowed(path: str, patterns: Sequence[str]) -> bool:
    return any(glob_match(path, pattern) for pattern in patterns)


def _scope_pattern_covered(pattern: str, trusted_patterns: Sequence[str]) -> bool:
    """Accept a candidate pattern only when it narrows trusted scope patterns."""
    if pattern in trusted_patterns:
        return True
    normalized = norm_rel(pattern)
    if normalized != pattern or normalized.startswith(".."):
        return False
    if not any(ch in normalized for ch in "*?"):
        return any(glob_match(normalized, trusted) for trusted in trusted_patterns)
    literal_prefix = next(
        (normalized[:index] for index, ch in enumerate(normalized) if ch in "*?"),
        "",
    )
    if not literal_prefix:
        return False
    for trusted in trusted_patterns:
        if trusted.endswith("/**"):
            root = trusted[:-2]
            if root and literal_prefix.startswith(root):
                return True
    return False


def scope_violations(root: Path, scope_path: Path) -> List[Dict[str, Any]]:
    vs: List[Dict[str, Any]] = []
    root = root.resolve()
    own_rel = posix_rel(scope_path, root)
    try:
        inside_rel = scope_path.resolve().relative_to(root).as_posix()
    except Exception:
        return [violation("invalid-scope", target="scope", source=own_rel, destination=own_rel, detail="trusted task scope must be a tracked record inside the repository")]
    scope_rel = inside_rel
    try:
        worktree_scope = load_json(scope_path)
    except Exception as exc:
        return [violation("invalid-scope", target="scope", source=scope_rel, destination=scope_rel, detail=str(exc))]
    if not isinstance(worktree_scope, dict):
        return [violation("invalid-scope", target="scope", source=scope_rel, destination=scope_rel, detail="scope record must be a JSON object")]
    if git(root, "rev-parse", "--is-inside-work-tree", check=False).returncode != 0:
        return [violation("invalid-scope", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination="git", detail="not a git worktree")]
    head_check = git(root, "cat-file", "-e", f"HEAD:{scope_rel}", check=False)
    if head_check.returncode != 0:
        return [violation("invalid-scope", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination=scope_rel, detail="trusted task scope must be committed in HEAD")]
    candidate_base = worktree_scope.get("base")
    if not isinstance(candidate_base, str) or not candidate_base.strip():
        return [violation("invalid-scope", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination="base", detail="missing required scope field base")]
    candidate_base = candidate_base.strip()
    # Load the trusted record from the first commit in HEAD history that
    # introduced the scope path. History cannot be rewritten by a later commit,
    # so a worktree record cannot select an older/wider base or trust its own
    # widening commit. The P1 introduction commit itself remains the reviewed
    # bootstrap record.
    trusted_source = ""
    trusted_text: Optional[str] = None
    log_proc = git(root, "log", "--reverse", "--format=%H", "--diff-filter=A", "HEAD", "--", scope_rel, check=False)
    if log_proc.returncode != 0:
        return [violation("scope-check-failure", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination="trusted-record", detail=log_proc.stderr.strip() or "git log failed")]
    commits = [line.strip() for line in log_proc.stdout.splitlines() if line.strip()]
    if commits:
        trusted_source = commits[0]
    else:
        trusted_source = "HEAD"
    show_proc = git(root, "show", f"{trusted_source}:{scope_rel}", check=False)
    if show_proc.returncode == 0:
        trusted_text = show_proc.stdout
    if trusted_text is None:
        return [violation("invalid-scope", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination="trusted-record", detail="could not load trusted scope record from introduction commit")]
    try:
        trusted_scope = json.loads(trusted_text)
    except Exception as exc:
        return [violation("invalid-scope", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination="trusted-record", detail=f"trusted scope record at {trusted_source} is not valid JSON: {exc}")]
    if not isinstance(trusted_scope, dict):
        return [violation("invalid-scope", target=str(worktree_scope.get("ticket", "scope")), source=scope_rel, destination="trusted-record", detail=f"trusted scope record at {trusted_source} is not a JSON object")]
    for key in ("base", "allowed_paths", "approved_by", "ticket"):
        if key not in trusted_scope or trusted_scope[key] in ("", None, []):
            vs.append(violation("invalid-scope", target=str(trusted_scope.get("ticket", "scope")), source=scope_rel, destination=key, detail=f"missing required trusted scope field {key}"))
    if not isinstance(trusted_scope.get("allowed_paths"), list) or not all(isinstance(p, str) and p for p in trusted_scope.get("allowed_paths", [])):
        return [violation("invalid-scope", target=str(trusted_scope.get("ticket", "scope")), source=scope_rel, destination="allowed_paths", detail="trusted allowed_paths must be a non-empty list of path globs")]
    if vs:
        return vs

    trusted_base = str(trusted_scope["base"])
    if str(worktree_scope.get("base", "")) != trusted_base:
        vs.append(violation(
            "untrusted-scope-rewrite", target=str(trusted_scope.get("ticket", "scope")), source=scope_rel,
            destination="base", detail=f"scope base {worktree_scope.get('base')!r} differs from trusted base {trusted_base}",
        ))
    if str(worktree_scope.get("ticket", "")) != str(trusted_scope.get("ticket", "")):
        vs.append(violation(
            "untrusted-scope-rewrite", target=str(trusted_scope.get("ticket", "scope")), source=scope_rel,
            destination="ticket", detail="scope ticket differs from the trusted record",
        ))
    candidate_paths = worktree_scope.get("allowed_paths")
    if not isinstance(candidate_paths, list) or not all(isinstance(p, str) and p for p in candidate_paths):
        candidate_paths = []
        vs.append(violation("invalid-scope", target=str(trusted_scope.get("ticket", "scope")), source=scope_rel, destination="allowed_paths", detail="allowed_paths must be a non-empty list of path globs"))
    trusted_patterns = [str(p) for p in trusted_scope["allowed_paths"]]
    extra = [str(p) for p in candidate_paths if not _scope_pattern_covered(str(p), trusted_patterns)]
    if extra:
        vs.append(violation(
            "untrusted-scope-rewrite", target=str(trusted_scope.get("ticket", "scope")), source=scope_rel,
            destination="allowed_paths", detail="scope widens trusted allowed_paths with: " + ", ".join(extra),
        ))
    scope = trusted_scope if (extra or not candidate_paths) else worktree_scope
    patterns = [str(p) for p in scope["allowed_paths"]]
    base = trusted_base
    if git(root, "cat-file", "-e", f"{base}^{{commit}}", check=False).returncode != 0:
        return [violation("invalid-scope", target=str(scope.get("ticket", "scope")), source=scope_rel, destination="base", detail=f"approved base {base} is not a commit")]
    head = git(root, "rev-parse", "HEAD", check=False).stdout.strip()
    if head and git(root, "merge-base", "--is-ancestor", base, "HEAD", check=False).returncode != 0:
        vs.append(violation("invalid-scope", target=str(scope.get("ticket", "scope")), source=scope_rel, destination=base, detail="approved base is not an ancestor of HEAD"))

    changes: List[Tuple[str, str, str]] = []  # (view, status, path)

    def collect(view: str, args: List[str]) -> None:
        proc = git(root, *args, check=False)
        if proc.returncode != 0:
            vs.append(violation("scope-check-failure", target=str(scope.get("ticket", "scope")), source=scope_rel, destination=view, detail=proc.stderr.strip()))
            return
        for status, old, new in _parse_name_status_z(proc.stdout):
            code = status[0]
            if code in ("R", "C"):
                if new is None:
                    continue
                changes.append((view, status, old))
                changes.append((view, status, new))
            else:
                changes.append((view, status, old))

    # Committed changes from approved base to HEAD.
    collect("committed", ["diff", "--name-status", "-z", "-M", base, "HEAD", "--"])
    # Staged changes vs HEAD.
    collect("staged", ["diff", "--cached", "--name-status", "-z", "-M", "HEAD", "--"])
    # Unstaged worktree changes vs index.
    collect("unstaged", ["diff", "--name-status", "-z", "-M", "--"])
    # New untracked paths.
    proc = git(root, "ls-files", "--others", "--exclude-standard", "-z", check=False)
    if proc.returncode != 0:
        vs.append(violation("scope-check-failure", target=str(scope.get("ticket", "scope")), source=scope_rel, destination="untracked", detail=proc.stderr.strip() or "git ls-files failed"))
    else:
        for path in proc.stdout.split("\0"):
            if path:
                changes.append(("untracked", "A", path))

    seen: Set[Tuple[str, str, str]] = set()
    for view, status, path in changes:
        key = (view, status, path)
        if key in seen:
            continue
        seen.add(key)
        if not _path_allowed(path, patterns):
            detail = f"{view} change status {status} touches a path outside the trusted task scope"
            if status[0] == "D":
                detail += " (deletion examined)"
            elif status[0] in ("R", "C"):
                detail += " (both rename sides examined)"
            vs.append(violation(
                "out-of-scope-path",
                target=str(scope.get("ticket", "scope")),
                source=path,
                destination=path,
                detail=detail,
                path=path,
                view=view,
                status=status,
            ))
    return vs


# ---------------------------------------------------------------------------
# CLI


def run_check(root: Path, allowlist_path: Path, compile_headers: bool, today: _dt.date) -> Tuple[List[Dict[str, Any]], BuildModel, Dict[str, Any]]:
    root = root.resolve()
    allowlist = load_allowlist(allowlist_path.resolve())
    allowlist["_root"] = str(root)
    model = parse_build(root)
    allowlist_rel = posix_rel(allowlist_path.resolve(), root)
    schema_vs = validate_allowlist_schema(allowlist, allowlist_rel)
    if schema_vs:
        return schema_vs, model, allowlist
    vs = graph_violations(root, allowlist, model)
    vs.extend(header_violations(root, allowlist, model, compile_headers=compile_headers))
    final = apply_exceptions(vs, allowlist, today, allowlist_rel) + schema_vs
    return final, model, allowlist


def print_violations(vs: List[Dict[str, Any]], out=sys.stderr) -> None:
    for v in vs:
        print(format_violation(v), file=out)


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="Chaos architecture and task-scope guard")
    parser.add_argument("--model", default=MODEL, help=argparse.SUPPRESS)
    sub = parser.add_subparsers(dest="command", required=True)

    check_p = sub.add_parser("check", help="Run graph and header guards with allowlist exceptions")
    check_p.add_argument("--root", default=".")
    check_p.add_argument("--allowlist", default="tests/architecture/allowlist.json")
    check_p.add_argument("--today", default=_dt.date.today().isoformat())
    check_p.add_argument("--no-compile", action="store_true")

    graph_p = sub.add_parser("graph", help="Run only graph/configure guard")
    graph_p.add_argument("--root", default=".")
    graph_p.add_argument("--allowlist", default="tests/architecture/allowlist.json")
    graph_p.add_argument("--today", default=_dt.date.today().isoformat())

    header_p = sub.add_parser("headers", help="Run only header guard")
    header_p.add_argument("--root", default=".")
    header_p.add_argument("--allowlist", default="tests/architecture/allowlist.json")
    header_p.add_argument("--today", default=_dt.date.today().isoformat())
    header_p.add_argument("--no-compile", action="store_true")

    scope_p = sub.add_parser("scope", help="Check git changes against a trusted task scope")
    scope_p.add_argument("--root", default=".")
    scope_p.add_argument("--scope", required=True)

    args = parser.parse_args(argv)
    root = Path(args.root).resolve()

    if args.command == "scope":
        scope_file = Path(args.scope)
        if not scope_file.is_absolute():
            scope_file = (root / scope_file).resolve()
        vs = scope_violations(root, scope_file)
        if vs:
            print_violations(vs)
            return 1
        print(f"OK: task scope guards passed ({scope_file.name})")
        return 0

    try:
        today = _dt.date.fromisoformat(args.today)
    except ValueError as exc:
        print_violations([violation("invalid-argument", target="guard", source="CLI", destination="--today", detail=str(exc))])
        return 2
    allowlist_path = Path(args.allowlist)
    if not allowlist_path.is_absolute():
        allowlist_path = (root / allowlist_path).resolve()
    allowlist_rel = posix_rel(allowlist_path, root)
    try:
        allowlist = load_allowlist(allowlist_path)
    except Exception as exc:
        print_violations([violation("invalid-allowlist-schema", target="allowlist", source=allowlist_rel, destination=str(allowlist_path), detail=f"cannot load allowlist: {exc}")])
        return 1
    if not isinstance(allowlist, dict):
        print_violations([violation("invalid-allowlist-schema", target="allowlist", source=allowlist_rel, destination=str(allowlist_path), detail="allowlist must be a JSON object")])
        return 1
    allowlist["_root"] = str(root)
    schema_vs = validate_allowlist_schema(allowlist, allowlist_rel)
    if schema_vs:
        print_violations(schema_vs)
        return 1
    model = parse_build(root)

    graph_rules = {
        "unknown-production-target",
        "missing-declared-target",
        "unresolved-generator-expression",
        "unresolved-cmake-variable",
        "foreign-implementation-source",
        "qt-in-pure-target",
        "forbidden-direct-link",
        "forbidden-sqlite-link",
        "unapproved-usage-requirement",
        "unapproved-include-root",
        "dependency-cycle",
        "missing-required-suite",
    }
    header_rules = {
        "qt-in-pure-target",
        "unresolved-project-include",
        "forbidden-test-include",
        "forbidden-internal-include",
        "internal-header-in-public-closure",
        "forbidden-direct-include",
        "unapproved-export-boundary",
        "unapproved-resolved-include",
        "forbidden-qualified-reference",
        "forbidden-forward-declaration",
        "operational-declaration-in-value-closure",
        "public-header-compile-failure",
        "source-read-failure",
    }
    if args.command == "graph":
        vs = apply_exceptions(graph_violations(root, allowlist, model), allowlist, today, allowlist_rel, graph_rules)
    elif args.command == "headers":
        vs = apply_exceptions(header_violations(root, allowlist, model, compile_headers=not args.no_compile), allowlist, today, allowlist_rel, header_rules)
    else:
        vs, model, allowlist = run_check(root, allowlist_path, not args.no_compile, today)

    if vs:
        print_violations(vs)
        return 1
    print(f"OK: architecture guards passed (model: {MODEL})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
