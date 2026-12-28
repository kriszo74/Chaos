#!/usr/bin/env python3
# Architecture and task-scope guard for the five-module migration.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).

from __future__ import annotations

import argparse
import datetime as _dt
import fnmatch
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
SOURCE_SUFFIXES = {".h", ".hpp", ".hh", ".hxx", ".c", ".cc", ".cpp", ".cxx"}
SKIP_TREES = {"build", ".git", "_bmad", "_bmad-output", ".agents", ".claude", ".bmad-loop"}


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


def _required_exception_fields(ex: Dict[str, Any]) -> List[str]:
    required_strings = ["id", "kind", "owner", "approved_by", "expires_on", "removal_trigger", "rule"]
    bad = [key for key in required_strings if not isinstance(ex.get(key), str) or not ex[key].strip()]
    match = ex.get("match")
    if not isinstance(match, dict) or not match:
        bad.append("match")
    else:
        for key, expected in match.items():
            if not isinstance(key, str) or not key.strip():
                bad.append("match")
                break
            if isinstance(expected, list):
                if not expected or not all(isinstance(value, str) and value.strip() for value in expected):
                    bad.append("match")
                    break
            elif not isinstance(expected, str) or not expected.strip():
                bad.append("match")
                break
    return bad


def validate_allowlist_schema(allowlist: Dict[str, Any], allowlist_rel: str) -> List[Dict[str, Any]]:
    vs: List[Dict[str, Any]] = []
    def invalid(destination: str, detail: str) -> None:
        vs.append(violation("invalid-allowlist-schema", target="allowlist", source=allowlist_rel, destination=destination, detail=detail))
    if not isinstance(allowlist.get("owner"), str) or not allowlist["owner"].strip():
        invalid("owner", "owner must be a non-empty string")
    modules = allowlist.get("modules")
    if not isinstance(modules, dict) or not modules:
        invalid("modules", "modules must be a non-empty object")
        modules = {}
    for mod_name, mod in modules.items():
        if not isinstance(mod, dict):
            invalid(f"modules.{mod_name}", "module must be an object")
            continue
        for key in ("path", "production_targets", "test_targets", "source_paths", "pure", "planned"):
            if key not in mod:
                invalid(f"modules.{mod_name}.{key}", "missing required module field")
        if "path" in mod and (not isinstance(mod["path"], str) or not mod["path"].strip()):
            invalid(f"modules.{mod_name}.path", "path must be a non-empty string")
        for key in ("production_targets", "test_targets", "source_paths"):
            if key in mod and (not isinstance(mod[key], list) or not all(isinstance(v, str) and v.strip() for v in mod[key])):
                invalid(f"modules.{mod_name}.{key}", f"{key} must be a list of non-empty strings")
        for key in ("pure", "planned"):
            if key in mod and not isinstance(mod[key], bool):
                invalid(f"modules.{mod_name}.{key}", f"{key} must be boolean")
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
        if not isinstance(value, dict) or not all(isinstance(k, str) and isinstance(v, list) and all(isinstance(p, str) for p in v) for k, v in value.items()):
            invalid(key, f"{key} must map target names to lists of paths")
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
        if active_rules is not None and not (_exception_rules(ex) & active_rules):
            # A partial subcommand only judges exceptions in its own rule domain.
            continue
        missing = _required_exception_fields(ex)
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

    used: Set[str] = set()
    for v in violations:
        matched = None
        for ex in valid:
            if exception_matches(ex, v):
                matched = ex
                used.add(str(ex["id"]))
                break
        if matched:
            # Suppressed by an approved, current exception.
            continue
        out.append(v)

    for ex in valid:
        if str(ex["id"]) not in used:
            out.append(violation(
                "unused-exception",
                target=ex["id"],
                source=allowlist_rel,
                destination=ex.get("rule", ""),
                detail="approved exception did not match any current violation",
            ))
    return out


