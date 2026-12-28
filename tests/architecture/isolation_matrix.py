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
        # Legacy desktop sources stay directly under src/ until the GUI file move.
        for child in sorted((root / "src").iterdir()):
            if child.is_file() and child.suffix in {".cpp", ".h", ".toml"}:
                copy_path(child, stage / "src" / child.name)
    for test_mod in row.get("test_modules", []):
        src = root / "tests" / test_mod
        if src.exists():
            copy_path(src, stage / "tests" / test_mod)
    if "interaction" in modules and (root / "tests/simulation").exists():
        # Interaction tests include ../simulation/fixtures.h; do not register its CMake.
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


def configure_and_build(stage: Path, build: Path, row: Dict[str, Any], testing: bool, root: Path) -> subprocess.CompletedProcess:
    cmake_args = [
        "cmake", "-S", str(stage), "-B", str(build),
        f"-DCHAOS_BUILD_GUI={'ON' if row.get('gui') else 'OFF'}",
        f"-DBUILD_TESTING={'ON' if testing else 'OFF'}",
    ]
    if not row.get("qt"):
        cmake_args.append("-DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON")
    env = os.environ.copy()
    env.pop("PYTHONPATH", None)
    if row.get("qt"):
        qt_prefix = root / "build/toolchain/Qt/6.12.1/gcc_64"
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
            names.append(m.group(1))
    return names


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
            assert "Qt6_DIR:" not in cache, f"{row_id}: Qt discovery leaked into pure build"
        for target in row.get("product_targets", []):
            artifact = build_off / target
            archive = build_off / ("lib" + target + ".a")
            assert artifact.exists() or archive.exists(), (
                f"{row_id}: product target {target} artifact missing in BUILD_TESTING=OFF build"
            )
        for test_target in row.get("test_targets", []):
            found = list(build_off.rglob(test_target))
            assert not found, f"{row_id}: test executable {test_target} was built with BUILD_TESTING=OFF"
        off_tests = registered_tests(build_off)
        assert not off_tests, f"{row_id}: tests registered with BUILD_TESTING=OFF: {off_tests}"

        # Testing build: build and run only this row's registered suites.
        on_proc = configure_and_build(stage, build_on, row, testing=True, root=root)
        if on_proc.returncode != 0:
            raise AssertionError(f"{row_id}: BUILD_TESTING=ON build failed\n{on_proc.stdout}\n{on_proc.stderr}")
        if not row.get("qt"):
            cache = (build_on / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
            assert "Qt6_DIR:" not in cache, f"{row_id}: Qt discovery leaked into pure test build"
        on_tests = registered_tests(build_on)
        expected_suites = list(row.get("suites", []))
        missing = [s for s in expected_suites if s not in on_tests]
        assert not missing, f"{row_id}: missing required suites {missing}; registered={on_tests}"
        unexpected = [s for s in on_tests if s not in expected_suites]
        assert not unexpected, f"{row_id}: unexpected test registrations outside isolation row: {unexpected}"
        test_proc = run_command(
            ["ctest", "--test-dir", str(build_on), "--output-on-failure", "--no-tests=error"],
            build_on,
            timeout=1200,
        )
        if test_proc.returncode != 0:
            raise AssertionError(f"{row_id}: ctest failed\n{test_proc.stdout}\n{test_proc.stderr}")
        print(f"PASS {row_id}: product-only build clean; {len(expected_suites)} suites passed at {repo_rev}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Run the module isolation matrix")
    parser.add_argument("--root", default=".")
    parser.add_argument("--config", default=str(HERE / "isolation-matrix.json"))
    parser.add_argument("--allowlist", default=str(HERE / "allowlist.json"))
    parser.add_argument("--row", action="append", default=[], help="Run only the named row (repeatable)")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    allowlist = json.loads(Path(args.allowlist).read_text(encoding="utf-8"))
    config = json.loads(Path(args.config).read_text(encoding="utf-8"))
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
            existing = [target for target in row.get("product_targets", []) if target in build_model.targets]
            if existing:
                failures += 1
                print(f"FAIL {row['id']}: planned row target(s) now exist ({', '.join(existing)}); activate this matrix row", file=sys.stderr)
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
