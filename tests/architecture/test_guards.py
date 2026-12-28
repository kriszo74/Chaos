#!/usr/bin/env python3
# Positive and negative fixture tests for the architecture and scope guards.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Callable, Dict, List, Optional, Sequence, Tuple

sys.dont_write_bytecode = True


HERE = Path(__file__).resolve().parent
GUARD = HERE / "guard.py"
FIXTURES = HERE / "fixtures"
TODAY = "2026-12-28"
PYTHON = sys.executable


def write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


def base_allowlist() -> Dict:
    return {
        "schema": 1,
        "owner": "integration",
        "modules": {
            "simulation": {
                "path": "src/simulation",
                "production_targets": ["chaos-simulation"],
                "test_targets": [],
                "source_paths": ["src/simulation/**"],
                "pure": True,
                "planned": False,
                "public_header_roots": ["src/simulation/include/**"],
                "value_header_roots": ["src/simulation/include/chaos/simulation/values/**"],
                "internal_paths": ["src/simulation/internal/**"],
            },
            "interaction": {
                "path": "src/interaction",
                "production_targets": ["chaos-interaction"],
                "test_targets": [],
                "source_paths": ["src/interaction/**"],
                "pure": True,
                "planned": False,
                "public_header_roots": ["src/interaction/include/**"],
                "value_header_roots": [],
                "internal_paths": ["src/interaction/internal/**"],
            },
            "gui": {
                "path": "src/gui",
                "production_targets": ["chaos"],
                "test_targets": [],
                "source_paths": ["src/gui/**"],
                "pure": False,
                "planned": False,
                "public_header_roots": [],
                "value_header_roots": [],
                "internal_paths": ["src/gui/internal/**"],
            },
        },
        "allowed_edges": [
            {"from": "gui", "to": "interaction"},
            {"from": "interaction", "to": "simulation", "visibility": "private"},
        ],
        "approved_exports": {
            "chaos-simulation": ["src/simulation/include"],
            "chaos-interaction": ["src/interaction/include", "src/simulation/include"],
            "chaos": [],
        },
        "approved_private_include_roots": {},
        "required_test_suites": ["chaos-simulation"],
        "exceptions": [],
    }


def make_base(root: Path) -> None:
    write(root / "CMakeLists.txt", """cmake_minimum_required(VERSION 3.21)
project(ChaosFixture LANGUAGES CXX)
add_subdirectory(src/simulation)
add_subdirectory(src/interaction)
add_subdirectory(src/gui)
add_subdirectory(tests)
""")
    write(root / "src/simulation/CMakeLists.txt", """add_library(chaos-simulation STATIC geometry.cpp)
target_include_directories(chaos-simulation PUBLIC
    "${PROJECT_SOURCE_DIR}/src/simulation/include")
""")
    write(root / "src/simulation/geometry.cpp", """#include "chaos/simulation/geometry.h"
""")
    write(root / "src/simulation/include/chaos/simulation/geometry.h", """#pragma once
#include "chaos/simulation/values/frame.h"
namespace chaos::simulation {
struct Geometry { Frame frame = 0; };
}
""")
    write(root / "src/simulation/include/chaos/simulation/values/frame.h", """#pragma once
#include <cstdint>
namespace chaos::simulation {
using Frame = std::int64_t;
}
""")
    write(root / "src/simulation/simulation.h", """#pragma once
namespace chaos::simulation {
class Simulation {};
}
""")
    write(root / "src/simulation/internal/secret.h", """#pragma once
namespace chaos::simulation {
inline int secret() { return 1; }
}
""")
    write(root / "src/interaction/CMakeLists.txt", """add_library(chaos-interaction STATIC session.cpp)
target_include_directories(chaos-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src/interaction/include"
    "${PROJECT_SOURCE_DIR}/src/simulation/include")
target_link_libraries(chaos-interaction PRIVATE chaos-simulation)
""")
    write(root / "src/interaction/session.cpp", """#include "chaos/interaction/session.h"
""")
    write(root / "src/interaction/include/chaos/interaction/session.h", """#pragma once
#include "chaos/simulation/values/frame.h"
namespace chaos::interaction {
struct FrameView { simulation::Frame frame = 0; };
}
""")
    write(root / "src/gui/CMakeLists.txt", """add_executable(chaos main.cpp)
target_link_libraries(chaos PRIVATE chaos-interaction)
""")
    write(root / "src/gui/main.cpp", """#include "chaos/interaction/session.h"
int main() { chaos::interaction::FrameView view; return view.frame == 0 ? 0 : 1; }
""")
    write(root / "tests/CMakeLists.txt", """add_test(NAME chaos-simulation COMMAND true)
""")
    write(root / "allowlist.json", json.dumps(base_allowlist(), indent=2) + "\n")


