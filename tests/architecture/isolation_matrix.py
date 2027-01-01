#!/usr/bin/env python3
# Module isolation matrix runner for the five-module migration.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Any, Dict, List

sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent


def run_command(cmd: List[str], cwd: Path, timeout: int | None = None, env: Dict[str, str] | None = None) -> subprocess.CompletedProcess:
    if env is None:
        env = os.environ.copy()
        env.pop("PYTHONPATH", None)
    return subprocess.run(cmd, cwd=str(cwd), capture_output=True, text=True, timeout=timeout, env=env)


def copy_path(src: Path, dst: Path) -> None:
    if src.is_dir():
        shutil.copytree(src, dst, symlinks=False)
    else:
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)


def stage_project(root: Path, row: Dict[str, Any], allowlist: Dict[str, Any], stage: Path) -> None:
    (stage / "src").mkdir(parents=True, exist_ok=True)
    (stage / "tests").mkdir(parents=True, exist_ok=True)
    modules = row.get("modules", [])
    module_paths: Dict[str, str] = {}
    for mod_name in modules:
        mod = allowlist["modules"][mod_name]
        rel = mod.get("path", f"src/{mod_name}")
        module_paths[mod_name] = rel
        src = root / rel
        if src.exists():
            copy_path(src, stage / rel)
    if "gui" in modules:
        config = root / "src" / "config.toml"
        if config.exists():
            copy_path(config, stage / "src" / "config.toml")
    for test_mod in row.get("test_modules", []):
        src = root / "tests" / test_mod
        if src.exists():
            copy_path(src, stage / "tests" / test_mod)
    if row.get("test_modules") and (root / "tests/simulation").exists():
        # Shared fixture header tests/simulation/fixtures.h is copied for any
        # staged test row, but its CMake is not registered unless selected.
        if not (stage / "tests/simulation").exists():
            copy_path(root / "tests/simulation", stage / "tests/simulation")

    lines = [
        "# Generated isolation-matrix project (staged subset).",
        "cmake_minimum_required(VERSION 3.21)",
        "project(ChaosIsolation LANGUAGES CXX)",
        "option(CHAOS_BUILD_GUI \"Build the Qt desktop application\" ON)",
        "include(CTest)",
        "set(CMAKE_RUNTIME_OUTPUT_DIRECTORY \"${PROJECT_BINARY_DIR}\")",
        "set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY \"${PROJECT_BINARY_DIR}\")",
    ]
    for mod_name in modules:
        rel = module_paths[mod_name]
        if mod_name == "gui":
            lines.append("if(CHAOS_BUILD_GUI)")
            lines.append(f"    add_subdirectory({rel})")
            lines.append("endif()")
        else:
            lines.append(f"add_subdirectory({rel})")
    if row.get("test_modules"):
        lines.append("if(BUILD_TESTING)")
        for test_mod in row.get("test_modules", []):
            lines.append(f"    add_subdirectory(tests/{test_mod})")
        lines.append("endif()")
    (stage / "CMakeLists.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")


def row_environment(row: Dict[str, Any]) -> Dict[str, str]:
    env = os.environ.copy()
    env.pop("PYTHONPATH", None)
    for name in row.get("unset_env", []):
        env.pop(str(name), None)
    return env


QT_PREFIX_REL = Path("build/toolchain/Qt/6.12.1/gcc_64")


def main_worktree_root(root: Path) -> Path | None:
    proc = run_command(["git", "-C", str(root), "rev-parse", "--path-format=absolute", "--git-common-dir"], root)
    if proc.returncode != 0:
        return None
    common = Path(proc.stdout.strip()).resolve()
    if common.name != ".git":
        return None
    return common.parent


def resolve_qt_prefix(root: Path, environ: Dict[str, str] | None = None) -> Path:
    env = os.environ if environ is None else environ
    explicit = env.get("CHAOS_QT_PREFIX")
    if explicit:
        return Path(explicit)
    candidates = [root / QT_PREFIX_REL]
    main_root = main_worktree_root(root)
    if main_root is not None and main_root != root:
        candidates.append(main_root / QT_PREFIX_REL)
    for candidate in candidates:
        if candidate.exists():
            return candidate
    return candidates[0]