def exception_matches(ex: Dict[str, Any], v: Dict[str, Any]) -> bool:
    match = ex.get("match", {})
    if not isinstance(match, dict) or not match:
        return False
    for key, expected in match.items():
        actual = v.get(key)
        if isinstance(expected, list):
            if actual not in expected:
                return False
            continue
        if expected == "*":
            continue
        if isinstance(actual, str) and isinstance(expected, str):
            if not fnmatch.fnmatchcase(actual, expected):
                return False
        elif actual != expected:
            return False
    return True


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


def _strip_cmake_comments(text: str) -> str:
    result: List[str] = []
    for line in text.splitlines():
        out: List[str] = []
        in_quote = False
        escaped = False
        for char in line:
            if escaped:
                out.append(char)
                escaped = False
                continue
            if char == "\\":
                out.append(char)
                escaped = True
                continue
            if char == '"':
                in_quote = not in_quote
                out.append(char)
                continue
            if char == "#" and not in_quote:
                break
            out.append(char)
        result.append("".join(out))
    return "\n".join(result)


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

    def lookup(self, name: str) -> str:
        for scope in reversed(self.scopes):
            if name in scope:
                return scope[name]
        return self.globals.get(name, "")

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

    def execute(self, commands: List[Command]) -> None:
        index = 0
        while index < len(commands):
            cmd = commands[index]
            name = cmd.name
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
        args = self.expand_args(cmd.args)
        file_rel = posix_rel(cmd.file, self.root)
        current_dir = cmd.file.parent

        if name == "set" and args:
            var = args[0]
            value = ";".join(args[1:])
            if self.scopes:
                self.scopes[-1][var] = value
            else:
                self.globals[var] = value
            return
        if name == "add_subdirectory" and args:
            subdir = (current_dir / args[0]).resolve()
            cmake = subdir / "CMakeLists.txt"
            self.execute_file(cmake)
            return
        if name == "add_library" and args:
            target_name = args[0]
            kind = args[1].upper() if len(args) > 1 and args[1].upper() in {"STATIC", "SHARED", "MODULE", "OBJECT", "INTERFACE"} else "STATIC"
            sources = args[2:] if len(args) > 2 and args[1].upper() in {"STATIC", "SHARED", "MODULE", "OBJECT", "INTERFACE"} else args[1:]
            self._add_target(target_name, kind, sources, current_dir, cmd.file)
            return
        if name in ("add_executable", "qt_add_executable") and args:
            target_name = args[0]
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
        for source in sources:
            if not source or source in ("PRIVATE", "PUBLIC", "INTERFACE"):
                continue
            target.sources.append(self.norm_path_arg(source, current_dir))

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
    rel_path = rel_path.lstrip("./")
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

    # Source ownership for production targets.
    for name, target in sorted(model.targets.items()):
        if name in test_map or name not in prod_map:
            continue
        mod_name = prod_map[name]
        patterns = _module_source_patterns(allowlist, mod_name)
        for source in target.sources:
            if not source or source.endswith("CMakeLists.txt"):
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
            item_target = model.targets.get(item)
            to_mod = prod_map.get(item) or test_map.get(item)
            if module.get("pure") and item.lower().startswith("qt"):
                vs.append(violation(
                    "qt-in-pure-target",
                    target=name,
                    source=cmake_rel(target.cmake_file),
                    destination=item,
                    detail=f"pure module {from_mod} links Qt",
                    module=from_mod,
                ))
                continue
            if to_mod is None and (item.startswith("chaos-") or item.startswith("space-view") or item in all_known_targets):
                if item not in model.targets:
                    vs.append(violation(
                        "unknown-production-target",
                        target=name,
                        source=cmake_rel(target.cmake_file),
                        destination=item,
                        detail="linked project target is not defined",
                        path=item,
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
                    destination=item,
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
                    destination=item,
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
                        destination=item,
                        detail=f"edge {from_mod} -> {to_mod} must be PRIVATE, got {visibility}",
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
                if visibility in ("PUBLIC", "INTERFACE") and item not in approved_items:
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


def strip_cpp_comments_and_strings(text: str) -> str:
    out: List[str] = []
    i = 0
    n = len(text)
    state = "code"
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state == "code":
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


def parse_includes(path: Path) -> List[IncludeDirective]:
    out: List[IncludeDirective] = []
    try:
        text = strip_cpp_comments(path.read_text(encoding="utf-8", errors="replace"))
    except Exception:
        return out
    for index, line in enumerate(text.splitlines(), start=1):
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
        for base in (self.root / "src", self.root / "tests", self.root / "cli"):
            if not base.exists():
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
        self.type_owner: Dict[str, Set[str]] = {}
        self._scan_types()

    def abs_path(self, rel_path: str) -> Path:
        return (self.root / rel_path).resolve()

    def _scan_types(self) -> None:
        for rel_path in sorted(self.project_files):
            mod = self.file_owner.get(rel_path)
            if not mod:
                continue
            try:
                stripped = strip_cpp_comments_and_strings(self.abs_path(rel_path).read_text(encoding="utf-8", errors="replace"))
            except Exception:
                continue
            for m in re.finditer(r"\b(?:class|struct|enum\s+class|enum\s+struct|union)\s+([A-Za-z_]\w*)\s*(?:final\s*)?(?:[:{])", stripped):
                self.type_owner.setdefault(m.group(1), set()).add(mod)

    def targets_for_file(self, rel_path: str) -> List[Target]:
        matches = []
        for target in self.model.targets.values():
            if rel_path in target.sources:
                matches.append(target)
        return matches

    def consumer_target(self, rel_path: str) -> Optional[str]:
        for target in self.targets_for_file(rel_path):
            if posix_rel(target.cmake_file, self.root).startswith("tests/") or target.name in self.test_map:
                return target.name
        for target in self.targets_for_file(rel_path):
            return target.name
        mod = self.file_owner.get(rel_path)
        if mod:
            return module_primary_target(self.allowlist, mod)
        return None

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
                linked = self.model.targets.get(item)
                if linked and (not transitive or vis in ("PUBLIC", "INTERFACE")):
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

    def is_project_include(self, include: IncludeDirective) -> bool:
        if include.name.startswith("chaos/") or include.name.startswith("simulation/") or include.name.startswith("interaction/") or include.name.startswith("tools/"):
            return True
        if include.name.endswith((".h", ".hpp")) and "/" in include.name:
            return True
        return False

    def scan_violations(self) -> List[Dict[str, Any]]:
        vs: List[Dict[str, Any]] = []
        self._violations = vs
        allowlist = self.allowlist
        allowed_edges = {(e.get("from"), e.get("to")) for e in allowlist.get("allowed_edges", [])}

        for rel_path in sorted(self.project_files):
            mod = self.file_owner.get(rel_path)
            if not mod:
                continue
            is_test = self.file_test.get(rel_path, False)
            target_name = self.consumer_target(rel_path) or module_primary_target(allowlist, mod)
            target_obj = self.model.targets.get(target_name)
            module = allowlist["modules"].get(mod, {})
            path_obj = self.abs_path(rel_path)
            try:
                raw_text = path_obj.read_text(encoding="utf-8", errors="replace")
            except Exception:
                continue
            stripped = strip_cpp_comments_and_strings(raw_text)

            # Direct includes, resolved includes, internal boundaries and Qt-in-pure.
            for include in parse_includes(path_obj):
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
                if module.get("pure") and re.match(r"^Q[A-Za-z0-9_]*$|^Qt", include.name):
                    vs.append(violation(
                        "qt-in-pure-target",
                        target=target_name,
                        source=rel_path,
                        destination=include.name,
                        detail=f"pure module {mod} includes Qt header at line {include.line}",
                        module=mod,
                    ))
                    continue
                resolved, resolved_rel, resolution_note = self.resolve_include(rel_path, include, target_obj)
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

            # Qualified references (including using-directives naming a module).
            ref_symbols: Dict[str, List[int]] = {}
            for m in re.finditer(r"\bchaos::([A-Za-z_]\w*)::([A-Za-z_]\w*)", stripped):
                line_no = stripped.count("\n", 0, m.start()) + 1
                provider_ns = m.group(1).replace("-", "_")
                provider = {"source_interaction": "source-interaction"}.get(provider_ns, provider_ns)
                if provider not in allowlist.get("modules", {}):
                    continue
                symbol = f"chaos::{m.group(1)}::{m.group(2)}"
                ref_symbols.setdefault(symbol, []).append(line_no)
            for m in re.finditer(r"\busing\s+namespace\s+chaos::([A-Za-z_]\w*)\s*;", stripped):
                line_no = stripped.count("\n", 0, m.start()) + 1
                provider_ns = m.group(1).replace("-", "_")
                provider = {"source_interaction": "source-interaction"}.get(provider_ns, provider_ns)
                if provider not in allowlist.get("modules", {}):
                    continue
                symbol = f"chaos::{m.group(1)}"
                ref_symbols.setdefault(symbol, []).append(line_no)
            for m in re.finditer(r"\bnamespace\s+[A-Za-z_]\w*\s*=\s*chaos::([A-Za-z_]\w*)\s*;", stripped):
                line_no = stripped.count("\n", 0, m.start()) + 1
                provider_ns = m.group(1).replace("-", "_")
                provider = {"source_interaction": "source-interaction"}.get(provider_ns, provider_ns)
                if provider not in allowlist.get("modules", {}):
                    continue
                symbol = f"chaos::{m.group(1)}"
                ref_symbols.setdefault(symbol, []).append(line_no)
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
            for m in re.finditer(r"\b(?:class|struct|enum\s+(?:class|struct)?)\s+([A-Za-z_]\w*)\s*;", stripped):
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
            for m in re.finditer(r"\bnamespace\s+chaos::([A-Za-z_]\w*)\s*\{", stripped):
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
            target_name = self.consumer_target(current)
            target = self.model.targets.get(target_name) if target_name else None
            if target is None and mod:
                tnames = self.allowlist["modules"].get(mod, {}).get("production_targets", [])
                for tn in tnames:
                    if tn in self.model.targets:
                        target = self.model.targets[tn]
                        break
            for include in parse_includes(path_obj):
                resolved = None
                for root_rel in (self.module_usage_roots(mod) if mod else []):
                    candidate = (self.root / root_rel).resolve() / include.name
                    if candidate.exists() and candidate.is_file():
                        resolved = candidate.resolve()
                        break
                if resolved is None:
                    candidate = path_obj.parent / include.name
                    if candidate.exists() and candidate.is_file():
                        resolved = candidate.resolve()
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
            target_name = self.consumer_target(public_rel) or module_primary_target(self.allowlist, mod)
            closure, edges = self._closure(public_rel)
            for rel_file in sorted(closure):
                if rel_file == public_rel:
                    continue
                if is_internal_path(rel_file, self.provider_for(rel_file), self.allowlist):
                    offending_edge = next((e for e in edges if e[1] == rel_file), None)
                    source_for = offending_edge[0] if offending_edge else public_rel
                    detail = f"resolved include closure reaches internal header"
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
                    except Exception:
                        continue
                    # Data-only headers must not declare/define callable operations.
                    pattern = re.compile(
                        r"(?m)^\s*(?!using\b|typedef\b|return\b|if\b|for\b|while\b|switch\b|static_assert\b|sizeof\b|alignof\b)"
                        r"[A-Za-z_][\w:<>,\s*&]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*"
                        r"(?:const\s*)?(?:noexcept\s*)?(?:\{|;)"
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
                cmd = [os.environ.get("CXX", "c++"), "-std=c++17", "-fsyntax-only", *extra_flags]
                for inc in inc_dirs:
                    cmd.extend(["-I", str((self.root / inc).resolve())])
                cmd.append(str(src))
                try:
                    proc = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
                    if proc.returncode != 0:
                        first = (proc.stderr or proc.stdout).strip().splitlines()
                        msg = first[0] if first else f"exit {proc.returncode}"
                        vs.append(violation(
                            "public-header-compile-failure",
                            target=self.consumer_target(public_rel) or module_primary_target(self.allowlist, mod),
                            source=public_rel,
                            destination=include_name,
                            detail=f"standalone compile failed: {msg}",
                            module=mod,
                        ))
                except subprocess.TimeoutExpired:
                    vs.append(violation(
                        "public-header-compile-failure",
                        target=self.consumer_target(public_rel) or module_primary_target(self.allowlist, mod),
                        source=public_rel,
                        destination=include_name,
                        detail="standalone compile timed out after 30 seconds",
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


def scope_violations(root: Path, scope_path: Path) -> List[Dict[str, Any]]:
    vs: List[Dict[str, Any]] = []
    root = root.resolve()
    scope_rel = posix_rel(scope_path, root)
    try:
        worktree_scope = load_json(scope_path)
    except Exception as exc:
        return [violation("invalid-scope", target="scope", source=scope_rel, destination=scope_rel, detail=str(exc))]
    scope = worktree_scope
    # Prefer the committed trusted scope record when the same scope file is tracked at HEAD.
    try:
        inside_rel = scope_path.resolve().relative_to(root).as_posix()
    except Exception:
        inside_rel = None
    if inside_rel:
        show_proc = git(root, "show", f"HEAD:{inside_rel}", check=False)
        if show_proc.returncode == 0:
            try:
                committed_scope = json.loads(show_proc.stdout)
                if isinstance(committed_scope, dict):
                    scope = committed_scope
            except Exception:
                pass
    for key in ("base", "allowed_paths", "approved_by", "ticket"):
        if key not in scope or scope[key] in ("", None, []):
            vs.append(violation("invalid-scope", target=str(scope.get("ticket", "scope")), source=scope_rel, destination=key, detail=f"missing required scope field {key}"))
    if vs:
        return vs
    base = str(scope["base"])
    if not isinstance(scope["allowed_paths"], list) or not all(isinstance(p, str) and p for p in scope["allowed_paths"]):
        return [violation("invalid-scope", target=str(scope.get("ticket", "scope")), source=scope_rel, destination="allowed_paths", detail="allowed_paths must be a non-empty list of path globs")]
    patterns = [str(p) for p in scope["allowed_paths"]]
    # Canonicalize recorded base and require it to exist and be reachable from HEAD.
    if git(root, "rev-parse", "--is-inside-work-tree", check=False).returncode != 0:
        return [violation("invalid-scope", target=str(scope.get("ticket", "scope")), source=scope_rel, destination="git", detail="not a git worktree")]
    base_check = git(root, "cat-file", "-e", f"{base}^{{commit}}", check=False)
    if base_check.returncode != 0:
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
                assert new is not None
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

    today = _dt.date.fromisoformat(args.today)
    allowlist_path = Path(args.allowlist)
    if not allowlist_path.is_absolute():
        allowlist_path = (root / allowlist_path).resolve()
    allowlist = load_allowlist(allowlist_path)
    allowlist["_root"] = str(root)
    allowlist_rel = posix_rel(allowlist_path, root)
    schema_vs = validate_allowlist_schema(allowlist, allowlist_rel)
    model = parse_build(root)

    graph_rules = {
        "unknown-production-target",
        "foreign-implementation-source",
        "qt-in-pure-target",
        "forbidden-direct-link",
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
        "forbidden-qualified-reference",
        "forbidden-forward-declaration",
        "operational-declaration-in-value-closure",
        "public-header-compile-failure",
    }
    if args.command == "graph":
        vs = apply_exceptions(graph_violations(root, allowlist, model), allowlist, today, allowlist_rel, graph_rules) + schema_vs
    elif args.command == "headers":
        vs = apply_exceptions(header_violations(root, allowlist, model, compile_headers=not args.no_compile), allowlist, today, allowlist_rel, header_rules) + schema_vs
    else:
        vs, model, allowlist = run_check(root, allowlist_path, not args.no_compile, today)

    if vs:
        print_violations(vs)
        return 1
    print(f"OK: architecture guards passed (model: {MODEL})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