def run_guard(root: Path, *, allowlist: Optional[Path] = None, compile_headers: bool = True) -> subprocess.CompletedProcess:
    allowlist_path = allowlist or (root / "allowlist.json")
    cmd = [
        PYTHON, str(GUARD), "check",
        "--root", str(root),
        "--allowlist", str(allowlist_path),
        "--today", TODAY,
    ]
    if not compile_headers:
        cmd.append("--no-compile")
    return subprocess.run(cmd, capture_output=True, text=True)


def load_allowlist(root: Path) -> Dict:
    return json.loads((root / "allowlist.json").read_text(encoding="utf-8"))


def save_allowlist(root: Path, data: Dict) -> None:
    write(root / "allowlist.json", json.dumps(data, indent=2) + "\n")


CaseFn = Callable[[Path], None]


class TestRunner:
    def __init__(self) -> None:
        self.passed = 0
        self.failures: List[str] = []

    def case(self, name: str, fn: Callable[[], None]) -> None:
        try:
            fn()
            self.passed += 1
            print(f"PASS {name}")
        except AssertionError as exc:
            self.failures.append(f"{name}: {exc}")
            print(f"FAIL {name}: {exc}")
        except Exception as exc:  # pragma: no cover - diagnostic path
            self.failures.append(f"{name}: {type(exc).__name__}: {exc}")
            print(f"FAIL {name}: {type(exc).__name__}: {exc}")

    def expect_reject(self, name: str, mutate: CaseFn, expected: Sequence[Tuple[str, str]]) -> None:
        def run() -> None:
            with tempfile.TemporaryDirectory(prefix="chaos-arch-fixture-") as tmp:
                root = Path(tmp)
                make_base(root)
                mutate(root)
                proc = run_guard(root)
                output = proc.stdout + proc.stderr
                assert proc.returncode != 0, f"fixture unexpectedly passed:\n{output}"
                for line in output.splitlines():
                    if " | target=" in line:
                        for field in ("target=", "source=", "destination="):
                            assert field in line, f"violation line lacks {field}: {line}"
                for rule, text in expected:
                    matching = [line for line in output.splitlines() if rule in line and text in line]
                    assert matching, f"expected {rule!r} containing {text!r}; got:\n{output}"
        self.case(name, run)

    def expect_pass(self, name: str, mutate: Optional[CaseFn] = None) -> None:
        def run() -> None:
            with tempfile.TemporaryDirectory(prefix="chaos-arch-fixture-") as tmp:
                root = Path(tmp)
                make_base(root)
                if mutate:
                    mutate(root)
                proc = run_guard(root)
                output = proc.stdout + proc.stderr
                assert proc.returncode == 0, f"fixture unexpectedly failed:\n{output}"
        self.case(name, run)


# ---------------------------------------------------------------------------
# Graph fixtures


def mut_forbidden_link(root: Path) -> None:
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        "target_link_libraries(chaos PRIVATE chaos-interaction chaos-simulation)",
    ))


def mut_cycle(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "target_link_libraries(chaos-simulation PRIVATE chaos-interaction)\n")


def mut_unknown_target(root: Path) -> None:
    write(root / "src/extra.cpp", "int extra() { return 0; }\n")
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "add_library(chaos-extra STATIC ../extra.cpp)\n")