def configure_and_build(stage: Path, build: Path, row: Dict[str, Any], testing: bool, root: Path) -> subprocess.CompletedProcess:
    cmake_args = [
        "cmake", "-S", str(stage), "-B", str(build),
        f"-DCHAOS_BUILD_GUI={'ON' if row.get('gui') else 'OFF'}",
        f"-DBUILD_TESTING={'ON' if testing else 'OFF'}",
    ]
    if not row.get("qt"):
        cmake_args.append("-DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON")
    env = row_environment(row)
    if row.get("qt"):
        qt_prefix = resolve_qt_prefix(root, env)
        if qt_prefix.exists():
            existing = env.get("CMAKE_PREFIX_PATH", "")
            env["CMAKE_PREFIX_PATH"] = str(qt_prefix) + (":" + existing if existing else "")
    proc = run_command(cmake_args, stage, timeout=120, env=env)
    if proc.returncode != 0:
        return proc
    return run_command(["cmake", "--build", str(build), "--parallel", "3"], stage, timeout=600, env=env)


def registered_tests(build: Path) -> List[str]:
    proc = run_command(["ctest", "--test-dir", str(build), "-N"], build)
    if proc.returncode != 0:
        raise RuntimeError(f"ctest -N failed: {proc.stdout}{proc.stderr}")
    names: List[str] = []
    for line in proc.stdout.splitlines():
        m = re.match(r"\s*Test\s+#\d+:\s+(.+?)\s*$", line)
        if m:
            name = m.group(1)
            if name.endswith(" (Disabled)"):
                name = name[: -len(" (Disabled)")]
            names.append(name)
    return names


def _testcase_outcome_error(testcase: ET.Element) -> str | None:
    status = testcase.get("status")
    child_tags = {child.tag for child in list(testcase)}
    if status == "disabled":
        return "disabled outcome"
    if status == "fail" or "failure" in child_tags or "error" in child_tags:
        return "failed outcome"
    if status in ("notrun", "skipped") or "skipped" in child_tags:
        return "skipped outcome"
    if status == "run":
        return None
    return "malformed outcome"


def validate_junit_outcomes(junit_path: Path, row_id: str, expected_suites: List[str]) -> int:
    """Return the verified passing count, or fail closed with row-and-case diagnostics."""
    try:
        xml_bytes = junit_path.read_bytes()
    except OSError as exc:
        raise AssertionError(f"{row_id}: unreadable JUnit result {junit_path}: {exc}") from exc
    try:
        root = ET.fromstring(xml_bytes)
    except ET.ParseError as exc:
        raise AssertionError(f"{row_id}: malformed JUnit result: {exc}") from exc
    if root.tag not in ("testsuite", "testsuites"):
        raise AssertionError(
            f"{row_id}: malformed JUnit result: unexpected root element {root.tag!r}"
        )
    outcomes: Dict[str, List[ET.Element]] = {}
    for testcase in root.iter("testcase"):
        name = testcase.get("name")
        if not name or not name.strip():
            raise AssertionError(f"{row_id}: malformed JUnit result: testcase without name")
        outcomes.setdefault(name, []).append(testcase)
    errors: List[str] = []
    seen_expected: set[str] = set()
    for name in expected_suites:
        if name in seen_expected:
            errors.append(f"{row_id}: {name}: duplicate expected suite")
        seen_expected.add(name)
    for name in expected_suites:
        cases = outcomes.get(name, [])
        if not cases:
            errors.append(f"{row_id}: {name}: missing outcome")
        elif len(cases) > 1:
            errors.append(f"{row_id}: {name}: duplicate outcome")
        else:
            outcome_error = _testcase_outcome_error(cases[0])
            if outcome_error is not None:
                errors.append(f"{row_id}: {name}: {outcome_error}")
    expected_set = set(expected_suites)
    for name in sorted(set(outcomes) - expected_set):
        if len(outcomes[name]) > 1:
            errors.append(f"{row_id}: {name}: duplicate outcome")
        errors.append(f"{row_id}: {name}: unexpected outcome")
    if errors:
        raise AssertionError("; ".join(errors))
    return len(expected_suites)