def mut_foreign_source(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "add_library(chaos-simulation STATIC geometry.cpp)",
        "add_library(chaos-simulation STATIC geometry.cpp ../gui/main.cpp)",
    ))


def mut_unapproved_include_root(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        '"${PROJECT_SOURCE_DIR}/src/simulation/include")',
        '"${PROJECT_SOURCE_DIR}/src/simulation/include" "${PROJECT_SOURCE_DIR}/src")',
    ))


def mut_unapproved_usage_requirement(root: Path) -> None:
    cmake = root / "src/interaction/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "target_link_libraries(chaos-interaction PRIVATE chaos-simulation)",
        "target_link_libraries(chaos-interaction PUBLIC chaos-simulation)",
    ))


def mut_compile_definition_usage(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "target_compile_definitions(chaos-simulation PUBLIC LEAK=1)\n")


def mut_qt_in_pure(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "target_link_libraries(chaos-simulation PUBLIC Qt6::Core)\n")


def mut_qt_discovery_in_pure(root: Path) -> None:
    cmake = root / "src/interaction/CMakeLists.txt"
    cmake.write_text("find_package(Qt6 REQUIRED COMPONENTS Core)\n" + cmake.read_text())


def mut_missing_suite(root: Path) -> None:
    write(root / "tests/CMakeLists.txt", "# suite removed\n")


def mut_reverse_model_edge(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["source-interaction"] = {
        "path": "src/source-interaction",
        "production_targets": ["chaos-source-interaction"],
        "test_targets": [],
        "source_paths": ["src/source-interaction/**"],
        "pure": True,
        "planned": False,
        "public_header_roots": [],
        "value_header_roots": [],
        "internal_paths": ["src/source-interaction/internal/**"],
    }
    data["approved_exports"]["chaos-source-interaction"] = []
    save_allowlist(root, data)
    write(root / "src/source-interaction/model.cpp", "int model() { return 0; }\n")
    write(root / "src/source-interaction/CMakeLists.txt", """add_library(chaos-source-interaction STATIC model.cpp)
target_link_libraries(chaos-source-interaction PRIVATE chaos-simulation)
""")
    main = root / "CMakeLists.txt"
    main.write_text(main.read_text().replace(
        "add_subdirectory(src/gui)",
        "add_subdirectory(src/source-interaction)\nadd_subdirectory(src/gui)",
    ))


def mut_unapproved_exception(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "missing-approval",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }]
    save_allowlist(root, data)


def mut_expired_exception(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "expired-bridge",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2020-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }]
    save_allowlist(root, data)


def mut_unused_exception(root: Path) -> None:
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "never-used",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }]
    save_allowlist(root, data)


def mut_used_exception(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "approved-matching-bridge",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }]
    save_allowlist(root, data)


def mut_exception_mismatch(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "mismatched-bridge",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-interaction"},
    }]
    save_allowlist(root, data)


def mut_unapproved_whitespace_exception(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "blank-approval",
        "kind": " ",
        "owner": "GUI",
        "approved_by": "   ",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }]
    save_allowlist(root, data)


def mut_invalid_visibility(root: Path) -> None:
    data = load_allowlist(root)
    data["allowed_edges"][1]["visibility"] = "privat"
    save_allowlist(root, data)


# ---------------------------------------------------------------------------
# Header fixtures


def mut_gui_import_value(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text('#include "chaos/interaction/session.h"\n#include "chaos/simulation/values/frame.h"\n' + main.read_text())


def mut_operation_leak(root: Path) -> None:
    frame = root / "src/simulation/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "using Frame = std::int64_t;",
        "using Frame = std::int64_t;\ninline int classify(Frame frame) { return static_cast<int>(frame); }",
    ))


def mut_value_internal_leak(root: Path) -> None:
    write(root / "src/simulation/other.h", """#pragma once
namespace chaos::simulation {
struct Other { int value = 0; };
}
""")
    frame = root / "src/simulation/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "#include <cstdint>",
        '#include <cstdint>\n#include "../../../../other.h"',
    ))


def mut_qt_include_in_pure(root: Path) -> None:
    source = root / "src/simulation/geometry.cpp"
    source.write_text(source.read_text() + "#include <QString>\n")


def mut_commented_include(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text('/* #include "chaos/simulation/values/frame.h" */\n' + main.read_text())


def mut_computed_include(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + '\n#define BAD_HEADER "chaos/simulation/values/frame.h"\n#include BAD_HEADER\n')


def mut_namespace_alias(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nnamespace sim = chaos::simulation;\n")


def mut_production_includes_test_fixture(root: Path) -> None:
    write(root / "tests/simulation/fixtures.h", """#pragma once
namespace fixtures { struct Data { int value = 0; }; }
""")
    source = root / "src/simulation/geometry.cpp"
    source.write_text(source.read_text() + '#include "../../tests/simulation/fixtures.h"\n')


def mut_test_target_forbidden_link(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["test_targets"] = ["chaos-test"]
    save_allowlist(root, data)
    write(root / "src/gui/test.cpp", """#include "chaos/interaction/session.h"
int main() { chaos::interaction::FrameView view; return view.frame == 0 ? 0 : 1; }
""")
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + """add_executable(chaos-test test.cpp)
target_link_libraries(chaos-test PRIVATE chaos-interaction chaos-simulation)
""")


def mut_relative_internal(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text('#include "../simulation/internal/secret.h"\n' + main.read_text())


def mut_public_indirect_internal(root: Path) -> None:
    detail = root / "src/interaction/include/chaos/interaction/detail.h"
    write(detail, """#pragma once
#include "../../../../simulation/internal/secret.h"
inline int detailValue() { return 1; }
""")
    header = root / "src/interaction/include/chaos/interaction/session.h"
    header.write_text(header.read_text().replace(
        '#include "chaos/simulation/values/frame.h"',
        '#include "chaos/simulation/values/frame.h"\n#include "detail.h"',
    ))


def mut_symlink_internal(root: Path) -> None:
    link = root / "src/interaction/include/chaos/interaction/link.h"
    target = root / "src/simulation/internal/secret.h"
    link.symlink_to(target)
    header = root / "src/interaction/include/chaos/interaction/session.h"
    header.write_text(header.read_text().replace(
        '#include "chaos/simulation/values/frame.h"',
        '#include "chaos/simulation/values/frame.h"\n#include "link.h"',
    ))


def mut_qualified_ref(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nvoid forbidden() { chaos::simulation::Geometry geometry; (void)geometry; }\n")


def mut_using_namespace(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nusing namespace chaos::simulation;\n")


def mut_forward_declaration(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nnamespace chaos::simulation { class Simulation; }\n")


def mut_public_header_compile_fail(root: Path) -> None:
    header = root / "src/interaction/include/chaos/interaction/session.h"
    header.write_text(header.read_text().replace(
        "struct FrameView { simulation::Frame frame = 0; };",
        "struct FrameView { simulation::Frame frame = missing_type; };",
    ))


# ---------------------------------------------------------------------------
# Scope fixtures


def git(repo: Path, *args: str, check: bool = True) -> subprocess.CompletedProcess:
    proc = subprocess.run(["git", "-C", str(repo), *args], capture_output=True, text=True)
    if check and proc.returncode != 0:
        raise AssertionError(f"git {' '.join(args)} failed: {proc.stderr}")
    return proc


def make_scope_repo(base: Path) -> Tuple[Path, Path, Dict]:
    repo = base / "repo"
    repo.mkdir()
    write(repo / "src/allowed/file.txt", "allowed base\n")
    write(repo / "src/allowed/other.txt", "other base\n")
    write(repo / "src/forbidden/file.txt", "forbidden base\n")
    write(repo / "tests/result/result.md", "base result\n")
    write(repo / "tests/architecture/allowlist.json", "{}\n")
    git(repo, "init", "-q")
    git(repo, "config", "user.email", "fixture@example.test")
    git(repo, "config", "user.name", "Fixture")
    git(repo, "add", ".")
    git(repo, "commit", "-q", "-m", "base")
    base_sha = git(repo, "rev-parse", "HEAD").stdout.strip()
    scope = {
        "ticket": "fixture",
        "base": base_sha,
        "approved_by": "integration owner",
        "owner": "fixture",
        "allowed_paths": [
            "src/allowed/**",
            "tests/result/**",
        ],
    }
    scope_path = base / "scope.json"
    write(scope_path, json.dumps(scope, indent=2) + "\n")
    return repo, scope_path, scope


def run_scope(repo: Path, scope_path: Path) -> subprocess.CompletedProcess:
    return subprocess.run(
        [PYTHON, str(GUARD), "scope", "--root", str(repo), "--scope", str(scope_path)],
        capture_output=True,
        text=True,
    )


def scope_case_allowed(mutate: Callable[[Path], None]) -> Callable[[], None]:
    def run() -> None:
        with tempfile.TemporaryDirectory(prefix="chaos-scope-fixture-") as tmp:
            repo, scope_path, _ = make_scope_repo(Path(tmp))
            mutate(repo)
            proc = run_scope(repo, scope_path)
            assert proc.returncode == 0, f"scope fixture unexpectedly failed:\n{proc.stdout}{proc.stderr}"
    return run


def scope_case_rejected(mutate: Callable[[Path], None], text: str) -> Callable[[], None]:
    def run() -> None:
        with tempfile.TemporaryDirectory(prefix="chaos-scope-fixture-") as tmp:
            repo, scope_path, _ = make_scope_repo(Path(tmp))
            mutate(repo)
            proc = run_scope(repo, scope_path)
            output = proc.stdout + proc.stderr
            assert proc.returncode != 0, f"scope fixture unexpectedly passed:\n{output}"
            assert "out-of-scope-path" in output and text in output, f"expected out-of-scope-path for {text!r}; got:\n{output}"
    return run


def mut_allowed_edit(repo: Path) -> None:
    write(repo / "src/allowed/file.txt", "changed\n")
    write(repo / "tests/result/new-result.md", "assigned result\n")


def mut_forbidden_unstaged(repo: Path) -> None:
    write(repo / "src/forbidden/file.txt", "changed\n")


def mut_forbidden_staged(repo: Path) -> None:
    write(repo / "src/forbidden/file.txt", "changed\n")
    git(repo, "add", "src/forbidden/file.txt")


def mut_forbidden_untracked(repo: Path) -> None:
    write(repo / "src/forbidden/new.txt", "new\n")


def mut_forbidden_deletion(repo: Path) -> None:
    git(repo, "rm", "-q", "src/forbidden/file.txt")


def mut_rename_forbidden_to_allowed(repo: Path) -> None:
    git(repo, "mv", "src/forbidden/file.txt", "tests/result/moved.txt")


def mut_rename_allowed_to_forbidden(repo: Path) -> None:
    git(repo, "mv", "src/allowed/other.txt", "src/forbidden/moved.txt")


def mut_committed_forbidden(repo: Path) -> None:
    write(repo / "src/forbidden/file.txt", "committed change\n")
    git(repo, "add", "src/forbidden/file.txt")
    git(repo, "commit", "-q", "-m", "forbidden change")


def mut_policy_expansion(repo: Path) -> None:
    write(repo / "tests/architecture/allowlist.json", '{"expanded": true}\n')


def test_trusted_committed_scope() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-scope-trusted-") as tmp:
        repo, _, _ = make_scope_repo(Path(tmp))
        head = git(repo, "rev-parse", "HEAD").stdout.strip()
        scope_file = repo / "tests/architecture/scope.json"
        trusted = {
            "ticket": "fixture",
            "base": head,
            "approved_by": "integration owner",
            "owner": "fixture",
            "allowed_paths": [
                "src/allowed/**",
                "tests/result/**",
                "tests/architecture/scope.json",
            ],
        }
        write(scope_file, json.dumps(trusted, indent=2) + "\n")
        git(repo, "add", "tests/architecture/scope.json")
        git(repo, "commit", "-q", "-m", "trusted scope")
        # A worker rewrites its own scope record to allow the forbidden path.
        widened = dict(trusted)
        widened["allowed_paths"] = list(trusted["allowed_paths"]) + ["src/forbidden/**"]
        write(scope_file, json.dumps(widened, indent=2) + "\n")
        write(repo / "src/forbidden/file.txt", "worker edit\n")
        proc = run_scope(repo, scope_file)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, f"trusted committed scope fixture unexpectedly passed:\n{output}"
        assert "out-of-scope-path" in output and "src/forbidden/file.txt" in output, output


def test_isolation_matrix_fixture() -> None:
    import contextlib
    import io
    sys.path.insert(0, str(HERE))
    import isolation_matrix

    with tempfile.TemporaryDirectory(prefix="chaos-matrix-fixture-") as tmp:
        root = Path(tmp)
        write(root / "src/simulation/CMakeLists.txt", "add_library(chaos-simulation STATIC source.cpp)\n")
        write(root / "src/simulation/source.cpp", "int fixtureValue() { return 0; }\n")
        write(root / "tests/simulation/CMakeLists.txt", """add_executable(fixture-test test.cpp)
add_test(NAME fixture-suite COMMAND fixture-test)
""")
        write(root / "tests/simulation/test.cpp", "int main() { return 0; }\n")
        allowlist = {
            "modules": {
                "simulation": {
                    "path": "src/simulation",
                    "production_targets": ["chaos-simulation"],
                    "test_targets": ["fixture-test"],
                    "source_paths": ["src/simulation/**"],
                    "pure": True,
                    "planned": False,
                    "public_header_roots": [],
                    "value_header_roots": [],
                    "internal_paths": [],
                }
            }
        }
        row = {
            "id": "fixture-row",
            "planned": False,
            "modules": ["simulation"],
            "test_modules": ["simulation"],
            "product_targets": ["chaos-simulation"],
            "test_targets": ["fixture-test"],
            "suites": ["fixture-suite"],
            "gui": False,
            "qt": False,
        }
        with contextlib.redirect_stdout(io.StringIO()):
            isolation_matrix.run_row(root, allowlist, row, "fixture-revision")
        # An unexpected registered suite must fail the isolation assertion.
        write(root / "tests/simulation/CMakeLists.txt", """add_executable(fixture-test test.cpp)
add_test(NAME fixture-suite COMMAND fixture-test)
add_test(NAME unexpected-suite COMMAND fixture-test)
""")
        try:
            with contextlib.redirect_stdout(io.StringIO()):
                isolation_matrix.run_row(root, allowlist, row, "fixture-revision")
        except AssertionError as exc:
            assert "unexpected test registrations" in str(exc), str(exc)
        else:
            raise AssertionError("isolation matrix unexpectedly accepted an extra suite")


# ---------------------------------------------------------------------------
# Static legal fixture and live repository


def test_legal_fixture() -> None:
    fixture = FIXTURES / "legal-frame-view-reader"
    proc = subprocess.run(
        [PYTHON, str(GUARD), "check", "--root", str(fixture), "--allowlist", str(fixture / "allowlist.json"), "--today", TODAY],
        capture_output=True,
        text=True,
    )
    assert proc.returncode == 0, f"legal FrameView fixture failed guard check:\n{proc.stdout}{proc.stderr}"
    include_roots = [
        fixture / "src/interaction/include",
        fixture / "src/simulation/values/include",
    ]
    cmd = [os.environ.get("CXX", "c++"), "-std=c++17", "-fsyntax-only"]
    for inc in include_roots:
        cmd.extend(["-I", str(inc)])
    cmd.append(str(fixture / "reader.cpp"))
    compile_proc = subprocess.run(cmd, capture_output=True, text=True)
    assert compile_proc.returncode == 0, f"legal FrameView reader did not compile:\n{compile_proc.stderr}"


def test_current_legal_reader(repo: Path) -> None:
    source = FIXTURES / "current/legal_frame_view_reader.cpp"
    cmd = [os.environ.get("CXX", "c++"), "-std=c++17", "-fsyntax-only", "-I", str(repo / "src"), str(source)]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    assert proc.returncode == 0, f"current legal FrameView reader did not compile:\n{proc.stderr}"


def test_live_repo(repo: Path) -> None:
    allowlist = repo / "tests/architecture/allowlist.json"
    proc = subprocess.run(
        [PYTHON, str(GUARD), "check", "--root", str(repo), "--allowlist", str(allowlist)],
        capture_output=True,
        text=True,
    )
    assert proc.returncode == 0, f"live architecture guards failed:\n{proc.stdout}{proc.stderr}"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=str(HERE.parents[1]))
    args = parser.parse_args()
    repo = Path(args.root).resolve()
    runner = TestRunner()

    runner.case("positive: legal FrameView reader fixture passes and compiles", test_legal_fixture)
    runner.case("positive: current legal FrameView reader compiles", lambda: test_current_legal_reader(repo))
    runner.case("positive: live repository graph and header guards pass", lambda: test_live_repo(repo))
    runner.expect_pass("positive: baseline fixture project passes")
    runner.expect_pass("positive: approved matching exception suppresses violation", mut_used_exception)
    runner.expect_pass("positive: commented-out include is ignored", mut_commented_include)

    # Graph negatives.
    runner.expect_reject("graph: forbidden direct link", mut_forbidden_link, [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: dependency cycle", mut_cycle, [("dependency-cycle", "chaos-simulation")])
    runner.expect_reject("graph: unknown production target", mut_unknown_target, [("unknown-production-target", "chaos-extra")])
    runner.expect_reject("graph: foreign implementation source", mut_foreign_source, [("foreign-implementation-source", "src/gui/main.cpp")])
    runner.expect_reject("graph: unauthorized test target cross-module link", mut_test_target_forbidden_link,
                         [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: invalid allowlist schema", mut_invalid_visibility,
                         [("invalid-allowlist-schema", "visibility")])
    runner.expect_reject("graph: unapproved include root", mut_unapproved_include_root, [("unapproved-include-root", "destination=src")])
    runner.expect_reject("graph: unapproved usage requirement", mut_unapproved_usage_requirement, [("unapproved-usage-requirement", "chaos-simulation")])
    runner.expect_reject("graph: exported compile definition rejected", mut_compile_definition_usage,
                         [("unapproved-usage-requirement", "LEAK=1")])
    runner.expect_reject("graph: Qt link in pure target", mut_qt_in_pure, [("qt-in-pure-target", "Qt6::Core")])
    runner.expect_reject("graph: Qt discovery in pure module", mut_qt_discovery_in_pure, [("qt-in-pure-target", "Qt6")])
    runner.expect_reject("graph: reverse model edge rejected", mut_reverse_model_edge,
                         [("forbidden-direct-link", "chaos-source-interaction")])
    runner.expect_reject("graph: missing required suite", mut_missing_suite, [("missing-required-suite", "chaos-simulation")])
    runner.expect_reject("exceptions: unapproved exception", mut_unapproved_exception, [("unapproved-exception", "missing-approval")])
    runner.expect_reject("exceptions: whitespace approval rejected", mut_unapproved_whitespace_exception,
                         [("unapproved-exception", "blank-approval")])
    runner.expect_reject("exceptions: expired exception", mut_expired_exception, [("expired-exception", "expired-bridge")])
    runner.expect_reject("exceptions: unused exception", mut_unused_exception, [("unused-exception", "never-used")])
    runner.expect_reject("exceptions: mismatched exception does not suppress", mut_exception_mismatch,
                         [("forbidden-direct-link", "chaos-simulation"), ("unused-exception", "mismatched-bridge")])

    # Header negatives.
    runner.expect_reject("headers: GUI imports Simulation value directly", mut_gui_import_value,
                         [("forbidden-direct-include", "chaos/simulation/values/frame.h")])
    runner.expect_reject("headers: transitive operation leak in value closure", mut_operation_leak,
                         [("operational-declaration-in-value-closure", "classify")])
    runner.expect_reject("headers: non-value data header in value closure", mut_value_internal_leak,
                         [("operational-declaration-in-value-closure", "src/simulation/other.h"),
                          ("operational-declaration-in-value-closure", "non-value header")])
    runner.expect_reject("headers: Qt include in pure target", mut_qt_include_in_pure,
                         [("qt-in-pure-target", "QString")])
    runner.expect_reject("headers: computed macro include rejected", mut_computed_include,
                         [("unresolved-project-include", "BAD_HEADER")])
    runner.expect_reject("headers: namespace alias rejected", mut_namespace_alias,
                         [("forbidden-qualified-reference", "chaos::simulation")])
    runner.expect_reject("headers: production code cannot include test fixture", mut_production_includes_test_fixture,
                         [("forbidden-test-include", "tests/simulation/fixtures.h")])
    runner.expect_reject("headers: relative internal include", mut_relative_internal,
                         [("forbidden-internal-include", "src/simulation/internal/secret.h")])
    runner.expect_reject("headers: public header indirectly includes internal", mut_public_indirect_internal,
                         [("internal-header-in-public-closure", "src/simulation/internal/secret.h")])
    runner.expect_reject("headers: symlink resolves to internal header", mut_symlink_internal,
                         [("internal-header-in-public-closure", "src/simulation/internal/secret.h")])
    runner.expect_reject("headers: forbidden qualified reference/call", mut_qualified_ref,
                         [("forbidden-qualified-reference", "chaos::simulation::Geometry")])
    runner.expect_reject("headers: forbidden using-directive", mut_using_namespace,
                         [("forbidden-qualified-reference", "chaos::simulation")])
    runner.expect_reject("headers: forbidden forward declaration", mut_forward_declaration,
                         [("forbidden-forward-declaration", "Simulation")])
    runner.expect_reject("headers: public header standalone compile failure", mut_public_header_compile_fail,
                         [("public-header-compile-failure", "chaos/interaction/session.h")])

    # Scope fixtures.
    runner.case("scope: assigned edits and result accepted", scope_case_allowed(mut_allowed_edit))
    runner.case("scope: unauthorized unstaged edit rejected", scope_case_rejected(mut_forbidden_unstaged, "src/forbidden/file.txt"))
    runner.case("scope: unauthorized staged edit rejected", scope_case_rejected(mut_forbidden_staged, "src/forbidden/file.txt"))
    runner.case("scope: unauthorized untracked path rejected", scope_case_rejected(mut_forbidden_untracked, "src/forbidden/new.txt"))
    runner.case("scope: unauthorized deletion rejected", scope_case_rejected(mut_forbidden_deletion, "src/forbidden/file.txt"))
    runner.case("scope: rename old side outside scope rejected", scope_case_rejected(mut_rename_forbidden_to_allowed, "src/forbidden/file.txt"))
    runner.case("scope: rename new side outside scope rejected", scope_case_rejected(mut_rename_allowed_to_forbidden, "src/forbidden/moved.txt"))
    runner.case("scope: committed unauthorized edit rejected", scope_case_rejected(mut_committed_forbidden, "src/forbidden/file.txt"))
    runner.case("scope: self-expanding policy edit rejected", scope_case_rejected(mut_policy_expansion, "tests/architecture/allowlist.json"))
    runner.case("scope: committed trusted scope resists self-expansion", test_trusted_committed_scope)
    runner.case("isolation matrix: clean row accepted and unexpected suite rejected", test_isolation_matrix_fixture)

    print(f"\nArchitecture guard fixtures: {runner.passed} passed, {len(runner.failures)} failed")
    if runner.failures:
        for failure in runner.failures:
            print(f"  - {failure}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