def run_row(root: Path, allowlist: Dict[str, Any], row: Dict[str, Any], repo_rev: str) -> None:
    row_id = row["id"]
    if row.get("planned"):
        print(f"SKIP {row_id}: planned - {row.get('note', 'target not implemented yet')}")
        return
    print(f"ROW {row_id}: staging isolated project")
    with tempfile.TemporaryDirectory(prefix=f"chaos-isolation-{row_id}-") as tmp:
        stage = Path(tmp) / "stage"
        build_on = Path(tmp) / "build-testing-on"
        build_off = Path(tmp) / "build-testing-off"
        stage.mkdir()
        stage_project(root, row, allowlist, stage)

        # Product-only build: all enabled product targets build, no tests/probe/registrations.
        off_proc = configure_and_build(stage, build_off, row, testing=False, root=root)
        if off_proc.returncode != 0:
            raise AssertionError(f"{row_id}: BUILD_TESTING=OFF build failed\n{off_proc.stdout}\n{off_proc.stderr}")
        if not row.get("qt"):
            cache = (build_off / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
            if "Qt6_DIR:" in cache:
                raise AssertionError(f"{row_id}: Qt discovery leaked into pure build")
        for target in row.get("product_targets", []):
            artifact = build_off / target
            archive = build_off / ("lib" + target + ".a")
            if not (artifact.exists() or archive.exists()):
                raise AssertionError(f"{row_id}: product target {target} artifact missing in BUILD_TESTING=OFF build")
        for test_target in row.get("test_targets", []):
            found = list(build_off.rglob(test_target))
            if found:
                raise AssertionError(f"{row_id}: test executable {test_target} was built with BUILD_TESTING=OFF")
        off_tests = registered_tests(build_off)
        if off_tests:
            raise AssertionError(f"{row_id}: tests registered with BUILD_TESTING=OFF: {off_tests}")

        # Testing build: build and run only this row's registered suites.
        on_proc = configure_and_build(stage, build_on, row, testing=True, root=root)
        if on_proc.returncode != 0:
            raise AssertionError(f"{row_id}: BUILD_TESTING=ON build failed\n{on_proc.stdout}\n{on_proc.stderr}")
        if not row.get("qt"):
            cache = (build_on / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
            if "Qt6_DIR:" in cache:
                raise AssertionError(f"{row_id}: Qt discovery leaked into pure test build")
        on_tests = registered_tests(build_on)
        expected_suites = list(row.get("suites", []))
        missing = [s for s in expected_suites if s not in on_tests]
        if missing:
            raise AssertionError(f"{row_id}: missing required suites {missing}; registered={on_tests}")
        unexpected = [s for s in on_tests if s not in expected_suites]
        if unexpected:
            raise AssertionError(f"{row_id}: unexpected test registrations outside isolation row: {unexpected}")
        junit_path = Path(tmp) / "ctest-junit.xml"
        junit_path.unlink(missing_ok=True)
        test_proc = run_command(
            [
                "ctest", "--test-dir", str(build_on), "--output-on-failure",
                "--no-tests=error", "--output-junit", str(junit_path),
            ],
            build_on,
            timeout=1200,
            env=row_environment(row),
        )
        try:
            verified = validate_junit_outcomes(junit_path, row_id, expected_suites)
        except AssertionError as exc:
            if test_proc.returncode != 0:
                raise AssertionError(
                    f"{exc}\n{row_id}: ctest failed\n{test_proc.stdout}\n{test_proc.stderr}"
                ) from exc
            raise
        if test_proc.returncode != 0:
            raise AssertionError(f"{row_id}: ctest failed\n{test_proc.stdout}\n{test_proc.stderr}")
        print(f"PASS {row_id}: product-only build clean; {verified} suites passed at {repo_rev}")


def _string_list(value: Any, label: str, errors: List[str], *, allow_empty: bool = True) -> List[str]:
    if not isinstance(value, list) or not all(isinstance(item, str) and item.strip() for item in value):
        errors.append(f"{label} must be a list of non-empty strings")
        return []
    if not allow_empty and not value:
        errors.append(f"{label} must not be empty")
    return list(value)


def production_dependency_errors(root: Path, allowlist: Dict[str, Any], config: Dict[str, Any]) -> List[str]:
    """Require every row's staged modules to include the transitive production links."""
    if not isinstance(config, dict) or not isinstance(config.get("rows"), list):
        return []
    sys.path.insert(0, str(HERE))
    import guard as architecture_guard  # local checker model for the actual CMake links

    try:
        model = architecture_guard.parse_build(root)
    except Exception as exc:
        return [f"cannot parse CMake build graph for isolation dependency closure: {exc}"]
    prod_map, test_map = architecture_guard.module_target_map(allowlist)
    modules = allowlist.get("modules", {})
    if not isinstance(modules, dict):
        modules = {}
    direct: Dict[str, set[str]] = {name: set() for name in modules}
    for target_name, target in model.targets.items():
        from_mod = prod_map.get(target_name) or test_map.get(target_name)
        if from_mod not in direct:
            continue
        for item, _visibility in target.links:
            resolved = model.aliases.get(item, item)
            to_mod = prod_map.get(resolved)
            if to_mod and to_mod != from_mod:
                direct[from_mod].add(to_mod)

    def closure(module: str) -> set[str]:
        required: set[str] = set()
        stack = [module]
        while stack:
            current = stack.pop()
            for dep in direct.get(current, ()):
                if dep not in required:
                    required.add(dep)
                    stack.append(dep)
        return required

    errors: List[str] = []
    for row in config.get("rows", []):
        if not isinstance(row, dict):
            continue
        row_id = row.get("id")
        if not isinstance(row_id, str) or not row_id.strip():
            continue
        row_modules = row.get("modules")
        if not isinstance(row_modules, list) or not all(isinstance(item, str) for item in row_modules):
            continue
        staged = set(row_modules)
        for module in sorted(staged):
            for missing in sorted(closure(module) - staged):
                errors.append(
                    f"{row_id}: modules omit required production dependency {missing} for {module}"
                )
    return errors


def config_policy_errors(config: Dict[str, Any], allowlist: Dict[str, Any], root: Path | None = None) -> List[str]:
    errors: List[str] = []
    if not isinstance(config, dict):
        return ["isolation matrix config must be a JSON object"]
    if isinstance(config.get("schema"), bool) or config.get("schema") != 1:
        errors.append("isolation matrix config schema must be 1")
    if not isinstance(config.get("owner"), str) or not config["owner"].strip():
        errors.append("isolation matrix config owner must be a non-empty string")
    modules = allowlist.get("modules", {})
    if not isinstance(modules, dict):
        modules = {}
    known_prod = {target for mod in modules.values() if isinstance(mod, dict) for target in mod.get("production_targets", [])}
    known_test = {target for mod in modules.values() if isinstance(mod, dict) for target in mod.get("test_targets", [])}
    rows = config.get("rows")
    if not isinstance(rows, list) or not rows:
        return errors + ["isolation matrix config has no rows"]
    seen_ids: set[str] = set()
    covered_modules: set[str] = set()
    covered_prod: set[str] = set()
    covered_test: set[str] = set()
    for index, row in enumerate(rows):
        if not isinstance(row, dict):
            errors.append(f"row[{index}] must be an object")
            continue
        row_id = row.get("id")
        if not isinstance(row_id, str) or not row_id.strip():
            errors.append(f"row[{index}] has no id")
            continue
        if row_id in seen_ids:
            errors.append(f"duplicate row id {row_id}")
        seen_ids.add(row_id)
        for key in ("planned", "gui", "qt"):
            if key not in row or not isinstance(row[key], bool):
                errors.append(f"{row_id}: {key} must be boolean")
        row_modules = _string_list(row.get("modules"), f"{row_id}: modules", errors, allow_empty=False)
        row_test_modules = _string_list(row.get("test_modules", []), f"{row_id}: test_modules", errors)
        row_products = _string_list(row.get("product_targets", []), f"{row_id}: product_targets", errors)
        row_tests = _string_list(row.get("test_targets", []), f"{row_id}: test_targets", errors)
        _string_list(row.get("suites", []), f"{row_id}: suites", errors)
        if "unset_env" in row:
            _string_list(row["unset_env"], f"{row_id}: unset_env", errors)
        if "note" in row and not isinstance(row["note"], str):
            errors.append(f"{row_id}: note must be a string")
        covered_modules.update(row_modules)
        covered_prod.update(row_products)
        covered_test.update(row_tests)
        for mod_name in row_modules + row_test_modules:
            if mod_name not in modules:
                errors.append(f"{row_id}: module {mod_name} is not declared in the allowlist")
        for target in row_products:
            if target not in known_prod:
                errors.append(f"{row_id}: product target {target} is not declared in the allowlist")
        for target in row_tests:
            if target not in known_test:
                errors.append(f"{row_id}: test target {target} is not declared in the allowlist")
    for mod_name in sorted(set(modules) - covered_modules):
        errors.append(f"module {mod_name} is not covered by any isolation matrix row")
    for target in sorted(known_prod - covered_prod):
        errors.append(f"product target {target} is not covered by any isolation matrix row")
    for target in sorted(known_test - covered_test):
        errors.append(f"test target {target} is not covered by any isolation matrix row")
    if root is not None:
        errors.extend(production_dependency_errors(root, allowlist, config))
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Run the module isolation matrix")
    parser.add_argument("--root", default=".")
    parser.add_argument("--config", default=str(HERE / "isolation-matrix.json"))
    parser.add_argument("--allowlist", default=str(HERE / "allowlist.json"))
    parser.add_argument("--row", action="append", default=[], help="Run only the named row (repeatable)")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    try:
        allowlist = json.loads(Path(args.allowlist).read_text(encoding="utf-8"))
        config = json.loads(Path(args.config).read_text(encoding="utf-8"))
    except Exception as exc:
        print(f"FAIL config: cannot load matrix or allowlist JSON: {exc}", file=sys.stderr)
        return 2
    policy_errors = config_policy_errors(config, allowlist, root)
    if policy_errors:
        for message in policy_errors:
            print(f"FAIL config: {message}", file=sys.stderr)
        return 2
    rev_proc = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"], capture_output=True, text=True)
    rev = rev_proc.stdout.strip() if rev_proc.returncode == 0 else "NO_VCS"
    print(f"Isolation matrix candidate revision: {rev}")
    selected = set(args.row)
    known_rows = {row["id"] for row in config["rows"]}
    unknown_rows = sorted(selected - known_rows)
    if unknown_rows:
        print(f"FAIL unknown isolation matrix row(s): {', '.join(unknown_rows)}", file=sys.stderr)
        return 2
    sys.path.insert(0, str(HERE))
    import guard as architecture_guard  # local checker model for planned-row activation
    build_model = architecture_guard.parse_build(root)
    failures = 0
    for row in config["rows"]:
        if selected and row["id"] not in selected:
            continue
        if row.get("planned"):
            existing_targets = [target for target in list(row.get("product_targets", [])) + list(row.get("test_targets", [])) if target in build_model.targets]
            existing_suites = [suite for suite in row.get("suites", []) if suite in build_model.tests]
            if existing_targets or existing_suites:
                failures += 1
                existing_text = ", ".join(existing_targets + existing_suites)
                print(f"FAIL {row['id']}: planned row target(s) now exist ({existing_text}); activate this matrix row", file=sys.stderr)
                continue
        try:
            run_row(root, allowlist, row, rev)
        except AssertionError as exc:
            failures += 1
            print(f"FAIL {row['id']}: {exc}", file=sys.stderr)
        except Exception as exc:
            failures += 1
            print(f"FAIL {row['id']}: {type(exc).__name__}: {exc}", file=sys.stderr)
    if failures:
        print(f"Isolation matrix FAILED: {failures} row(s)", file=sys.stderr)
        return 1
    print("Isolation matrix PASSED")
    return 0


if __name__ == "__main__":
    sys.exit(main())
