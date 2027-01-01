#!/usr/bin/env python3
# Positive and negative fixture tests for the architecture and scope guards.
# Created by DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash).

from __future__ import annotations

import argparse
import itertools
import json
import os
import posixpath
import re
import shlex
import shutil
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
        "approved_compile_definitions": [],
        "approved_compile_features": [],
        "approved_compile_options": [],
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


def run_guard(
    root: Path,
    *,
    allowlist: Optional[Path] = None,
    compile_headers: bool = True,
    subcommand: str = "check",
    env: Optional[Dict[str, str]] = None,
) -> subprocess.CompletedProcess:
    allowlist_path = allowlist or (root / "allowlist.json")
    cmd = [
        PYTHON, str(GUARD), subcommand,
        "--root", str(root),
        "--allowlist", str(allowlist_path),
        "--today", TODAY,
    ]
    if not compile_headers and subcommand in ("check", "headers"):
        cmd.append("--no-compile")
    return subprocess.run(cmd, capture_output=True, text=True, env=env)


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
                assert "Traceback (most recent call last)" not in output, f"guard crashed with traceback:\n{output}"
                for line in output.splitlines():
                    if " | target=" in line:
                        fields = {}
                        for part in line.split(" | "):
                            if "=" in part:
                                key, value = part.split("=", 1)
                                fields[key.strip()] = value.strip()
                        for field in ("target", "source", "destination"):
                            assert field in fields and fields[field], f"violation line lacks non-empty {field}: {line}"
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


def make_sqlite_link_mutation(item: str) -> CaseFn:
    def mutate(root: Path) -> None:
        cmake = root / "src/simulation/CMakeLists.txt"
        cmake.write_text(cmake.read_text() + f"target_link_libraries(chaos-simulation PRIVATE {item})\n")
    return mutate


def mut_sqlite_alias_chain(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(sqlite-package-alias ALIAS SQLite::SQLite3)\n"
        + "add_library(sqlite-package-alias-2 ALIAS sqlite-package-alias)\n"
        + "target_link_libraries(chaos-simulation PRIVATE sqlite-package-alias-2)\n"
    )


def mut_sqlite_imported_target(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-runtime UNKNOWN IMPORTED)\n"
        + "set_target_properties(storage-runtime PROPERTIES IMPORTED_LOCATION \"/usr/lib/x86_64-linux-gnu/libsqlite3.so.0\")\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-runtime)\n"
    )


def mut_sqlite_imported_target_alias(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-runtime UNKNOWN IMPORTED)\n"
        + "set_property(TARGET storage-runtime PROPERTY IMPORTED_LOCATION_RELEASE /usr/lib/x86_64-linux-gnu/libsqlite3.so.0.8.6)\n"
        + "add_library(storage-alias ALIAS storage-runtime)\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-alias)\n"
    )


def mut_sqlite_multi_target_set_property(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-target-a UNKNOWN IMPORTED)\n"
        + "add_library(storage-target-b UNKNOWN IMPORTED)\n"
        + "set_property(TARGET storage-target-a storage-target-b PROPERTY IMPORTED_LOCATION /usr/lib/x86_64-linux-gnu/libsqlite3.so.0)\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-target-b)\n"
    )


def mut_sqlite_imported_implib(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-runtime UNKNOWN IMPORTED)\n"
        + "set_target_properties(storage-runtime PROPERTIES IMPORTED_IMPLIB \"C:/sqlite/sqlite3.lib\")\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-runtime)\n"
    )


def mut_sqlite_imported_location_unresolved(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-runtime UNKNOWN IMPORTED)\n"
        + "set_target_properties(storage-runtime PROPERTIES IMPORTED_LOCATION \"${SQLITE_LIBRARY}\")\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-runtime)\n"
    )


def mut_sqlite_imported_interface_property(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-wrapper INTERFACE IMPORTED)\n"
        + "set_target_properties(storage-wrapper PROPERTIES INTERFACE_LINK_LIBRARIES sqlite3)\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-wrapper)\n"
    )


def mut_sqlite_imported_interface_target_link(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + "add_library(storage-wrapper INTERFACE IMPORTED)\n"
        + "target_link_libraries(storage-wrapper INTERFACE sqlite3)\n"
        + "target_link_libraries(chaos-simulation PRIVATE storage-wrapper)\n"
    )


def add_tools_module(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["tools"] = {
        "path": "src/tools",
        "production_targets": ["chaos-tools"],
        "test_targets": [],
        "source_paths": ["src/tools/**"],
        "pure": True,
        "planned": False,
        "public_header_roots": [],
        "value_header_roots": [],
        "internal_paths": ["src/tools/internal/**"],
    }
    data["approved_exports"]["chaos-tools"] = []
    save_allowlist(root, data)
    write(root / "src/tools/CMakeLists.txt", """add_library(sqlite3-runtime UNKNOWN IMPORTED)
add_library(storage-runtime UNKNOWN IMPORTED)
set_target_properties(storage-runtime PROPERTIES IMPORTED_LOCATION "/usr/lib/x86_64-linux-gnu/libsqlite3.so.0")
add_library(storage-implib UNKNOWN IMPORTED)
set_target_properties(storage-implib PROPERTIES IMPORTED_IMPLIB "C:/sqlite/sqlite3.lib")
add_library(storage-wrapper INTERFACE IMPORTED)
set_target_properties(storage-wrapper PROPERTIES INTERFACE_LINK_LIBRARIES sqlite3)
add_library(storage-alias ALIAS storage-runtime)
add_library(sqlite-package-alias ALIAS SQLite::SQLite3)
add_library(chaos-tools STATIC tools.cpp)
target_link_libraries(chaos-tools PRIVATE
    SQLite::SQLite3
    SQLite3::SQLite3
    sqlite3-runtime
    sqlite3_runtime
    storage-runtime
    storage-implib
    storage-wrapper
    storage-alias
    sqlite-package-alias
    sqlite3
    sqlite3.lib
    libsqlite3
    libsqlite3.lib
    libsqlite3.so.0
    libsqlite3.so.0.8.6
    libsqlite3.a
    libsqlite3.dylib
    libsqlite3.dll
    libsqlite3.dll.a
    -lsqlite3
    /usr/lib/x86_64-linux-gnu/libsqlite3.so.0)
""")
    write(root / "src/tools/tools.cpp", "int toolFixture() { return 0; }\n")
    main = root / "CMakeLists.txt"
    main.write_text(main.read_text().replace(
        "add_subdirectory(src/gui)",
        "add_subdirectory(src/tools)\nadd_subdirectory(src/gui)",
    ))


def mut_sqlite_transitive_static_closure(root: Path) -> None:
    add_tools_module(root)
    data = load_allowlist(root)
    data["allowed_edges"].append({"from": "gui", "to": "tools"})
    save_allowlist(root, data)
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        "target_link_libraries(chaos PRIVATE chaos-interaction chaos-tools)",
    ))


def mut_sqlite_test_target_link(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["test_targets"].append("chaos-test")
    save_allowlist(root, data)
    write(root / "src/gui/test.cpp", "int main() { return 0; }\n")
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + """add_executable(chaos-test test.cpp)
target_link_libraries(chaos-test PRIVATE sqlite3)
""")


def require_parameter_io_suite(root: Path) -> None:
    data = load_allowlist(root)
    data["required_test_suites"].append("chaos-simulation-parameter-definitions-io")
    save_allowlist(root, data)


def mut_parameter_io_suite_registered(root: Path) -> None:
    require_parameter_io_suite(root)
    tests = root / "tests/CMakeLists.txt"
    tests.write_text(tests.read_text() + "add_test(NAME chaos-simulation-parameter-definitions-io COMMAND true)\n")


def mut_parameter_io_suite_renamed(root: Path) -> None:
    require_parameter_io_suite(root)
    tests = root / "tests/CMakeLists.txt"
    tests.write_text(tests.read_text() + "add_test(NAME chaos-simulation-parameter-definitions-io-old COMMAND true)\n")


def mut_parameter_io_suite_removed(root: Path) -> None:
    require_parameter_io_suite(root)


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


def mut_reverse_model_include(root: Path) -> None:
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
    write(root / "src/source-interaction/model.cpp", """#include "../simulation/include/chaos/simulation/geometry.h"
int model() { return 0; }
""")
    write(root / "src/source-interaction/CMakeLists.txt", """add_library(chaos-source-interaction STATIC model.cpp)
""")
    main = root / "CMakeLists.txt"
    main.write_text(main.read_text().replace(
        "add_subdirectory(src/gui)",
        "add_subdirectory(src/source-interaction)\nadd_subdirectory(src/gui)",
    ))


def mut_reverse_model_public_header_include(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["source-interaction"] = {
        "path": "src/source-interaction",
        "production_targets": ["chaos-source-interaction"],
        "test_targets": [],
        "source_paths": ["src/source-interaction/**"],
        "pure": True,
        "planned": False,
        "public_header_roots": ["src/source-interaction/include/**"],
        "value_header_roots": [],
        "internal_paths": ["src/source-interaction/internal/**"],
    }
    data["approved_exports"]["chaos-source-interaction"] = ["src/source-interaction/include"]
    save_allowlist(root, data)
    write(root / "src/source-interaction/include/chaos/source_interaction/boundary.h", """#pragma once
#include "../../../../simulation/include/chaos/simulation/geometry.h"
namespace chaos::source_interaction {
}
""")
    write(root / "src/source-interaction/internal/boundary.cpp", """#include "chaos/source_interaction/boundary.h"
""")
    write(root / "src/source-interaction/CMakeLists.txt", """add_library(chaos-source-interaction STATIC internal/boundary.cpp)
target_include_directories(chaos-source-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src/source-interaction/include")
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


def make_split_value_base(root: Path) -> None:
    data = load_allowlist(root)
    simulation = data["modules"]["simulation"]
    simulation["public_header_roots"] = ["src/simulation/include/**"]
    simulation["value_header_roots"] = ["src/simulation/values/include/**"]
    simulation["internal_paths"] = ["src/simulation/internal/**"]
    data["approved_exports"]["chaos-simulation"] = [
        "src/simulation/include",
        "src/simulation/values/include",
    ]
    data["approved_exports"]["chaos-interaction"] = [
        "src/interaction/include",
        "src/simulation/values/include",
    ]
    save_allowlist(root, data)
    write(root / "src/simulation/CMakeLists.txt", """add_library(chaos-simulation STATIC geometry.cpp)
target_include_directories(chaos-simulation PUBLIC
    "${PROJECT_SOURCE_DIR}/src/simulation/include"
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
""")
    write(root / "src/simulation/geometry.cpp", '#include "chaos/simulation/geometry.h"\n')
    write(root / "src/simulation/include/chaos/simulation/geometry.h", """#pragma once
#include "chaos/simulation/values/frame.h"
namespace chaos::simulation {
struct Geometry { Frame frame = 0; };
}
""")
    old_value = root / "src/simulation/include/chaos/simulation/values/frame.h"
    old_value.unlink(missing_ok=True)
    write(root / "src/simulation/values/include/chaos/simulation/values/frame.h", """#pragma once
#include <cstdint>
namespace chaos::simulation {
using Frame = std::int64_t;
}
""")
    write(root / "src/interaction/CMakeLists.txt", """add_library(chaos-interaction STATIC session.cpp)
target_include_directories(chaos-interaction PUBLIC
    "${PROJECT_SOURCE_DIR}/src/interaction/include"
    "${PROJECT_SOURCE_DIR}/src/simulation/values/include")
target_link_libraries(chaos-interaction PRIVATE chaos-simulation)
""")


def mut_split_operation_header_leak(root: Path) -> None:
    make_split_value_base(root)
    frame = root / "src/simulation/values/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "#include <cstdint>",
        '#include <cstdint>\n#include "chaos/simulation/geometry.h"',
    ))


def mut_split_operation_declaration_leak(root: Path) -> None:
    make_split_value_base(root)
    frame = root / "src/simulation/values/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "using Frame = std::int64_t;",
        "using Frame = std::int64_t;\ninline int classify(Frame frame) { return static_cast<int>(frame); }",
    ))


def mut_split_private_internal_leak(root: Path) -> None:
    make_split_value_base(root)
    frame = root / "src/simulation/values/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "#include <cstdint>",
        '#include <cstdint>\n#include "../../../../../internal/secret.h"',
    ))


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
    data["modules"]["gui"]["test_targets"].append("chaos-test")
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


def mut_unapproved_export_boundary(root: Path) -> None:
    source = root / "src/interaction/session.cpp"
    source.write_text(source.read_text() + '#include "../simulation/simulation.h"\n')


def mut_public_private_header_closure(root: Path) -> None:
    write(root / "src/simulation/private.h", """#pragma once
struct PrivateValue { int value = 0; };
""")
    frame = root / "src/simulation/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "#include <cstdint>",
        '#include <cstdint>\n#include "../../../../private.h"',
    ))


def mut_public_header_private_dep_leak(root: Path) -> None:
    cmake = root / "src/interaction/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        '\n    "${PROJECT_SOURCE_DIR}/src/simulation/include"',
        "",
    ))


def mut_public_closure_operation_header(root: Path) -> None:
    header = root / "src/interaction/include/chaos/interaction/session.h"
    header.write_text(header.read_text() + '\n#include "chaos/simulation/geometry.h"\n')


def mut_public_closure_provider_without_value_root(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["public_header_roots"] = ["src/gui/include/**"]
    data["approved_exports"]["chaos"] = ["src/gui/include"]
    save_allowlist(root, data)
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        "target_include_directories(chaos PUBLIC \"${PROJECT_SOURCE_DIR}/src/gui/include\")\n"
        "target_link_libraries(chaos PUBLIC chaos-interaction)",
    ))
    write(root / "src/gui/include/chaos/gui/view.h", """#pragma once
#include "chaos/interaction/session.h"
namespace chaos::gui {
inline chaos::interaction::FrameView defaultView() { return chaos::interaction::FrameView{}; }
}
""")


def mut_unresolved_link_generator(root: Path) -> None:
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        'target_link_libraries(chaos PRIVATE "$<$<CONFIG:Debug>:chaos-simulation>")',
    ))


def mut_bracket_comment_ignored(root: Path) -> None:
    cmake = root / "CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "#[[ add_library(chaos-ghost STATIC ghost.cpp) ]]\n")


def mut_raw_string_include_ignored(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + 'const char* raw = R"tag(\n#include "chaos/simulation/values/frame.h"\n)tag";\n')


def mut_qt_lowercase_include(root: Path) -> None:
    source = root / "src/simulation/geometry.cpp"
    source.write_text(source.read_text() + "#include <qstring.h>\n")


def mut_unresolved_hh_include(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + '#include "missing/module.hh"\n')


def mut_system_angle_include_ignored(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "#include <sys/types.h>\n")


def mut_nested_namespace_declaration(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nnamespace chaos::simulation::detail { struct Hidden {}; }\n")


def mut_enum_underlying_forward(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nenum class Geometry : int;\n")


def mut_plain_enum_forward(root: Path) -> None:
    write(root / "src/simulation/simulation.h", """#pragma once
namespace chaos::simulation {
enum Mode { A };
}
""")
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nenum Mode;\n")


def mut_trailing_return_leak(root: Path) -> None:
    frame = root / "src/simulation/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text().replace(
        "using Frame = std::int64_t;",
        "using Frame = std::int64_t;\nauto classify(Frame frame) -> int;",
    ))


def mut_wildcard_exception(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "wildcard-match",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "*"},
    }]
    save_allowlist(root, data)


def mut_test_exception_without_operation(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "overbroad-test-access",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link"},
    }]
    save_allowlist(root, data)


def mut_test_exception_operation_only(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "operation-only-test-access",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)


def mut_test_exception_on_production_consumer(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "test-only-on-production",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "target": "chaos",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)


def mut_test_exception_non_test_source(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "non-test-source-test-access",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "source": "src/gui/main.cpp",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)


def mut_test_exception_undeclared_target(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "undeclared-target-test-access",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "target": "ghost-test",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)


def mut_test_exception_traversal_source(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "traversal-source-test-access",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "source": "tests/../src/gui/main.cpp",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)


def mut_shared_source_test_exception_rejected(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["test_source_paths"] = ["src/gui/test-source.cpp"]
    data["modules"]["gui"]["test_targets"].append("gui-test")
    data["exceptions"] = [{
        "id": "shared-source-test-exception",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-include",
        "match": {
            "rule": "forbidden-direct-include",
            "source": "src/gui/test-source.cpp",
            "destination": "src/simulation/include/chaos/simulation/values/frame.h",
        },
    }]
    save_allowlist(root, data)
    write(root / "src/gui/test-source.cpp", """#include "chaos/simulation/values/frame.h"
int sharedSourceValue() { return 0; }
""")
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "add_executable(chaos main.cpp)",
        "add_executable(chaos main.cpp test-source.cpp)\nadd_executable(gui-test test-source.cpp)",
    ))


def mut_untargeted_test_source_exception(root: Path) -> None:
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "untargeted-test-source",
        "kind": "test-only-exception",
        "owner": "Interaction test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-include",
        "match": {
            "rule": "forbidden-direct-include",
            "source": "tests/interaction/untargeted-test.cpp",
            "destination": "src/simulation/include/chaos/simulation/values/frame.h",
        },
    }]
    save_allowlist(root, data)
    write(root / "tests/interaction/untargeted-test.cpp", """#include "chaos/simulation/values/frame.h"
int untargetedTestSource() { return 0; }
""")


def mut_production_exception_on_test_consumer(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["test_targets"].append("chaos-test")
    data["exceptions"] = [{
        "id": "production-on-test",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "target": "chaos-test",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)
    write(root / "src/gui/test.cpp", "int main() { return 0; }\n")
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + """add_executable(chaos-test test.cpp)
target_link_libraries(chaos-test PRIVATE chaos-simulation)
""")


def mut_used_test_exception(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["test_targets"].append("chaos-test")
    data["exceptions"] = [{
        "id": "named-test-consumer",
        "kind": "test-only-exception",
        "owner": "GUI test owner",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {
            "rule": "forbidden-direct-link",
            "target": "chaos-test",
            "destination": "chaos-simulation",
        },
    }]
    save_allowlist(root, data)
    write(root / "src/gui/test.cpp", "int main() { return 0; }\n")
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + """add_executable(chaos-test test.cpp)
target_link_libraries(chaos-test PRIVATE chaos-simulation)
""")


def mut_missing_schema(root: Path) -> None:
    data = load_allowlist(root)
    data.pop("schema", None)
    save_allowlist(root, data)


def mut_malformed_allowlist(root: Path) -> None:
    write(root / "allowlist.json", "{not json\n")


def mut_missing_declared_target(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["simulation"]["production_targets"].append("chaos-ghost")
    save_allowlist(root, data)


def mut_missing_required_key(root: Path) -> None:
    data = load_allowlist(root)
    data.pop("approved_exports", None)
    save_allowlist(root, data)


def mut_missing_module_value_root_decl(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["simulation"].pop("value_header_roots", None)
    save_allowlist(root, data)


def mut_modules_wrong_type(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"] = []
    save_allowlist(root, data)


def mut_overlapping_source_paths(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["source_paths"].append("src/simulation/**")
    save_allowlist(root, data)


def mut_unresolved_variable_link(root: Path) -> None:
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        "target_link_libraries(chaos PRIVATE chaos-interaction ${FORBIDDEN_LIB})",
    ))


def mut_generator_source(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        "add_library(chaos-simulation STATIC geometry.cpp)",
        "add_library(chaos-simulation STATIC geometry.cpp $<TARGET_OBJECTS:ghost>)",
    ))


def mut_generator_include(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text().replace(
        '"${PROJECT_SOURCE_DIR}/src/simulation/include")',
        '"${PROJECT_SOURCE_DIR}/src/simulation/include" "$<IF:$<CONFIG:Debug>,${PROJECT_SOURCE_DIR}/src,${PROJECT_SOURCE_DIR}/src>")',
    ))


def mut_generator_compile_option(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + 'target_compile_options(chaos-simulation PUBLIC "$<$<CONFIG:Debug>:-Wall>")\n')


def mut_foreach_implicit_items(root: Path) -> None:
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + """foreach(dep chaos-simulation)
    target_link_libraries(chaos PRIVATE ${dep})
endforeach()
""")


def mut_foreach_range(root: Path) -> None:
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + """foreach(index RANGE 1 1)
    target_link_libraries(chaos PRIVATE chaos-simulation)
endforeach()
""")


def mut_alias_and_imported_targets(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "add_library(sim-alias ALIAS chaos-simulation)\nadd_library(ExternalLib STATIC IMPORTED)\n")


def mut_alias_link(root: Path) -> None:
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "add_library(sim-alias ALIAS chaos-simulation)\n")
    gui = root / "src/gui/CMakeLists.txt"
    gui.write_text(gui.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        "target_link_libraries(chaos PRIVATE chaos-interaction sim-alias)",
    ))


def mut_legacy_add_test(root: Path) -> None:
    write(root / "tests/CMakeLists.txt", "add_test(chaos-simulation true)\n")


def mut_unknown_exception_kind(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    data["exceptions"] = [{
        "id": "unknown-kind-exception",
        "kind": "bogus-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }]
    save_allowlist(root, data)


def mut_duplicate_exception_id(root: Path) -> None:
    mut_forbidden_link(root)
    data = load_allowlist(root)
    first = {
        "id": "duplicate-id",
        "kind": "temporary-production-exception",
        "owner": "GUI",
        "approved_by": "integration owner",
        "expires_on": "2027-01-01",
        "removal_trigger": "G3",
        "rule": "forbidden-direct-link",
        "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
    }
    second = dict(first, match={"rule": "forbidden-direct-link", "target": "crux", "destination": "missing"})
    data["exceptions"] = [first, second]
    save_allowlist(root, data)


def mut_production_links_test_target(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["interaction"]["test_targets"].append("interaction-test")
    save_allowlist(root, data)
    write(root / "tests/interaction/test.cpp", "int main() { return 0; }\n")
    cmake = root / "src/interaction/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "add_executable(interaction-test ../../tests/interaction/test.cpp)\n")
    gui = root / "src/gui/CMakeLists.txt"
    gui.write_text(gui.read_text().replace(
        "target_link_libraries(chaos PRIVATE chaos-interaction)",
        "target_link_libraries(chaos PRIVATE chaos-interaction interaction-test)",
    ))


def mut_test_target_foreign_source(root: Path) -> None:
    data = load_allowlist(root)
    data["modules"]["gui"]["test_targets"].append("gui-test")
    save_allowlist(root, data)
    cmake = root / "src/gui/CMakeLists.txt"
    cmake.write_text(cmake.read_text() + "add_executable(gui-test ../interaction/session.cpp)\n")


def mut_public_edge_private_link(root: Path) -> None:
    data = load_allowlist(root)
    data["allowed_edges"][0]["visibility"] = "public"
    save_allowlist(root, data)


def mut_approved_private_and_compile(root: Path) -> None:
    data = load_allowlist(root)
    data["approved_private_include_roots"] = {"chaos-simulation": ["src/simulation/internal"]}
    data["approved_compile_features"] = ["cxx_std_17"]
    data["approved_compile_options"] = ["-Wall"]
    save_allowlist(root, data)
    cmake = root / "src/simulation/CMakeLists.txt"
    cmake.write_text(
        cmake.read_text()
        + 'target_include_directories(chaos-simulation PRIVATE "${PROJECT_SOURCE_DIR}/src/simulation/internal")\n'
        + "target_compile_features(chaos-simulation PUBLIC cxx_std_17)\n"
        + "target_compile_options(chaos-simulation PUBLIC -Wall)\n"
    )


def mut_unapproved_resolved_include(root: Path) -> None:
    write(root / "outside.h", "#pragma once\nstruct Outside { int value = 0; };\n")
    source = root / "src/simulation/geometry.cpp"
    source.write_text(source.read_text() + '#include "../../outside.h"\n')


def mut_spaced_qualified_refs(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + """
void spacedReferences() { chaos :: simulation :: Geometry geometry; (void)geometry; }
namespace sim2 = ::chaos::simulation;
""")


def mut_values_namespace_reference(root: Path) -> None:
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + """
namespace vals = chaos::simulation::values;
void useValues() { chaos::simulation::values::Snapshot snapshot; (void)snapshot; }
""")


def mut_same_line_callable(root: Path) -> None:
    frame = root / "src/simulation/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text() + "struct InlineOps { int v = 0; int classify() { return v; } };\n")


def mut_defaulted_destructor(root: Path) -> None:
    frame = root / "src/simulation/include/chaos/simulation/values/frame.h"
    frame.write_text(frame.read_text() + "struct DefaultedOps { ~DefaultedOps() = default; };\n")


def mut_aligned_forward_declaration(root: Path) -> None:
    write(root / "src/simulation/aligned.h", """#pragma once
namespace chaos::simulation {
struct alignas(16) Aligned { int value = 0; };
}
""")
    main = root / "src/gui/main.cpp"
    main.write_text(main.read_text() + "\nstruct Aligned;\n")


def mut_local_queue_header(root: Path) -> None:
    write(root / "src/simulation/queue.h", "#pragma once\nstruct QueueItem { int value = 0; };\n")
    source = root / "src/simulation/geometry.cpp"
    source.write_text(source.read_text() + '#include "queue.h"\n')


def test_missing_cxx_compiler() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-arch-fixture-") as tmp:
        root = Path(tmp)
        make_base(root)
        env = os.environ.copy()
        env["CXX"] = "definitely-not-a-real-compiler-binary"
        proc = run_guard(root, env=env)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, output
        assert "Traceback (most recent call last)" not in output, output
        assert "public-header-compile-failure" in output and "could not start compiler" in output, output


def test_subcommand_domain_exceptions() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-arch-fixture-") as tmp:
        root = Path(tmp)
        make_base(root)
        mut_forbidden_link(root)
        main = root / "src/gui/main.cpp"
        main.write_text(main.read_text() + "\nvoid forbidden() { chaos::simulation::Geometry geometry; (void)geometry; }\n")
        data = load_allowlist(root)
        data["exceptions"] = [
            {
                "id": "graph-domain",
                "kind": "temporary-production-exception",
                "owner": "GUI",
                "approved_by": "integration owner",
                "expires_on": "2027-01-01",
                "removal_trigger": "G3",
                "rule": "forbidden-direct-link",
                "match": {"rule": "forbidden-direct-link", "target": "chaos", "destination": "chaos-simulation"},
            },
            {
                "id": "header-domain",
                "kind": "temporary-production-exception",
                "owner": "GUI",
                "approved_by": "integration owner",
                "expires_on": "2027-01-01",
                "removal_trigger": "G3",
                "rule": "forbidden-qualified-reference",
                "match": {"rule": "forbidden-qualified-reference", "source": "src/gui/main.cpp", "symbol": "chaos::simulation::Geometry"},
            },
        ]
        save_allowlist(root, data)
        for subcommand in ("graph", "headers"):
            proc = run_guard(root, subcommand=subcommand)
            output = proc.stdout + proc.stderr
            assert proc.returncode == 0, f"{subcommand} should accept its domain exception only:\n{output}"
        expired = dict(data["exceptions"][1])
        expired["id"] = "expired-header-domain"
        expired["expires_on"] = "2020-01-01"
        data["exceptions"].append(expired)
        save_allowlist(root, data)
        graph_proc = run_guard(root, subcommand="graph")
        graph_output = graph_proc.stdout + graph_proc.stderr
        assert graph_proc.returncode != 0, graph_output
        assert "expired-exception" in graph_output and "expired-header-domain" in graph_output, graph_output


def test_uncommitted_scope_record() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-scope-uncommitted-") as tmp:
        repo = Path(tmp) / "repo"
        repo.mkdir()
        write(repo / "src/allowed/file.txt", "base\n")
        git(repo, "init", "-q")
        git(repo, "config", "user.email", "fixture@example.test")
        git(repo, "config", "user.name", "Fixture")
        git(repo, "add", ".")
        git(repo, "commit", "-q", "-m", "base")
        base_sha = git(repo, "rev-parse", "HEAD").stdout.strip()
        scope_path = repo / "tests/architecture/scope.json"
        scope = {
            "ticket": "fixture",
            "base": base_sha,
            "approved_by": "integration owner",
            "owner": "fixture",
            "allowed_paths": ["src/allowed/**"],
        }
        write(scope_path, json.dumps(scope, indent=2) + "\n")
        proc = run_scope(repo, scope_path)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, output
        assert "invalid-scope" in output and "must be committed in HEAD" in output, output


def test_scope_base_tampering_rejected() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-scope-base-tamper-") as tmp:
        repo, scope_file, scope = make_scope_repo(Path(tmp))
        mut_committed_forbidden(repo)
        tampered = dict(scope)
        tampered["base"] = git(repo, "rev-parse", "HEAD").stdout.strip()
        write(scope_file, json.dumps(tampered, indent=2) + "\n")
        proc = run_scope(repo, scope_file)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, output
        assert "untrusted-scope-rewrite" in output, output
        assert "out-of-scope-path" in output and "src/forbidden/file.txt" in output, output


def test_scope_ticket_tampering_rejected() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-scope-ticket-tamper-") as tmp:
        repo, scope_file, scope = make_scope_repo(Path(tmp))
        mut_committed_forbidden(repo)
        tampered = dict(scope)
        tampered["ticket"] = "other-ticket"
        write(scope_file, json.dumps(tampered, indent=2) + "\n")
        proc = run_scope(repo, scope_file)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, output
        assert "untrusted-scope-rewrite" in output and "ticket" in output, output
        assert "out-of-scope-path" in output and "src/forbidden/file.txt" in output, output


def test_scope_narrowing_accepted_and_widening_rejected() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-scope-narrow-") as tmp:
        repo, scope_file, trusted = make_scope_repo(Path(tmp))
        narrowed = dict(trusted)
        narrowed["allowed_paths"] = [
            "src/allowed/file.txt",
            "tests/result/sub/**",
            "tests/architecture/scope.json",
        ]
        write(scope_file, json.dumps(narrowed, indent=2) + "\n")
        write(repo / "src/allowed/file.txt", "changed\n")
        write(repo / "tests/result/sub/new.md", "narrowed result\n")
        proc = run_scope(repo, scope_file)
        output = proc.stdout + proc.stderr
        assert proc.returncode == 0, f"narrowed scope unexpectedly failed:\n{output}"
        widened = dict(narrowed)
        widened["allowed_paths"] = list(narrowed["allowed_paths"]) + ["src/forbidden/**"]
        write(scope_file, json.dumps(widened, indent=2) + "\n")
        proc = run_scope(repo, scope_file)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, f"widened scope unexpectedly passed:\n{output}"
        assert "untrusted-scope-rewrite" in output, output


def test_invalid_today() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-arch-fixture-") as tmp:
        root = Path(tmp)
        make_base(root)
        proc = subprocess.run(
            [PYTHON, str(GUARD), "check", "--root", str(root), "--allowlist", str(root / "allowlist.json"), "--today", "not-a-date"],
            capture_output=True,
            text=True,
        )
        output = proc.stdout + proc.stderr
        assert proc.returncode == 2, output
        assert "invalid-argument" in output and "--today" in output, output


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
            "tests/architecture/scope.json",
        ],
    }
    scope_path = repo / "tests/architecture/scope.json"
    write(scope_path, json.dumps(scope, indent=2) + "\n")
    git(repo, "add", "tests/architecture/scope.json")
    git(repo, "commit", "-q", "-m", "trusted scope")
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
        repo, scope_file, trusted = make_scope_repo(Path(tmp))
        # A worker rewrites its own committed scope record and commits it with a forbidden edit.
        widened = dict(trusted)
        widened["allowed_paths"] = list(trusted["allowed_paths"]) + ["src/forbidden/**"]
        write(scope_file, json.dumps(widened, indent=2) + "\n")
        write(repo / "src/forbidden/file.txt", "worker edit\n")
        git(repo, "add", "tests/architecture/scope.json", "src/forbidden/file.txt")
        git(repo, "commit", "-q", "-m", "self-expanded scope and forbidden edit")
        proc = run_scope(repo, scope_file)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, f"trusted committed scope fixture unexpectedly passed:\n{output}"
        assert "untrusted-scope-rewrite" in output, output
        assert "out-of-scope-path" in output and "src/forbidden/file.txt" in output, output


def test_scope_outside_repository_rejected() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-scope-outside-") as tmp:
        root = Path(tmp)
        repo, scope_file, _ = make_scope_repo(root)
        outside = root / "outside-scope.json"
        write(outside, scope_file.read_text(encoding="utf-8"))
        proc = run_scope(repo, outside)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, output
        assert "invalid-scope" in output, output


def independent_is_test_source(source: str, allowlist: Dict) -> bool:
    """Spec oracle: normalized test path or a module test_source_paths glob."""
    normalized = posixpath.normpath(str(source).replace("\\", "/"))
    if normalized.startswith("tests/"):
        return True
    for mod in allowlist.get("modules", {}).values():
        if not isinstance(mod, dict):
            continue
        patterns = mod.get("test_source_paths", [])
        if not isinstance(patterns, list):
            continue
        for pattern in patterns:
            escaped = re.escape(str(pattern).replace("\\", "/"))
            spec = (
                escaped.replace(r"\*\*/", "(?:.*/)?")
                .replace(r"\*\*", ".*")
                .replace(r"\*", "[^/]*")
                .replace(r"\?", "[^/]")
            )
            if re.fullmatch(spec, normalized):
                return True
    return False


def match_values(match: Dict, key: str) -> List[str]:
    if key not in match:
        return []
    value = match[key]
    return [str(item) for item in value] if isinstance(value, list) else [str(value)]


def strip_cpp_code(text: str) -> str:
    """Blank comments and string/char literals while keeping digit separators."""
    out: List[str] = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        prev = text[i - 1] if i else ""
        if c == "/" and nxt == "/":
            end = text.find("\n", i)
            end = n if end == -1 else end
            out.append(" " * (end - i))
            i = end
            continue
        if c == "/" and nxt == "*":
            end = text.find("*/", i + 2)
            end = n if end == -1 else end + 2
            out.append("".join("\n" if ch == "\n" else " " for ch in text[i:end]))
            i = end
            continue
        if c == '"':
            out.append(" ")
            i += 1
            while i < n:
                if text[i] == "\\" and i + 1 < n:
                    out.append("  ")
                    i += 2
                    continue
                if text[i] == '"':
                    out.append(" ")
                    i += 1
                    break
                out.append("\n" if text[i] == "\n" else " ")
                i += 1
            continue
        if c == "'" and not (prev.isalnum() and nxt.isalnum()):
            out.append(" ")
            i += 1
            while i < n:
                if text[i] == "\\" and i + 1 < n:
                    out.append("  ")
                    i += 2
                    continue
                if text[i] == "'":
                    out.append(" ")
                    i += 1
                    break
                out.append("\n" if text[i] == "\n" else " ")
                i += 1
            continue
        out.append(c)
        i += 1
    return "".join(out)


def cpp_function_body(text: str, name: str) -> str:
    match = re.search(rf"\b(?:void|int)\s+{re.escape(name)}\s*\([^)]*\)\s*\{{", text)
    assert match, f"C++ function {name} is missing"
    depth = 1
    index = match.end()
    start = index
    while index < len(text) and depth:
        char = text[index]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
        index += 1
    assert depth == 0, f"C++ function {name} has an unbalanced body"
    return text[start:index - 1]


def test_exception_matches_requires_allowlist() -> None:
    sys.path.insert(0, str(HERE))
    import guard

    ex = {
        "id": "two-arg-call",
        "kind": "test-only-exception",
        "match": {"rule": "forbidden-direct-link"},
    }
    v = {"rule": "forbidden-direct-link", "target": "space-view", "source": "src/gui/main.cpp"}
    try:
        guard.exception_matches(ex, v)
    except TypeError:
        return
    raise AssertionError("exception_matches must require the allowlist argument")


def test_undeclared_target_consumer_classification() -> None:
    sys.path.insert(0, str(HERE))
    import guard

    allowlist = json.loads((HERE / "allowlist.json").read_text(encoding="utf-8"))
    for target in ("undeclared-target", ""):
        assert not guard.is_test_consumer_violation(
            {"target": target, "source": "src/simulation/geometry.cpp"}, allowlist
        ), "production source with an undeclared target must classify as production"
        assert guard.is_test_consumer_violation(
            {"target": target, "source": "tests/simulation/state-test.cpp"}, allowlist
        ), "tests source with an undeclared target must classify as test"
        assert guard.is_test_consumer_violation(
            {"target": target, "source": "src/gui/gui-rendering-test.cpp"}, allowlist
        ), "module test_source_paths source with an undeclared target must classify as test"


def test_real_test_exceptions_are_specific() -> None:
    sys.path.insert(0, str(HERE))
    import guard

    allowlist = json.loads((HERE / "allowlist.json").read_text(encoding="utf-8"))
    exceptions = {ex["id"]: ex for ex in allowlist["exceptions"]}
    event = {
        "rule": "forbidden-qualified-reference",
        "source": "tests/interaction/input-test.cpp",
        "provider": "simulation",
        "destination": "chaos::simulation::UnrelatedType",
        "symbol": "chaos::simulation::UnrelatedType",
        "target": "input-test",
    }
    assert not guard.exception_matches(exceptions["test-input-simulation-access"], event, allowlist), (
        "test-only exception still matches an unlisted operation in the same source"
    )
    known = dict(event, destination="chaos::simulation::Simulation", symbol="chaos::simulation::Simulation")
    assert guard.exception_matches(exceptions["test-input-simulation-access"], known, allowlist)
    production_event = dict(known, target="space-view")
    assert not guard.is_test_consumer_violation(production_event, allowlist), (
        "production target event was not classified as a production consumer"
    )
    assert not guard.exception_matches(exceptions["test-input-simulation-access"], production_event, allowlist), (
        "test-only exception matched a production consumer"
    )


def test_live_test_only_consumers_and_selectors_are_isolated() -> None:
    sys.path.insert(0, str(HERE))
    import guard

    allowlist = json.loads((HERE / "allowlist.json").read_text(encoding="utf-8"))
    production_targets = set()
    test_targets = set()
    for mod in allowlist["modules"].values():
        production_targets.update(mod.get("production_targets", []))
        test_targets.update(mod.get("test_targets", []))
    production_target = "space-view" if "space-view" in production_targets else sorted(production_targets)[0]
    test_exceptions = [ex for ex in allowlist["exceptions"] if ex.get("kind") == "test-only-exception"]
    assert test_exceptions, "live allowlist must retain named test-only exceptions"
    for ex in test_exceptions:
        match = ex["match"]
        assert "target" in match or "source" in match, (
            f"test-only exception {ex['id']} must name a target or source consumer"
        )
        for target in match_values(match, "target"):
            assert target in test_targets and target not in production_targets, (
                f"test-only exception {ex['id']} names non-test target {target}"
            )
        for source in match_values(match, "source"):
            assert independent_is_test_source(source, allowlist), (
                f"test-only exception {ex['id']} names non-test source {source}"
            )
        match_keys = list(match.keys())
        value_lists = [
            match[key] if isinstance(match[key], list) else [match[key]]
            for key in match_keys
        ]
        for combination in itertools.product(*value_lists):
            event = dict(zip(match_keys, combination))
            assert guard.exception_matches(ex, event, allowlist), (
                f"test-only exception {ex['id']} does not match its declared test consumer {event}"
            )
            if "target" not in match:
                production_event = dict(event, target=production_target)
                production_allowlist = allowlist
            else:
                production_event = dict(event)
                production_allowlist = json.loads(json.dumps(allowlist))
                matched_targets = set(match_values(event, "target"))
                for mod in production_allowlist["modules"].values():
                    if not isinstance(mod, dict):
                        continue
                    moved = [t for t in mod.get("test_targets", []) if t in matched_targets]
                    if moved:
                        mod["test_targets"] = [t for t in mod["test_targets"] if t not in matched_targets]
                        mod.setdefault("production_targets", []).extend(
                            t for t in moved if t not in mod.get("production_targets", [])
                        )
            assert not guard.exception_matches(ex, production_event, production_allowlist), (
                f"test-only exception {ex['id']} matched production event {production_event}"
            )

    strip = strip_cpp_code
    selector_sources = {
        "geometryDesktopHelperForwardsCore": "src/gui/gui-rendering-test.cpp",
        "roleAdapterColorMapping": "src/gui/gui-rendering-test.cpp",
        "startupDecoderLegacyParity": "src/gui/gui-run-lifecycle-test.cpp",
        "cameraEngineParity": "src/gui/gui-input-test.cpp",
    }
    for selector, rel_path in selector_sources.items():
        topic_source = strip((HERE.parents[1] / rel_path).read_text(encoding="utf-8"))
        body = cpp_function_body(topic_source, selector)
        assert re.search(r"\bQ(?:VERIFY|COMPARE)", body), (
            f"named desktop test selector {selector} lacks assertion macros"
        )
    input_test = strip((HERE.parent / "interaction/input-test.cpp").read_text(encoding="utf-8"))
    input_body = cpp_function_body(input_test, "checkPhaseIsolationWithS4Fixtures")
    assert re.search(r"\bEXPECT\s*\(", input_body), (
        "named input test check lacks assertions"
    )
    input_main = cpp_function_body(input_test, "main")
    assert re.search(r"\bcheckPhaseIsolationWithS4Fixtures\s*\(\s*\)", input_main), (
        "input-test main does not invoke checkPhaseIsolationWithS4Fixtures"
    )
    session_test = strip((HERE.parent / "interaction/session-test.cpp").read_text(encoding="utf-8"))
    for selector in ("runReferenceTrace", "checkRetainedViewCopyIndependence"):
        body = cpp_function_body(session_test, selector)
        assert re.search(r"\bEXPECT\s*\(", body), (
            f"named interaction test selector {selector} lacks assertions"
        )
    session_main = cpp_function_body(session_test, "main")
    assert re.search(r"\brunReferenceTrace\s*\(\s*false\s*\)", session_main)
    assert re.search(r"\brunReferenceTrace\s*\(\s*true\s*\)", session_main)
    assert re.search(r"\bcheckRetainedViewCopyIndependence\s*\(\s*\)", session_main), (
        "session-test main does not invoke the named session checks"
    )
    fixtures = strip((HERE.parent / "simulation/fixtures.h").read_text(encoding="utf-8"))
    assert "namespace chaos::simulation::fixtures" in fixtures
    marker_consumers = {
        "referenceInitial": [
            "tests/simulation/state-test.cpp",
            "tests/interaction/input-test.cpp",
            "tests/interaction/session-test.cpp",
            "tests/tools/cli-test.cpp",
        ],
        "referenceTrace": [
            "tests/simulation/state-test.cpp",
            "tests/simulation/schedule-test.cpp",
            "tests/interaction/input-test.cpp",
            "tests/interaction/session-test.cpp",
            "tests/tools/cli-test.cpp",
        ],
        "referenceShellSamples": [
            "tests/simulation/snapshot-test.cpp",
            "tests/tools/cli-test.cpp",
        ],
        "endpointCounts": [
            "tests/simulation/snapshot-test.cpp",
            "tests/interaction/session-test.cpp",
            "tests/tools/cli-test.cpp",
        ],
    }
    for marker, consumers in marker_consumers.items():
        assert marker in fixtures, f"shared test fixture marker {marker} is missing"
        for rel_path in consumers:
            source = strip((HERE.parents[1] / rel_path).read_text(encoding="utf-8"))
            assert f"fixtures::{marker}" in source, (
                f"shared fixture marker {marker} is not consumed by {rel_path}"
            )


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


def test_isolation_matrix_junit_outcome_fixture() -> None:
    import isolation_matrix

    with tempfile.TemporaryDirectory(prefix="chaos-matrix-outcomes-") as tmp:
        root = Path(tmp)

        def expect_reject(name: str, content: str, expected: List[str], suites: List[str] | None = None) -> None:
            path = root / name
            write(path, content)
            try:
                isolation_matrix.validate_junit_outcomes(path, "fixture-row", suites or ["fixture-suite"])
            except AssertionError as exc:
                message = str(exc)
                for text in expected:
                    assert text in message, f"expected {text!r} in {message!r}"
            else:
                raise AssertionError(f"isolation matrix accepted invalid JUnit result {name}")

        positive = root / "positive.xml"
        write(positive, """<?xml version="1.0" encoding="UTF-8"?>
<testsuite name="Linux-c++" tests="2">
  <testcase name="fixture-one" classname="fixture-one" time="0" status="run"/>
  <testcase name="fixture-two" classname="fixture-two" time="0" status="run"/>
</testsuite>
""")
        verified = isolation_matrix.validate_junit_outcomes(
            positive, "fixture-row", ["fixture-one", "fixture-two"]
        )
        assert verified == 2, verified
        multi = root / "multi.xml"
        write(multi, """<testsuites>
  <testsuite name="one"><testcase name="fixture-one" status="run"/></testsuite>
  <testsuite name="two"><testcase name="fixture-two" status="run"/></testsuite>
</testsuites>
""")
        assert isolation_matrix.validate_junit_outcomes(
            multi, "fixture-row", ["fixture-two", "fixture-one"]
        ) == 2
        try:
            isolation_matrix.validate_junit_outcomes(
                positive, "fixture-row", ["fixture-one", "fixture-one"]
            )
        except AssertionError as exc:
            message = str(exc)
            assert "fixture-row: fixture-one: duplicate expected suite" in message, message
        else:
            raise AssertionError("isolation matrix accepted duplicate expected suite names")

        expect_reject(
            "missing.xml",
            '<testsuite><testcase name="other" status="run"/></testsuite>',
            ["fixture-row: fixture-suite: missing outcome"],
        )
        expect_reject(
            "skipped.xml",
            '<testsuite><testcase name="fixture-suite" status="notrun">'
            '<skipped message="SKIP_RETURN_CODE=0"/></testcase></testsuite>',
            ["fixture-row: fixture-suite: skipped outcome"],
        )
        expect_reject(
            "skipped-only.xml",
            '<testsuite><testcase name="fixture-suite" status="run">'
            '<skipped message="skip"/></testcase></testsuite>',
            ["fixture-row: fixture-suite: skipped outcome"],
        )
        expect_reject(
            "disabled.xml",
            '<testsuite><testcase name="fixture-suite" status="disabled"/></testsuite>',
            ["fixture-row: fixture-suite: disabled outcome"],
        )
        expect_reject(
            "failed.xml",
            '<testsuite><testcase name="fixture-suite" status="fail">'
            '<failure message="Failed"/></testcase></testsuite>',
            ["fixture-row: fixture-suite: failed outcome"],
        )
        expect_reject(
            "error.xml",
            '<testsuite><testcase name="fixture-suite" status="run">'
            '<error message="boom"/></testcase></testsuite>',
            ["fixture-row: fixture-suite: failed outcome"],
        )
        expect_reject(
            "duplicate.xml",
            """<testsuites>
  <testsuite><testcase name="fixture-suite" status="run"/></testsuite>
  <testsuite><testcase name="fixture-suite" status="notrun"><skipped/></testcase></testsuite>
</testsuites>""",
            ["fixture-row: fixture-suite: duplicate outcome"],
        )
        expect_reject(
            "unexpected.xml",
            '<testsuite><testcase name="fixture-suite" status="run"/>'
            '<testcase name="extra-suite" status="run"/></testsuite>',
            ["fixture-row: extra-suite: unexpected outcome"],
        )
        expect_reject(
            "unknown-status.xml",
            '<testsuite><testcase name="fixture-suite" status="mystery"/></testsuite>',
            ["fixture-row: fixture-suite: malformed outcome"],
        )
        expect_reject(
            "invalid.xml",
            "<testsuite><testcase",
            ["fixture-row: malformed JUnit result"],
        )
        expect_reject(
            "root.xml",
            "<not-junit/>",
            ["fixture-row: malformed JUnit result"],
        )
        expect_reject(
            "nameless.xml",
            '<testsuite><testcase status="run"/></testsuite>',
            ["fixture-row: malformed JUnit result"],
        )
        try:
            isolation_matrix.validate_junit_outcomes(root / "absent.xml", "fixture-row", ["fixture-suite"])
        except AssertionError as exc:
            message = str(exc)
            assert "fixture-row: unreadable JUnit result" in message, message
        else:
            raise AssertionError("isolation matrix accepted a missing JUnit file")


def test_isolation_matrix_incomplete_outcome_fixture() -> None:
    import contextlib
    import io
    sys.path.insert(0, str(HERE))
    import isolation_matrix

    with tempfile.TemporaryDirectory(prefix="chaos-matrix-incomplete-") as tmp:
        root = Path(tmp) / "skip"
        write(root / "src/simulation/CMakeLists.txt", "add_library(chaos-simulation STATIC source.cpp)\n")
        write(root / "src/simulation/source.cpp", "int fixtureValue() { return 0; }\n")
        write(root / "tests/simulation/CMakeLists.txt", """add_executable(fixture-test test.cpp)
add_test(NAME fixture-suite COMMAND fixture-test)
set_tests_properties(fixture-suite PROPERTIES SKIP_RETURN_CODE 0)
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
        output = io.StringIO()
        try:
            with contextlib.redirect_stdout(output):
                isolation_matrix.run_row(root, allowlist, row, "fixture-revision")
        except AssertionError as exc:
            message = str(exc)
            assert "fixture-row: fixture-suite: skipped outcome" in message, message
            assert "ctest failed" not in message, message
        else:
            raise AssertionError("isolation matrix accepted the audited SKIP_RETURN_CODE 0 false pass")
        assert "PASS fixture-row" not in output.getvalue(), output.getvalue()

        failed_root = Path(tmp) / "failed"
        write(failed_root / "src/simulation/CMakeLists.txt", "add_library(chaos-simulation STATIC source.cpp)\n")
        write(failed_root / "src/simulation/source.cpp", "int fixtureValue() { return 0; }\n")
        write(failed_root / "tests/simulation/CMakeLists.txt", """add_executable(pass-test pass.cpp)
add_test(NAME fixture-pass COMMAND pass-test)
add_executable(disabled-test pass.cpp)
add_test(NAME fixture-disabled COMMAND disabled-test)
set_tests_properties(fixture-disabled PROPERTIES DISABLED TRUE)
add_executable(fail-test fail.cpp)
add_test(NAME fixture-failed COMMAND fail-test)
""")
        write(failed_root / "tests/simulation/pass.cpp", "int main() { return 0; }\n")
        write(failed_root / "tests/simulation/fail.cpp", "int main() { return 3; }\n")
        failed_allowlist = {
            "modules": {
                "simulation": {
                    "path": "src/simulation",
                    "production_targets": ["chaos-simulation"],
                    "test_targets": ["pass-test", "disabled-test", "fail-test"],
                    "source_paths": ["src/simulation/**"],
                    "pure": True,
                    "planned": False,
                    "public_header_roots": [],
                    "value_header_roots": [],
                    "internal_paths": [],
                }
            }
        }
        failed_row = {
            "id": "failed-row",
            "planned": False,
            "modules": ["simulation"],
            "test_modules": ["simulation"],
            "product_targets": ["chaos-simulation"],
            "test_targets": ["pass-test", "disabled-test", "fail-test"],
            "suites": ["fixture-pass", "fixture-disabled", "fixture-failed"],
            "gui": False,
            "qt": False,
        }
        try:
            with contextlib.redirect_stdout(io.StringIO()):
                isolation_matrix.run_row(failed_root, failed_allowlist, failed_row, "fixture-revision")
        except AssertionError as exc:
            message = str(exc)
            assert "failed-row: fixture-disabled: disabled outcome" in message, message
            assert "failed-row: fixture-failed: failed outcome" in message, message
        else:
            raise AssertionError("isolation matrix accepted disabled and failed outcomes")


def test_isolation_matrix_gui_staging_fixture() -> None:
    import isolation_matrix

    with tempfile.TemporaryDirectory(prefix="chaos-matrix-gui-stage-") as tmp:
        root = Path(tmp)
        write(root / "src/gui/CMakeLists.txt", "add_library(space-view STATIC space-view.cpp)\n")
        write(root / "src/gui/space-view.cpp", "int fixtureView() { return 0; }\n")
        write(root / "src/config.toml", "resolution = 2\n")
        write(root / "src/space-view.cpp", "int legacyRootCpp() { return 0; }\n")
        write(root / "src/space-view.h", "int legacyRootHeader();\n")
        allowlist = {
            "modules": {
                "gui": {
                    "path": "src/gui",
                    "production_targets": ["space-view"],
                    "test_targets": [],
                    "source_paths": ["src/gui/**"],
                    "pure": False,
                    "planned": False,
                    "public_header_roots": [],
                    "value_header_roots": [],
                    "internal_paths": [],
                }
            }
        }
        row = {
            "id": "gui-fixture-row",
            "planned": False,
            "modules": ["gui"],
            "test_modules": [],
            "product_targets": ["space-view"],
            "test_targets": [],
            "suites": [],
            "gui": True,
            "qt": False,
        }
        stage = root / "stage"
        stage.mkdir()
        isolation_matrix.stage_project(root, row, allowlist, stage)
        assert (stage / "src/gui/CMakeLists.txt").exists(), "relocated GUI CMakeLists.txt was not staged"
        assert (stage / "src/gui/space-view.cpp").exists(), "relocated GUI source was not staged"
        assert (stage / "src/config.toml").exists(), "src/config.toml was not staged for the GUI row"
        staged_root_files = sorted(path.name for path in (stage / "src").iterdir() if path.is_file())
        assert staged_root_files == ["config.toml"], (
            f"GUI staging must copy only src/config.toml from root src/, got {staged_root_files}"
        )
        assert not (stage / "src/space-view.cpp").exists(), "legacy root src/*.cpp must not be staged for GUI rows"
        assert not (stage / "src/space-view.h").exists(), "legacy root src/*.h must not be staged for GUI rows"


def test_isolation_matrix_dependency_closure_fixture() -> None:
    import isolation_matrix

    with tempfile.TemporaryDirectory(prefix="chaos-matrix-closure-") as tmp:
        root = Path(tmp)
        write(
            root / "CMakeLists.txt",
            "add_subdirectory(src/source-interaction)\nadd_subdirectory(src/simulation)\n",
        )
        write(
            root / "src/source-interaction/CMakeLists.txt",
            "add_library(chaos-source-interaction STATIC source.cpp)\n",
        )
        write(root / "src/source-interaction/source.cpp", "int sourceValue() { return 0; }\n")
        write(
            root / "src/simulation/CMakeLists.txt",
            "add_library(chaos-simulation STATIC source.cpp)\n"
            "target_link_libraries(chaos-simulation PRIVATE chaos-source-interaction)\n",
        )
        write(root / "src/simulation/source.cpp", "int simulationValue() { return 0; }\n")
        allowlist = {
            "modules": {
                "source-interaction": {
                    "path": "src/source-interaction",
                    "production_targets": ["chaos-source-interaction"],
                    "test_targets": [],
                    "planned": False,
                },
                "simulation": {
                    "path": "src/simulation",
                    "production_targets": ["chaos-simulation"],
                    "test_targets": [],
                    "planned": False,
                },
            }
        }
        config = {
            "schema": 1,
            "owner": "integration",
            "rows": [
                {
                    "id": "simulation-row",
                    "planned": False,
                    "modules": ["simulation"],
                    "test_modules": [],
                    "product_targets": ["chaos-simulation"],
                    "test_targets": [],
                    "suites": [],
                    "gui": False,
                    "qt": False,
                },
                {
                    "id": "full-row",
                    "planned": False,
                    "modules": ["source-interaction", "simulation"],
                    "test_modules": [],
                    "product_targets": ["chaos-simulation", "chaos-source-interaction"],
                    "test_targets": [],
                    "suites": [],
                    "gui": False,
                    "qt": False,
                },
            ],
        }
        errors = isolation_matrix.config_policy_errors(config, allowlist, root)
        assert errors == [
            "simulation-row: modules omit required production dependency source-interaction for simulation"
        ], errors


def test_isolation_matrix_cli_fixtures() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-matrix-cli-") as tmp:
        root = Path(tmp) / "repo"
        root.mkdir()
        write(root / "CMakeLists.txt", "add_library(chaos-simulation STATIC source.cpp)\n")
        write(root / "source.cpp", "int fixtureValue() { return 0; }\n")
        allowlist = {
            "modules": {
                "simulation": {
                    "path": "src/simulation",
                    "production_targets": ["chaos-simulation"],
                    "test_targets": [],
                }
            }
        }
        config = {
            "schema": 1,
            "owner": "integration",
            "rows": [
                {
                    "id": "planned-row",
                    "planned": True,
                    "modules": ["simulation"],
                    "test_modules": [],
                    "product_targets": ["chaos-simulation"],
                    "test_targets": [],
                    "suites": [],
                    "gui": False,
                    "qt": False,
                }
            ],
        }
        allowlist_path = root / "allowlist.json"
        config_path = root / "matrix.json"
        write(allowlist_path, json.dumps(allowlist, indent=2) + "\n")
        write(config_path, json.dumps(config, indent=2) + "\n")
        planned_proc = subprocess.run(
            [PYTHON, str(HERE / "isolation_matrix.py"), "--root", str(root),
             "--config", str(config_path), "--allowlist", str(allowlist_path), "--row", "planned-row"],
            capture_output=True, text=True,
        )
        planned_output = planned_proc.stdout + planned_proc.stderr
        assert planned_proc.returncode == 1, planned_output
        assert "FAIL planned-row" in planned_output and "planned row target" in planned_output, planned_output
        unknown_proc = subprocess.run(
            [PYTHON, str(HERE / "isolation_matrix.py"), "--root", str(root),
             "--config", str(config_path), "--allowlist", str(allowlist_path), "--row", "no-such-row"],
            capture_output=True, text=True,
        )
        unknown_output = unknown_proc.stdout + unknown_proc.stderr
        assert unknown_proc.returncode == 2, unknown_output
        assert "FAIL unknown isolation matrix row" in unknown_output, unknown_output

        bad_config = dict(config)
        bad_config.pop("schema", None)
        bad_config["rows"] = [dict(config["rows"][0], gui="no")]
        bad_path = root / "bad-matrix.json"
        write(bad_path, json.dumps(bad_config, indent=2) + "\n")
        bad_proc = subprocess.run(
            [PYTHON, str(HERE / "isolation_matrix.py"), "--root", str(root),
             "--config", str(bad_path), "--allowlist", str(allowlist_path)],
            capture_output=True, text=True,
        )
        bad_output = bad_proc.stdout + bad_proc.stderr
        assert bad_proc.returncode == 2, bad_output
        assert "FAIL config:" in bad_output and "schema" in bad_output and "gui must be boolean" in bad_output, bad_output

        # Active row CLI end-to-end: a clean fixture passes, a failed row fails.
        active_root = Path(tmp) / "active"
        active_root.mkdir()
        write(active_root / "src/simulation/CMakeLists.txt", "add_library(chaos-simulation STATIC source.cpp)\n")
        write(active_root / "src/simulation/source.cpp", "int fixtureValue() { return 0; }\n")
        write(active_root / "tests/simulation/CMakeLists.txt", """add_executable(fixture-test test.cpp)
add_test(NAME fixture-suite COMMAND fixture-test)
""")
        write(active_root / "tests/simulation/test.cpp", "int main() { return 0; }\n")
        active_allowlist = {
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
        active_config = {
            "schema": 1,
            "owner": "integration",
            "rows": [{
                "id": "active-row",
                "planned": False,
                "modules": ["simulation"],
                "test_modules": ["simulation"],
                "product_targets": ["chaos-simulation"],
                "test_targets": ["fixture-test"],
                "suites": ["fixture-suite"],
                "gui": False,
                "qt": False,
            }],
        }
        active_allowlist_path = active_root / "allowlist.json"
        active_config_path = active_root / "matrix.json"
        write(active_allowlist_path, json.dumps(active_allowlist, indent=2) + "\n")
        write(active_config_path, json.dumps(active_config, indent=2) + "\n")
        pass_proc = subprocess.run(
            [PYTHON, str(HERE / "isolation_matrix.py"), "--root", str(active_root),
             "--config", str(active_config_path), "--allowlist", str(active_allowlist_path),
             "--row", "active-row"],
            capture_output=True, text=True, timeout=180,
        )
        pass_output = pass_proc.stdout + pass_proc.stderr
        assert pass_proc.returncode == 0, pass_output
        assert "PASS active-row" in pass_output, pass_output
        assert "1 suites passed" in pass_output, pass_output
        write(active_root / "tests/simulation/CMakeLists.txt", """add_executable(fixture-test test.cpp)
add_test(NAME fixture-suite COMMAND fixture-test)
add_test(NAME unexpected-suite COMMAND fixture-test)
""")
        fail_proc = subprocess.run(
            [PYTHON, str(HERE / "isolation_matrix.py"), "--root", str(active_root),
             "--config", str(active_config_path), "--allowlist", str(active_allowlist_path),
             "--row", "active-row"],
            capture_output=True, text=True, timeout=180,
        )
        fail_output = fail_proc.stdout + fail_proc.stderr
        assert fail_proc.returncode == 1, fail_output
        assert "FAIL active-row" in fail_output and "unexpected test registrations" in fail_output, fail_output


def test_isolation_matrix_qt_prefix_fixture() -> None:
    import isolation_matrix

    with tempfile.TemporaryDirectory(prefix="chaos-matrix-qt-prefix-") as tmp:
        base = Path(tmp)
        repo = base / "repo"
        repo.mkdir()
        git(repo, "init", "-q")
        git(repo, "config", "user.email", "fixture@example.test")
        git(repo, "config", "user.name", "Fixture")
        write(repo / "README.md", "fixture\n")
        git(repo, "add", ".")
        git(repo, "commit", "-q", "-m", "base")
        linked = base / "linked"
        git(repo, "worktree", "add", "--detach", str(linked), "HEAD")
        prefix = repo / isolation_matrix.QT_PREFIX_REL
        prefix.mkdir(parents=True)
        assert isolation_matrix.resolve_qt_prefix(linked, {}) == prefix
        explicit = base / "explicit-qt"
        explicit.mkdir()
        assert isolation_matrix.resolve_qt_prefix(linked, {"CHAOS_QT_PREFIX": str(explicit)}) == explicit
        git(repo, "worktree", "remove", "--force", str(linked))


def test_verification_scripts_fixture() -> None:
    with tempfile.TemporaryDirectory(prefix="chaos-wrappers-") as tmp:
        base = Path(tmp)
        repo = base / "repo"
        arch = repo / "tests/architecture"
        arch.mkdir(parents=True)
        for name in ("run-local-verification.sh", "run-integration-check.sh"):
            destination = arch / name
            destination.write_text((HERE / name).read_text(encoding="utf-8"), encoding="utf-8")
            os.chmod(destination, 0o755)
        write(arch / "guard.py", """import os, sys
with open(os.environ["STUB_LOG"], "a", encoding="utf-8") as handle:
    handle.write("guard " + (sys.argv[1] if len(sys.argv) > 1 else "") + "\\n")
if os.environ.get("STUB_FAIL") == "guard:" + (sys.argv[1] if len(sys.argv) > 1 else ""):
    sys.exit(1)
""")
        write(arch / "test_guards.py", """import os, sys
with open(os.environ["STUB_LOG"], "a", encoding="utf-8") as handle:
    handle.write("test_guards\\n")
if os.environ.get("STUB_FAIL") == "test_guards":
    sys.exit(1)
""")
        matrix_stub = arch / "run-isolation-matrix.sh"
        matrix_stub.write_text("""#!/usr/bin/env bash
printf 'matrix\\n' >> "${STUB_LOG}"
[[ "${STUB_FAIL:-}" == "matrix" ]] && exit 1
exit 0
""", encoding="utf-8")
        os.chmod(matrix_stub, 0o755)
        git(repo, "init", "-q")
        git(repo, "config", "user.email", "fixture@example.test")
        git(repo, "config", "user.name", "Fixture")
        write(repo / "README.md", "fixture\n")
        git(repo, "add", ".")
        git(repo, "commit", "-q", "-m", "base")

        def run_wrapper(script: str, fail: str = "", revision: str | None = None) -> Tuple[subprocess.CompletedProcess, List[str]]:
            log = base / "stub.log"
            log.write_text("", encoding="utf-8")
            env = os.environ.copy()
            env["STUB_LOG"] = str(log)
            env["STUB_FAIL"] = fail
            command = ["bash", str(arch / script), "scope.json"]
            if revision is not None:
                command.append(revision)
            proc = subprocess.run(
                command,
                cwd=repo, env=env, capture_output=True, text=True,
            )
            return proc, [line for line in log.read_text(encoding="utf-8").splitlines() if line]

        local_proc, local_log = run_wrapper("run-local-verification.sh")
        assert local_proc.returncode == 0, local_proc.stdout + local_proc.stderr
        assert local_log == ["guard check", "test_guards", "guard scope"], local_log
        integration_proc, integration_log = run_wrapper("run-integration-check.sh")
        assert integration_proc.returncode == 0, integration_proc.stdout + integration_proc.stderr
        assert integration_log == ["guard check", "test_guards", "guard scope", "matrix"], integration_log
        failed_local, failed_local_log = run_wrapper("run-local-verification.sh", "guard:check")
        assert failed_local.returncode != 0, "local verification ignored a failing guard stage"
        assert failed_local_log == ["guard check"], failed_local_log
        failed_integration, failed_integration_log = run_wrapper("run-integration-check.sh", "matrix")
        assert failed_integration.returncode != 0, "integration verification ignored a failing matrix stage"
        assert failed_integration_log == ["guard check", "test_guards", "guard scope", "matrix"], failed_integration_log

        candidate = git(repo, "rev-parse", "HEAD").stdout.strip()
        write(repo / "dirty.txt", "dirty\n")
        revision_proc, revision_log = run_wrapper("run-integration-check.sh", revision=candidate)
        assert revision_proc.returncode == 0, revision_proc.stdout + revision_proc.stderr
        assert revision_log == ["guard check", "test_guards", "guard scope", "matrix"], revision_log
        worktrees = git(repo, "worktree", "list", "--porcelain").stdout.splitlines()
        assert sum(1 for line in worktrees if line.startswith("worktree ")) == 1, worktrees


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
    with tempfile.TemporaryDirectory(prefix="chaos-legal-cmake-") as tmp:
        build = Path(tmp) / "build"
        configure = subprocess.run(
            ["cmake", "-S", str(fixture), "-B", str(build)],
            capture_output=True, text=True, timeout=120,
        )
        assert configure.returncode == 0, f"legal FrameView CMake configure failed:\n{configure.stdout}{configure.stderr}"
        build_proc = subprocess.run(
            ["cmake", "--build", str(build), "--parallel", "2"],
            capture_output=True, text=True, timeout=120,
        )
        assert build_proc.returncode == 0, f"legal FrameView CMake build failed:\n{build_proc.stdout}{build_proc.stderr}"
        run_proc = subprocess.run(
            [str(build / "legal-frame-view-reader")],
            capture_output=True, text=True, timeout=30,
        )
        assert run_proc.returncode == 0, f"legal FrameView reader failed:\n{run_proc.stdout}{run_proc.stderr}"


def _facade_include_roots(repo: Path) -> List[Path]:
    allowlist = json.loads((repo / "tests/architecture/allowlist.json").read_text(encoding="utf-8"))
    approved = list(allowlist["approved_exports"]["chaos-interaction"])
    expected = ["src/interaction/include", "src/simulation/values/include"]
    assert sorted(approved) == sorted(expected), (
        f"manual facade include roots must match approved exports: {approved}"
    )
    roots = [(repo / root).resolve() for root in approved]
    assert all(root.is_dir() for root in roots), f"missing exported include root: {roots}"
    return roots


FACADE_CLOSURE = {
    "src/interaction/include/chaos/interaction/session.h",
    "src/interaction/include/chaos/interaction/input.h",
    "src/interaction/include/chaos/interaction/values.h",
    "src/simulation/values/include/chaos/simulation/values/geometry.h",
    "src/simulation/values/include/chaos/simulation/values/roles.h",
    "src/simulation/values/include/chaos/simulation/values/snapshot.h",
    "src/simulation/values/include/chaos/simulation/values/startup.h",
}


def test_current_legal_reader(repo: Path) -> None:
    fixtures = repo / "tests/architecture/fixtures"
    source = fixtures / "current/legal_frame_view_reader.cpp"
    include_roots = _facade_include_roots(repo)
    compiler = os.environ.get("CXX", "c++")
    values_header = (repo / "src/interaction/include/chaos/interaction/values.h").read_text(encoding="utf-8")
    exported_aliases = set(re.findall(r"\busing\s+chaos::simulation::([A-Za-z_]\w*)\s*;", values_header))
    approved_aliases = {
        "Frame", "WaveGeometry", "SourceRole", "ShellRole", "RunPhase",
        "SourcePhase", "Snapshot", "Classification", "FrameHandling",
        "SimulationConfig", "DisplaySettings", "StartupSettings",
        "StartupDiagnostic",
    }
    assert exported_aliases == approved_aliases, (
        f"public facade value aliases differ from the approved 13 values: {sorted(exported_aliases)}"
    )
    quoted_includes = re.findall(r'#include\s+"([^"]+)"', source.read_text(encoding="utf-8"))
    assert quoted_includes == ["chaos/interaction/session.h"], (
        f"facade reader must include only chaos/interaction/session.h, got {quoted_includes}"
    )
    compile_cmd = [compiler, "-std=c++17", "-fsyntax-only"]
    for root in include_roots:
        compile_cmd.extend(["-I", str(root)])
    compile_cmd.append(str(source))
    compile_proc = subprocess.run(compile_cmd, capture_output=True, text=True, cwd=repo)
    assert compile_proc.returncode == 0, (
        f"current legal FrameView reader did not compile with allowlist-derived facade roots:\n"
        f"{compile_proc.stdout}{compile_proc.stderr}"
    )
    mm_cmd = [compiler, "-std=c++17", "-MM"]
    for root in include_roots:
        mm_cmd.extend(["-I", str(root)])
    mm_cmd.append(str(source))
    mm_proc = subprocess.run(mm_cmd, capture_output=True, text=True, cwd=repo)
    assert mm_proc.returncode == 0, f"-MM closure inspection failed for the public facade reader:\n{mm_proc.stderr}"
    joined = mm_proc.stdout.replace("\\\n", " ")
    assert ":" in joined, f"-MM output lacked a dependency list:\n{mm_proc.stdout}"
    deps = shlex.split(joined.split(":", 1)[1])
    source_resolved = source.resolve()
    actual_closure = set()
    for dep in deps:
        dep_path = Path(dep)
        if not dep_path.is_absolute():
            dep_path = repo / dep_path
        dep_resolved = dep_path.resolve()
        if dep_resolved == source_resolved:
            continue
        try:
            relative = dep_resolved.relative_to(repo)
        except ValueError:
            raise AssertionError(
                f"public facade reader dependency resolves outside repository: {dep_resolved}"
            ) from None
        actual_closure.add(relative.as_posix())
    assert actual_closure == FACADE_CLOSURE, (
        f"public facade reader closure differs from the approved header set: {sorted(actual_closure)}"
    )
    with tempfile.TemporaryDirectory(prefix="chaos-facade-reader-") as tmp:
        project = Path(tmp) / "project"
        shutil.copytree(repo / "src/source-interaction", project / "src/source-interaction")
        shutil.copytree(repo / "src/simulation", project / "src/simulation")
        shutil.copytree(repo / "src/interaction", project / "src/interaction")
        write(project / "CMakeLists.txt", """cmake_minimum_required(VERSION 3.21)
project(ChaosFacadeReader LANGUAGES CXX)
add_subdirectory(src/source-interaction)
add_subdirectory(src/simulation)
add_subdirectory(src/interaction)
add_executable(legal-frame-view-reader legal_frame_view_reader.cpp)
target_compile_features(legal-frame-view-reader PRIVATE cxx_std_17)
target_link_libraries(legal-frame-view-reader PRIVATE chaos-interaction)
""")
        write(project / "legal_frame_view_reader.cpp", source.read_text(encoding="utf-8"))
        build = Path(tmp) / "build"
        configure = subprocess.run(
            ["cmake", "-S", str(project), "-B", str(build)],
            capture_output=True, text=True, timeout=120,
        )
        assert configure.returncode == 0, (
            f"staged facade reader CMake configure failed:\n{configure.stdout}{configure.stderr}"
        )
        build_proc = subprocess.run(
            ["cmake", "--build", str(build), "--parallel", "2"],
            capture_output=True, text=True, timeout=180,
        )
        assert build_proc.returncode == 0, (
            f"staged facade reader CMake build failed:\n{build_proc.stdout}{build_proc.stderr}"
        )
        run_proc = subprocess.run(
            [str(build / "legal-frame-view-reader")],
            capture_output=True, text=True, timeout=30,
        )
        assert run_proc.returncode == 0, (
            f"staged facade reader failed its checks (exit {run_proc.returncode}):\n"
            f"{run_proc.stdout}{run_proc.stderr}"
        )


NEGATIVE_POLICY_READERS = {
    "camera-policy-reader.cpp": "Camera",
    "input-engine-policy-reader.cpp": "InputEngine",
    "pointer-effects-policy-reader.cpp": "PointerEffects",
    "internal-camera-header-reader.cpp": "internal/camera.h",
    "internal-input-header-reader.cpp": "internal/input.h",
    "legacy-root-header-reader.cpp": "interaction/internal/camera.h",
    "simulation-geometry-header-reader.cpp": "chaos/simulation/geometry.h",
    "simulation-operation-header-reader.cpp": "chaos/simulation/simulation.h",
    "simulation-operation-name-reader.cpp": "Simulation",
    "simulation-roles-header-reader.cpp": "chaos/simulation/roles.h",
    "simulation-schedule-header-reader.cpp": "chaos/simulation/schedule.h",
    "simulation-snapshot-header-reader.cpp": "chaos/simulation/snapshot.h",
    "simulation-startup-header-reader.cpp": "chaos/simulation/startup.h",
}


def test_current_negative_policy_readers(repo: Path) -> None:
    directory = repo / "tests/architecture/fixtures/current/negative"
    files = sorted(directory.glob("*.cpp"))
    assert {path.name for path in files} == set(NEGATIVE_POLICY_READERS), (
        f"negative policy reader fixture roster differs: {[path.name for path in files]}"
    )
    compiler = os.environ.get("CXX", "c++")
    include_roots = _facade_include_roots(repo)
    for source in files:
        cmd = [compiler, "-std=c++17", "-fsyntax-only"]
        for root in include_roots:
            cmd.extend(["-I", str(root)])
        cmd.append(str(source))
        proc = subprocess.run(cmd, capture_output=True, text=True, cwd=repo)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, (
            f"negative policy reader unexpectedly compiled with only public facade roots: {source.name}\n{output}"
        )
        expected = NEGATIVE_POLICY_READERS[source.name]
        assert expected in output, (
            f"negative policy reader {source.name} failed without naming {expected!r}:\n{output}"
        )


SIMULATION_DIRECT_CONSUMER_ROOTS = [
    "src/simulation/include",
    "src/simulation/values/include",
]

DIRECT_CONSUMER_NEGATIVE_READERS = {
    "geometry-through-simulation-header.cpp": ("simulationGeometry",),
    "geometry-through-direct-header.cpp": (
        "chaos/simulation/geometry.h",
        "simulationGeometry",
    ),
    "source-role-through-simulation-header.cpp": ("sourceRole",),
    "source-role-through-direct-header.cpp": (
        "chaos/simulation/roles.h",
        "sourceRole",
    ),
    "shell-role-through-simulation-header.cpp": ("shellRole",),
    "shell-role-through-direct-header.cpp": (
        "chaos/simulation/roles.h",
        "shellRole",
    ),
    "shell-roles-through-simulation-header.cpp": ("shellRoles",),
    "shell-roles-through-direct-header.cpp": (
        "chaos/simulation/roles.h",
        "shellRoles",
    ),
}


def _direct_consumer_include_roots(repo: Path) -> List[Path]:
    allowlist = json.loads((repo / "tests/architecture/allowlist.json").read_text(encoding="utf-8"))
    approved_simulation = list(allowlist["approved_exports"]["chaos-simulation"])
    assert sorted(approved_simulation) == sorted(SIMULATION_DIRECT_CONSUMER_ROOTS), (
        f"Simulation direct-consumer include roots must match approved exports: {approved_simulation}"
    )
    roots: List[str] = []
    for target in ("chaos-simulation", "chaos-interaction", "chaos-tools"):
        for root in allowlist["approved_exports"][target]:
            if root not in roots:
                roots.append(root)
    resolved = [(repo / root).resolve() for root in roots]
    assert all(root.is_dir() for root in resolved), f"missing approved export root: {resolved}"
    return resolved


def test_current_direct_consumer_simulation_boundary(repo: Path) -> None:
    simulation_include = repo / "src/simulation/include/chaos/simulation"
    for hidden in ("geometry.h", "roles.h"):
        assert not (simulation_include / hidden).exists(), (
            f"hidden Simulation helper header remains public: {hidden}"
        )
    negative_dir = repo / "tests/architecture/fixtures/current/direct-consumer-negative"
    files = sorted(negative_dir.glob("*.cpp"))
    assert {path.name for path in files} == set(DIRECT_CONSUMER_NEGATIVE_READERS), (
        f"direct-consumer negative probe roster differs: {[path.name for path in files]}"
    )
    compiler = os.environ.get("CXX", "c++")
    include_roots = _direct_consumer_include_roots(repo)
    for source in files:
        cmd = [compiler, "-std=c++17", "-fsyntax-only"]
        for root in include_roots:
            cmd.extend(["-I", str(root)])
        cmd.append(str(source))
        proc = subprocess.run(cmd, capture_output=True, text=True, cwd=repo)
        output = proc.stdout + proc.stderr
        assert proc.returncode != 0, (
            f"direct-consumer negative probe unexpectedly compiled: {source.name}\n{output}"
        )
        expected_tokens = DIRECT_CONSUMER_NEGATIVE_READERS[source.name]
        assert any(token in output for token in expected_tokens), (
            f"direct-consumer negative probe {source.name} failed without naming "
            f"{expected_tokens!r}:\n{output}"
        )
    positive = repo / "tests/architecture/fixtures/current/simulation_classify_consumer.cpp"
    quoted_includes = re.findall(r'#include\s+"([^"]+)"', positive.read_text(encoding="utf-8"))
    assert quoted_includes == ["chaos/simulation/simulation.h"], (
        f"Simulation classify consumer must include only chaos/simulation/simulation.h, got {quoted_includes}"
    )
    with tempfile.TemporaryDirectory(prefix="chaos-simulation-classify-consumer-") as tmp:
        project = Path(tmp) / "project"
        shutil.copytree(repo / "src/source-interaction", project / "src/source-interaction")
        shutil.copytree(repo / "src/simulation", project / "src/simulation")
        write(project / "CMakeLists.txt", """cmake_minimum_required(VERSION 3.21)
project(ChaosSimulationClassifyConsumer LANGUAGES CXX)
add_subdirectory(src/source-interaction)
add_subdirectory(src/simulation)
add_executable(simulation-classify-consumer simulation_classify_consumer.cpp)
target_compile_features(simulation-classify-consumer PRIVATE cxx_std_17)
target_link_libraries(simulation-classify-consumer PRIVATE chaos-simulation)
""")
        write(project / "simulation_classify_consumer.cpp", positive.read_text(encoding="utf-8"))
        build = Path(tmp) / "build"
        configure = subprocess.run(
            ["cmake", "-S", str(project), "-B", str(build), "-DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON"],
            capture_output=True, text=True, timeout=120,
        )
        assert configure.returncode == 0, (
            f"Simulation classify consumer CMake configure failed:\n{configure.stdout}{configure.stderr}"
        )
        build_proc = subprocess.run(
            ["cmake", "--build", str(build), "--parallel", "2"],
            capture_output=True, text=True, timeout=180,
        )
        assert build_proc.returncode == 0, (
            f"Simulation classify consumer CMake build failed:\n{build_proc.stdout}{build_proc.stderr}"
        )
        run_proc = subprocess.run(
            [str(build / "simulation-classify-consumer")],
            capture_output=True, text=True, timeout=30,
        )
        assert run_proc.returncode == 0, (
            f"Simulation classify consumer failed its checks (exit {run_proc.returncode}):\n"
            f"{run_proc.stdout}{run_proc.stderr}"
        )


def test_current_data_only_value_reader(repo: Path) -> None:
    source = repo / "tests/architecture/fixtures/current/data_only_value_reader.cpp"
    with tempfile.TemporaryDirectory(prefix="chaos-value-reader-") as tmp:
        executable = Path(tmp) / "data_only_value_reader"
        cmd = [
            os.environ.get("CXX", "c++"), "-std=c++17",
            "-I", str(repo / "src/simulation/values/include"),
            str(source), "-o", str(executable),
        ]
        proc = subprocess.run(cmd, capture_output=True, text=True)
        assert proc.returncode == 0, f"current data-only value reader did not compile:\n{proc.stderr}"
        run_proc = subprocess.run([str(executable)], capture_output=True, text=True)
        assert run_proc.returncode == 0, (
            f"current data-only value reader failed its checks:\n{run_proc.stdout}{run_proc.stderr}"
        )


def test_current_source_interaction_boundary_reader(repo: Path) -> None:
    allowlist = json.loads((repo / "tests/architecture/allowlist.json").read_text(encoding="utf-8"))
    module = allowlist["modules"]["source-interaction"]
    assert module.get("planned") is False, "source-interaction module must be active"
    assert module.get("pure") is True, "source-interaction module must be pure"
    assert module.get("public_header_roots") == ["src/source-interaction/include/**"], (
        "source-interaction public header roots must match the declared boundary root"
    )
    assert module.get("value_header_roots") == [], (
        "source-interaction must declare no value header roots"
    )
    assert "source-interaction-test" in module.get("test_targets", []), (
        "source-interaction test target must be declared"
    )
    assert "chaos-source-interaction" in allowlist.get("required_test_suites", []), (
        "chaos-source-interaction must be a required test suite"
    )
    outgoing = [
        edge for edge in allowlist.get("allowed_edges", [])
        if edge.get("from") == "source-interaction"
    ]
    assert not outgoing, f"source-interaction must have no outgoing edge: {outgoing}"
    approved = list(allowlist["approved_exports"]["chaos-source-interaction"])
    expected_roots = ["src/source-interaction/include"]
    assert sorted(approved) == sorted(expected_roots), (
        f"source-interaction include roots must match approved exports: {approved}"
    )
    include_roots = [(repo / root).resolve() for root in approved]
    assert all(root.is_dir() for root in include_roots), f"missing exported include root: {include_roots}"
    source = repo / "tests/architecture/fixtures/current/source_interaction_boundary_reader.cpp"
    quoted_includes = re.findall(r'#include\s+"([^"]+)"', source.read_text(encoding="utf-8"))
    assert quoted_includes == ["chaos/source_interaction/boundary.h"], (
        f"source-interaction boundary reader must include only the boundary header, got {quoted_includes}"
    )
    compiler = os.environ.get("CXX", "c++")
    compile_cmd = [compiler, "-std=c++17", "-fsyntax-only"]
    for root in include_roots:
        compile_cmd.extend(["-I", str(root)])
    compile_cmd.append(str(source))
    compile_proc = subprocess.run(compile_cmd, capture_output=True, text=True, cwd=repo)
    assert compile_proc.returncode == 0, (
        f"current source-interaction boundary reader did not compile with allowlist-derived roots:\n"
        f"{compile_proc.stdout}{compile_proc.stderr}"
    )
    mm_cmd = [compiler, "-std=c++17", "-MM"]
    for root in include_roots:
        mm_cmd.extend(["-I", str(root)])
    mm_cmd.append(str(source))
    mm_proc = subprocess.run(mm_cmd, capture_output=True, text=True, cwd=repo)
    assert mm_proc.returncode == 0, f"-MM closure inspection failed for the boundary reader:\n{mm_proc.stderr}"
    joined = mm_proc.stdout.replace("\\\n", " ")
    assert ":" in joined, f"-MM output lacked a dependency list:\n{mm_proc.stdout}"
    deps = shlex.split(joined.split(":", 1)[1])
    source_resolved = source.resolve()
    actual_closure = set()
    for dep in deps:
        dep_path = Path(dep)
        if not dep_path.is_absolute():
            dep_path = repo / dep_path
        dep_resolved = dep_path.resolve()
        if dep_resolved == source_resolved:
            continue
        try:
            relative = dep_resolved.relative_to(repo)
        except ValueError:
            raise AssertionError(
                f"boundary reader dependency resolves outside repository: {dep_resolved}"
            ) from None
        actual_closure.add(relative.as_posix())
    expected_closure = {"src/source-interaction/include/chaos/source_interaction/boundary.h"}
    assert actual_closure == expected_closure, (
        f"boundary reader closure differs from the namespace-only boundary header: {sorted(actual_closure)}"
    )
    with tempfile.TemporaryDirectory(prefix="chaos-si-boundary-reader-") as tmp:
        project = Path(tmp) / "project"
        shutil.copytree(repo / "src/source-interaction", project / "src/source-interaction")
        write(project / "CMakeLists.txt", """cmake_minimum_required(VERSION 3.21)
project(ChaosSourceInteractionBoundaryReader LANGUAGES CXX)
add_subdirectory(src/source-interaction)
add_executable(source-interaction-boundary-reader source_interaction_boundary_reader.cpp)
target_compile_features(source-interaction-boundary-reader PRIVATE cxx_std_17)
target_link_libraries(source-interaction-boundary-reader PRIVATE chaos-source-interaction)
""")
        write(project / "source_interaction_boundary_reader.cpp", source.read_text(encoding="utf-8"))
        build = Path(tmp) / "build"
        configure = subprocess.run(
            ["cmake", "-S", str(project), "-B", str(build), "-DCMAKE_DISABLE_FIND_PACKAGE_Qt6=ON"],
            capture_output=True, text=True, timeout=120,
        )
        assert configure.returncode == 0, (
            f"staged boundary reader CMake configure failed:\n{configure.stdout}{configure.stderr}"
        )
        build_proc = subprocess.run(
            ["cmake", "--build", str(build), "--parallel", "2"],
            capture_output=True, text=True, timeout=180,
        )
        assert build_proc.returncode == 0, (
            f"staged boundary reader CMake build failed:\n{build_proc.stdout}{build_proc.stderr}"
        )
        run_proc = subprocess.run(
            [str(build / "source-interaction-boundary-reader")],
            capture_output=True, text=True, timeout=30,
        )
        assert run_proc.returncode == 0, (
            f"staged boundary reader failed its checks (exit {run_proc.returncode}):\n"
            f"{run_proc.stdout}{run_proc.stderr}"
        )


def qt_free_inventory_discrepancies(allowlist_path: Path, isolation_path: Path) -> List[str]:
    allowlist = json.loads(allowlist_path.read_text(encoding="utf-8"))
    matrix = json.loads(isolation_path.read_text(encoding="utf-8"))
    policy_required = {str(name) for name in allowlist.get("required_test_suites", [])}
    policy_required.discard("chaos-architecture-guards")
    active_qt_free = set()
    for row in matrix.get("rows", []):
        if not isinstance(row, dict):
            continue
        if row.get("planned") or row.get("qt"):
            continue
        active_qt_free.update(str(name) for name in row.get("suites", []))
    discrepancies: List[str] = []
    for name in sorted(policy_required - active_qt_free):
        discrepancies.append(
            f"policy-required Qt-free suite {name} is absent from active Qt-free isolation rows"
        )
    for name in sorted(active_qt_free - policy_required):
        discrepancies.append(
            f"active Qt-free isolation suite {name} is absent from policy required_test_suites"
        )
    return discrepancies


def test_live_qt_free_suite_inventory(repo: Path) -> None:
    allowlist_path = repo / "tests/architecture/allowlist.json"
    isolation_path = repo / "tests/architecture/isolation-matrix.json"
    allowlist = json.loads(allowlist_path.read_text(encoding="utf-8"))
    assert "chaos-simulation-parameter-definitions-io" in allowlist.get("required_test_suites", []), (
        "policy must require chaos-simulation-parameter-definitions-io"
    )
    discrepancies = qt_free_inventory_discrepancies(allowlist_path, isolation_path)
    assert not discrepancies, (
        "live Qt-free suite inventories drift: " + "; ".join(discrepancies)
    )


def test_qt_free_suite_inventory_drift_fixture(repo: Path) -> None:
    allowlist_path = repo / "tests/architecture/allowlist.json"
    isolation_path = repo / "tests/architecture/isolation-matrix.json"
    allowlist = json.loads(allowlist_path.read_text(encoding="utf-8"))
    matrix = json.loads(isolation_path.read_text(encoding="utf-8"))
    assert any(
        not isinstance(row, dict) or (not row.get("planned") and not row.get("qt"))
        for row in matrix.get("rows", [])
    ), "isolation matrix must contain an active Qt-free row"
    with tempfile.TemporaryDirectory(prefix="chaos-suite-inventory-") as tmp:
        policy_path = Path(tmp) / "allowlist.json"
        policy_isolation_path = Path(tmp) / "isolation-matrix.json"
        write(policy_path, json.dumps(allowlist, indent=2) + "\n")
        write(policy_isolation_path, json.dumps(matrix, indent=2) + "\n")
        assert qt_free_inventory_discrepancies(policy_path, policy_isolation_path) == [], (
            "matching fixture inventories must pass"
        )

        drifted_policy = json.loads(json.dumps(allowlist))
        drifted_policy["required_test_suites"].append("chaos-policy-only-suite")
        write(policy_path, json.dumps(drifted_policy, indent=2) + "\n")
        policy_errors = qt_free_inventory_discrepancies(policy_path, policy_isolation_path)
        assert len(policy_errors) == 1 and "chaos-policy-only-suite" in policy_errors[0], (
            f"policy-only drift was not reported by name: {policy_errors}"
        )

        write(policy_path, json.dumps(allowlist, indent=2) + "\n")
        drifted_matrix = json.loads(json.dumps(matrix))
        for row in drifted_matrix["rows"]:
            if not row.get("planned") and not row.get("qt"):
                row["suites"].append("chaos-isolation-only-suite")
                break
        write(policy_isolation_path, json.dumps(drifted_matrix, indent=2) + "\n")
        isolation_errors = qt_free_inventory_discrepancies(policy_path, policy_isolation_path)
        assert len(isolation_errors) == 1 and "chaos-isolation-only-suite" in isolation_errors[0], (
            f"isolation-only drift was not reported by name: {isolation_errors}"
        )

        ignored_matrix = json.loads(json.dumps(matrix))
        ignored_matrix["rows"].append({
            "id": "planned-fixture-row",
            "planned": True,
            "modules": [],
            "test_modules": [],
            "product_targets": [],
            "test_targets": [],
            "suites": ["chaos-planned-row-only-suite"],
            "gui": False,
            "qt": False,
        })
        for row in ignored_matrix["rows"]:
            if row.get("planned") or row.get("qt"):
                row["suites"].append("chaos-ignored-row-suite")
        write(policy_isolation_path, json.dumps(ignored_matrix, indent=2) + "\n")
        assert qt_free_inventory_discrepancies(policy_path, policy_isolation_path) == [], (
            "planned and Qt isolation rows must not count toward the active Qt-free inventory"
        )

        guards_matrix = json.loads(json.dumps(matrix))
        for row in guards_matrix["rows"]:
            if not row.get("planned") and not row.get("qt"):
                row["suites"].append("chaos-architecture-guards")
                break
        write(policy_isolation_path, json.dumps(guards_matrix, indent=2) + "\n")
        guards_errors = qt_free_inventory_discrepancies(policy_path, policy_isolation_path)
        assert len(guards_errors) == 1 and "chaos-architecture-guards" in guards_errors[0], (
            "chaos-architecture-guards must be excluded from the policy side only: "
            f"{guards_errors}"
        )


def test_live_repo(repo: Path) -> None:
    allowlist = repo / "tests/architecture/allowlist.json"
    proc = subprocess.run(
        [PYTHON, str(GUARD), "check", "--root", str(repo), "--allowlist", str(allowlist)],
        capture_output=True,
        text=True,
    )
    assert proc.returncode == 0, f"live architecture guards failed:\n{proc.stdout}{proc.stderr}"


def test_live_split_gui_suites(repo: Path) -> None:
    gui_dir = repo / "src/gui"
    assert not (gui_dir / "space-view-test.cpp").exists(), (
        "the monolithic desktop test source must stay deleted after the topic split"
    )
    support = gui_dir / "gui-test-support.h"
    assert support.exists(), "shared GUI test support header is missing"
    support_text = support.read_text(encoding="utf-8")
    assert "#pragma once" in support_text, "GUI test support header must be self-guarding"
    assert "QTEST_MAIN" not in support_text, "test support header must not define a test executable entry"
    assert "../interaction/internal/" not in support_text, (
        "internal Interaction headers must not be included from shared GUI test support"
    )
    assert not re.search(r'#include\s+"[^"]*\.cpp"', support_text), (
        "shared GUI test support must not include test bodies"
    )

    topics = {
        "gui-rendering-test.cpp": "GuiRenderingTest",
        "gui-input-test.cpp": "GuiInputTest",
        "gui-popup-test.cpp": "GuiPopupTest",
        "gui-run-lifecycle-test.cpp": "GuiRunLifecycleTest",
    }
    combined = support_text
    for source_name, class_name in topics.items():
        text = (gui_dir / source_name).read_text(encoding="utf-8")
        combined += text
        assert '#include "gui-test-support.h"' in text, f"{source_name} does not use the shared support header"
        assert text.count("QTEST_MAIN(") == 1 and f"QTEST_MAIN({class_name})" in text, (
            f"{source_name} must define one QTEST_MAIN entry for {class_name}"
        )
        assert f'#include "{source_name[:-4]}.moc"' in text, (
            f"{source_name} must include its own generated moc file"
        )
        quoted_cpp_includes = re.findall(r'#include\s+"([^"]+\.cpp)"', text)
        assert not quoted_cpp_includes, (
            f"{source_name} must not aggregate test bodies via .cpp includes: {quoted_cpp_includes}"
        )
        has_internal_headers = "../interaction/internal/" in text
        assert has_internal_headers == (source_name == "gui-input-test.cpp"), (
            f"internal Interaction test headers must appear only in gui-input-test.cpp, checked {source_name}"
        )

    for retired in (
        "geometryDerivation",
        "resolutionCadenceGeometry",
        "frameDeadlines",
        "configuration",
        "previewConfiguration",
        "startupResolutionAndAlternatingConfiguration",
        "complementaryDisplayImpulseRendering",
    ):
        assert not re.search(rf"\bvoid\s+{retired}\s*\(", combined), (
            f"retired selector {retired} remains in the split desktop GUI suite"
        )

    dispatcher = gui_dir / "space-view-test-dispatch.cpp"
    assert dispatcher.exists(), "thin space-view-test selector dispatcher is missing"
    dispatcher_text = dispatcher.read_text(encoding="utf-8")
    assert "QTEST_MAIN" not in dispatcher_text, "dispatcher must not contain test bodies"
    assert not re.search(r'#include\s+"[^"]*\.cpp"', dispatcher_text), (
        "dispatcher must not include test bodies"
    )
    for target in topics:
        assert target[:-4] in dispatcher_text, f"dispatcher does not route to {target[:-4]}"

    dispatcher_script = gui_dir / "dispatcher-compat-test.sh"
    assert dispatcher_script.exists(), "dispatcher compatibility test script is missing"
    script_text = dispatcher_script.read_text(encoding="utf-8")
    for token in (
        "space-view-test",
        "--show-only=json-v1",
        "space-view-dispatcher",
        "RESOURCE_LOCK",
        "desktop-display",
        "QT_SCALE_FACTOR=2",
        "83",
        "sourcePopup()",
        "-output",
    ):
        assert token in script_text, f"dispatcher compatibility script lacks {token!r}"
    for retired in (
        "geometryDerivation",
        "resolutionCadenceGeometry",
        "frameDeadlines",
        "configuration",
        "previewConfiguration",
        "startupResolutionAndAlternatingConfiguration",
        "complementaryDisplayImpulseRendering",
    ):
        assert retired in script_text, f"dispatcher compatibility script does not reject retired {retired}"

    cmake_text = (gui_dir / "CMakeLists.txt").read_text(encoding="utf-8")
    assert "src/gui/dispatcher-compat-test.sh" in cmake_text, (
        "CMakeLists.txt does not register the dispatcher compatibility script"
    )
    assert re.search(r"add_test\(\s*NAME\s+space-view-dispatcher\b", cmake_text), (
        "CMakeLists.txt lacks the space-view-dispatcher CTest case"
    )
    lock_blocks = re.findall(r"set_tests_properties\((.*?)\)", cmake_text, re.S)
    assert any(
        "space-view-dispatcher" in block
        and "RESOURCE_LOCK" in block
        and "desktop-display" in block
        for block in lock_blocks
    ), "space-view-dispatcher lacks the desktop-display resource lock in CMakeLists.txt"
    assert "add_dependencies(gui-popup-test chaos-session-probe)" in cmake_text, (
        "gui-popup-test must depend on chaos-session-probe for focused builds"
    )
    assert "add_dependencies(gui-run-lifecycle-test chaos-session-probe)" in cmake_text, (
        "gui-run-lifecycle-test must depend on chaos-session-probe for focused builds"
    )
    expected_topic_targets = {
        "gui-rendering-test": ["gui-rendering-test.cpp", "gui-test-support.h"],
        "gui-input-test": [
            "gui-input-test.cpp",
            "session-input-presentation-test.cpp",
            "gui-test-support.h",
        ],
        "gui-popup-test": [
            "gui-popup-test.cpp",
            "session-popup-test.cpp",
            "gui-test-support.h",
        ],
        "gui-run-lifecycle-test": [
            "gui-run-lifecycle-test.cpp",
            "session-driver-test.cpp",
            "gui-test-support.h",
        ],
    }
    for target, expected_sources in expected_topic_targets.items():
        match = re.search(
            rf"qt_add_executable\(\s*{re.escape(target)}\s+(.*?)\)", cmake_text, re.S
        )
        assert match, f"CMakeLists.txt lacks a separate qt_add_executable target for {target}"
        actual_sources = re.findall(r"[\w./-]+\.(?:cpp|h)", match.group(1))
        assert actual_sources == expected_sources, (
            f"{target} sources differ from the expected topic translation units: {actual_sources}"
        )
    dispatcher_dependencies = re.search(
        r"add_dependencies\(\s*space-view-test(.*?)\)", cmake_text, re.S
    )
    assert dispatcher_dependencies, "space-view-test dispatcher lacks target dependencies"
    for target in expected_topic_targets:
        assert target in dispatcher_dependencies.group(1), (
            f"space-view-test dispatcher does not depend on {target}"
        )


def main() -> int:
    if not __debug__:
        print("FAIL: fixture suite must not run with Python optimization (-O/PYTHONOPTIMIZE)", file=sys.stderr)
        return 1
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=str(HERE.parents[1]))
    args = parser.parse_args()
    repo = Path(args.root).resolve()
    runner = TestRunner()

    runner.case("positive: legal FrameView reader fixture passes and compiles", test_legal_fixture)
    runner.case("positive: current legal FrameView reader links, runs and inspects exact closure",
                lambda: test_current_legal_reader(repo))
    runner.case("negative: current facade hides policy names and internal headers",
                lambda: test_current_negative_policy_readers(repo))
    runner.case("positive: direct Simulation consumer classifies while hidden helpers stay unreachable",
                lambda: test_current_direct_consumer_simulation_boundary(repo))
    runner.case("positive: current data-only value reader compiles with only values root",
                lambda: test_current_data_only_value_reader(repo))
    runner.case("positive: current source-interaction boundary reader compiles, links and runs with only its usage root",
                lambda: test_current_source_interaction_boundary_reader(repo))
    runner.case("positive: live repository graph and header guards pass", lambda: test_live_repo(repo))
    runner.case("positive: live Qt-free suite inventories match policy and active rows",
                lambda: test_live_qt_free_suite_inventory(repo))
    runner.case("fixtures: Qt-free suite inventory drift is reported by name in both directions",
                lambda: test_qt_free_suite_inventory_drift_fixture(repo))
    runner.case("positive: live desktop GUI suites are split by topic without test-body aggregation",
                lambda: test_live_split_gui_suites(repo))
    runner.expect_pass("positive: Tools SQLite package, runtime, direct and alias links pass",
                       add_tools_module)
    runner.expect_pass("positive: non-Tools target transitive static SQLite closure passes",
                       mut_sqlite_transitive_static_closure)
    runner.expect_pass("positive: required parameter I/O suite registration passes",
                       mut_parameter_io_suite_registered)
    runner.expect_pass("positive: baseline fixture project passes")
    runner.expect_pass("positive: approved matching exception suppresses violation", mut_used_exception)
    runner.expect_pass("positive: named test-only exception suppresses test consumer violation", mut_used_test_exception)
    runner.expect_pass("positive: source-based test-only exception covers untargeted test source",
                       mut_untargeted_test_source_exception)
    runner.expect_pass("positive: commented-out include is ignored", mut_commented_include)
    runner.expect_pass("positive: bracket CMake comment is ignored", mut_bracket_comment_ignored)
    runner.expect_pass("positive: raw string include is ignored", mut_raw_string_include_ignored)
    runner.expect_pass("positive: unresolved system angle include is ignored", mut_system_angle_include_ignored)
    runner.expect_pass("positive: alias and imported targets do not become model targets", mut_alias_and_imported_targets)
    runner.expect_pass("positive: legacy add_test signature registers required suite", mut_legacy_add_test)
    runner.expect_pass("positive: approved private include root and compile usage pass", mut_approved_private_and_compile)
    runner.expect_pass("positive: local queue.h in pure module is not Qt", mut_local_queue_header)
    runner.expect_pass("positive: split value-root baseline passes", make_split_value_base)
    runner.expect_pass("positive: public closure permits provider without value roots",
                       mut_public_closure_provider_without_value_root)

    # Graph negatives.
    runner.expect_reject("graph: forbidden direct link", mut_forbidden_link, [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: dependency cycle", mut_cycle, [("dependency-cycle", "chaos-simulation")])
    runner.expect_reject("graph: unknown production target", mut_unknown_target, [("unknown-production-target", "chaos-extra")])
    runner.expect_reject("graph: missing declared target", mut_missing_declared_target,
                         [("missing-declared-target", "chaos-ghost")])
    runner.expect_reject("graph: unresolved link generator expression", mut_unresolved_link_generator,
                         [("unresolved-generator-expression", "CONFIG:Debug")])
    runner.expect_reject("graph: unresolved CMake variable in link fails closed", mut_unresolved_variable_link,
                         [("unresolved-cmake-variable", "FORBIDDEN_LIB")])
    runner.expect_reject("graph: generator expression source fails closed", mut_generator_source,
                         [("unresolved-generator-expression", "TARGET_OBJECTS")])
    runner.expect_reject("graph: generator expression include root fails closed", mut_generator_include,
                         [("unresolved-generator-expression", "CONFIG:Debug")])
    runner.expect_reject("graph: generator expression compile option fails closed", mut_generator_compile_option,
                         [("unresolved-generator-expression", "CONFIG:Debug")])
    runner.expect_reject("graph: foreach legacy implicit items are modeled", mut_foreach_implicit_items,
                         [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: foreach RANGE loop is modeled", mut_foreach_range,
                         [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: ALIAS link is resolved to its target", mut_alias_link,
                         [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: production target cannot link a test target", mut_production_links_test_target,
                         [("forbidden-direct-link", "interaction-test")])
    runner.expect_reject("graph: test target foreign source rejected", mut_test_target_foreign_source,
                         [("foreign-implementation-source", "test target source")])
    runner.expect_reject("graph: public edge requires PUBLIC visibility", mut_public_edge_private_link,
                         [("unapproved-usage-requirement", "must be PUBLIC")])
    runner.expect_reject("graph: foreign implementation source", mut_foreign_source, [("foreign-implementation-source", "src/gui/main.cpp")])
    runner.expect_reject("graph: unauthorized test target cross-module link", mut_test_target_forbidden_link,
                         [("forbidden-direct-link", "chaos-simulation")])
    runner.expect_reject("graph: invalid allowlist schema", mut_invalid_visibility,
                         [("invalid-allowlist-schema", "visibility")])
    runner.expect_reject("graph: missing allowlist schema version", mut_missing_schema,
                         [("invalid-allowlist-schema", "schema")])
    runner.expect_reject("graph: missing required allowlist key", mut_missing_required_key,
                         [("invalid-allowlist-schema", "approved_exports")])
    runner.expect_reject("graph: missing module value_header_roots declaration",
                         mut_missing_module_value_root_decl,
                         [("invalid-allowlist-schema", "value_header_roots")])
    runner.expect_reject("graph: wrong allowlist field type is structured", mut_modules_wrong_type,
                         [("invalid-allowlist-schema", "modules")])
    runner.expect_reject("graph: overlapping module source paths rejected", mut_overlapping_source_paths,
                         [("invalid-allowlist-schema", "declared by simulation")])
    runner.expect_reject("graph: malformed allowlist rejected cleanly", mut_malformed_allowlist,
                         [("invalid-allowlist-schema", "cannot load allowlist")])
    runner.expect_reject("graph: unapproved include root", mut_unapproved_include_root, [("unapproved-include-root", "destination=src")])
    runner.expect_reject("graph: unapproved usage requirement", mut_unapproved_usage_requirement, [("unapproved-usage-requirement", "chaos-simulation")])
    runner.expect_reject("graph: exported compile definition rejected", mut_compile_definition_usage,
                         [("unapproved-usage-requirement", "LEAK=1")])
    runner.expect_reject("graph: Qt link in pure target", mut_qt_in_pure, [("qt-in-pure-target", "Qt6::Core")])
    runner.expect_reject("graph: Qt discovery in pure module", mut_qt_discovery_in_pure, [("qt-in-pure-target", "Qt6")])
    runner.expect_reject("graph: reverse model edge rejected", mut_reverse_model_edge,
                         [("forbidden-direct-link", "chaos-source-interaction")])
    runner.expect_reject("graph: missing required suite", mut_missing_suite, [("missing-required-suite", "chaos-simulation")])
    for sqlite_form in (
        "sqlite3",
        "sqlite3.lib",
        "libsqlite3",
        "libsqlite3.lib",
        "sqlite3.so",
        "libsqlite3.so",
        "libsqlite3.so.0",
        "libsqlite3.so.0.8.6",
        "sqlite3.a",
        "libsqlite3.a",
        "libsqlite3.dylib",
        "libsqlite3.dll",
        "libsqlite3.dll.a",
        "/usr/lib/x86_64-linux-gnu/libsqlite3.so.0",
        "SQLite::SQLite3",
        "SQLite3::SQLite3",
        "sqlite3-runtime",
        "sqlite3_runtime",
        "-lsqlite3",
    ):
        runner.expect_reject(
            f"graph: SQLite link form {sqlite_form} rejected outside Tools",
            make_sqlite_link_mutation(sqlite_form),
            [
                ("forbidden-sqlite-link", "target=chaos-simulation"),
                ("forbidden-sqlite-link", "source=src/simulation/CMakeLists.txt"),
                ("forbidden-sqlite-link", sqlite_form),
            ],
        )
    runner.expect_reject(
        "graph: SQLite alias chain rejected outside Tools",
        mut_sqlite_alias_chain,
        [
            ("forbidden-sqlite-link", "SQLite::SQLite3"),
            ("forbidden-sqlite-link", "sqlite-package-alias-2"),
        ],
    )
    runner.expect_reject(
        "graph: SQLite imported target location rejected outside Tools",
        mut_sqlite_imported_target,
        [
            ("forbidden-sqlite-link", "target=chaos-simulation"),
            ("forbidden-sqlite-link", "destination=storage-runtime"),
            ("forbidden-sqlite-link", "libsqlite3.so.0"),
        ],
    )
    runner.expect_reject(
        "graph: SQLite alias of imported target location rejected outside Tools",
        mut_sqlite_imported_target_alias,
        [
            ("forbidden-sqlite-link", "target=chaos-simulation"),
            ("forbidden-sqlite-link", "destination=storage-runtime"),
            ("forbidden-sqlite-link", "storage-alias"),
        ],
    )
    runner.expect_reject(
        "graph: SQLite imported target location in multi-target set_property rejected",
        mut_sqlite_multi_target_set_property,
        [
            ("forbidden-sqlite-link", "target=chaos-simulation"),
            ("forbidden-sqlite-link", "destination=storage-target-b"),
            ("forbidden-sqlite-link", "libsqlite3.so.0"),
        ],
    )
    runner.expect_reject(
        "graph: SQLite imported target IMPORTED_IMPLIB rejected outside Tools",
        mut_sqlite_imported_implib,
        [
            ("forbidden-sqlite-link", "target=chaos-simulation"),
            ("forbidden-sqlite-link", "destination=storage-runtime"),
            ("forbidden-sqlite-link", "sqlite3.lib"),
        ],
    )
    runner.expect_reject(
        "graph: unresolved imported target location fails closed",
        mut_sqlite_imported_location_unresolved,
        [("unresolved-cmake-variable", "${SQLITE_LIBRARY}")],
    )
    runner.expect_reject(
        "graph: SQLite imported interface link property rejected outside Tools",
        mut_sqlite_imported_interface_property,
        [
            ("forbidden-sqlite-link", "target=chaos-simulation"),
            ("forbidden-sqlite-link", "storage-wrapper"),
            ("forbidden-sqlite-link", "sqlite3"),
        ],
    )
    runner.expect_reject(
        "graph: SQLite imported interface target_link_libraries rejected outside Tools",
        mut_sqlite_imported_interface_target_link,
        [
            ("forbidden-sqlite-link", "target=chaos-simulation"),
            ("forbidden-sqlite-link", "storage-wrapper"),
            ("forbidden-sqlite-link", "sqlite3"),
        ],
    )
    runner.expect_reject(
        "graph: SQLite link in non-Tools test target rejected",
        mut_sqlite_test_target_link,
        [
            ("forbidden-sqlite-link", "target=chaos-test"),
            ("forbidden-sqlite-link", "sqlite3"),
        ],
    )
    runner.expect_reject(
        "graph: renamed parameter I/O suite reported missing",
        mut_parameter_io_suite_renamed,
        [("missing-required-suite", "chaos-simulation-parameter-definitions-io")],
    )
    runner.expect_reject(
        "graph: removed parameter I/O suite reported missing",
        mut_parameter_io_suite_removed,
        [("missing-required-suite", "chaos-simulation-parameter-definitions-io")],
    )
    runner.expect_reject("exceptions: unapproved exception", mut_unapproved_exception, [("unapproved-exception", "missing-approval")])
    runner.expect_reject("exceptions: whitespace approval rejected", mut_unapproved_whitespace_exception,
                         [("unapproved-exception", "blank-approval")])
    runner.expect_reject("exceptions: unknown kind rejected", mut_unknown_exception_kind,
                         [("unapproved-exception", "unknown-kind-exception")])
    runner.expect_reject("exceptions: duplicate id rejected", mut_duplicate_exception_id,
                         [("unapproved-exception", "duplicate-id")])
    runner.expect_reject("exceptions: wildcard match rejected", mut_wildcard_exception,
                         [("unapproved-exception", "wildcard-match")])
    runner.expect_reject("exceptions: overbroad test exception rejected", mut_test_exception_without_operation,
                         [("unapproved-exception", "overbroad-test-access")])
    runner.expect_reject("exceptions: operation-only test exception rejected",
                         mut_test_exception_operation_only,
                         [("unapproved-exception", "operation-only-test-access")])
    runner.expect_reject("exceptions: production-target test exception rejected as unapproved",
                         mut_test_exception_on_production_consumer,
                         [("unapproved-exception", "test-only-on-production")])
    runner.expect_reject("exceptions: non-test-source test exception rejected as unapproved",
                         mut_test_exception_non_test_source,
                         [("unapproved-exception", "non-test-source-test-access")])
    runner.expect_reject("exceptions: undeclared-target test exception rejected as unapproved",
                         mut_test_exception_undeclared_target,
                         [("unapproved-exception", "undeclared-target-test-access")])
    runner.expect_reject("exceptions: traversal test exception source rejected as unapproved",
                         mut_test_exception_traversal_source,
                         [("unapproved-exception", "traversal-source-test-access")])
    runner.expect_reject("exceptions: shared-source production consumer rejects test exception and reports unused",
                         mut_shared_source_test_exception_rejected,
                         [("forbidden-direct-include",
                           "src/simulation/include/chaos/simulation/values/frame.h"),
                          ("unused-exception", "shared-source-test-exception")])
    runner.expect_reject("exceptions: test-matching production exception rejected and unused",
                         mut_production_exception_on_test_consumer,
                         [("forbidden-direct-link", "chaos-simulation"),
                          ("unused-exception", "production-on-test")])
    runner.expect_reject("exceptions: expired exception", mut_expired_exception, [("expired-exception", "expired-bridge")])
    runner.expect_reject("exceptions: unused exception", mut_unused_exception, [("unused-exception", "never-used")])
    runner.expect_reject("exceptions: mismatched exception does not suppress", mut_exception_mismatch,
                         [("forbidden-direct-link", "chaos-simulation"), ("unused-exception", "mismatched-bridge")])
    runner.case("guard: invalid --today exits 2 with structured violation", test_invalid_today)
    runner.case("guard: missing CXX executable is a structured violation", test_missing_cxx_compiler)
    runner.case("guard: graph and headers subcommands isolate exception domains", test_subcommand_domain_exceptions)

    # Header negatives.
    runner.expect_reject("headers: reverse model include rejected", mut_reverse_model_include,
                         [("forbidden-direct-include", "src/simulation/include/chaos/simulation/geometry.h")])
    runner.expect_reject("headers: reverse model public header include rejected",
                         mut_reverse_model_public_header_include,
                         [("forbidden-direct-include", "src/simulation/include/chaos/simulation/geometry.h")])
    runner.expect_reject("headers: split-root value closure rejects operation header",
                         mut_split_operation_header_leak,
                         [("operational-declaration-in-value-closure", "non-value header"),
                          ("operational-declaration-in-value-closure",
                           "src/simulation/include/chaos/simulation/geometry.h")])
    runner.expect_reject("headers: split-root value closure rejects operation declaration",
                         mut_split_operation_declaration_leak,
                         [("operational-declaration-in-value-closure", "classify")])
    runner.expect_reject("headers: split-root value closure rejects private internal include",
                         mut_split_private_internal_leak,
                         [("internal-header-in-public-closure",
                           "src/simulation/internal/secret.h")])
    runner.expect_reject("headers: GUI imports Simulation value directly", mut_gui_import_value,
                         [("forbidden-direct-include", "chaos/simulation/values/frame.h")])
    runner.expect_reject("headers: transitive operation leak in value closure", mut_operation_leak,
                         [("operational-declaration-in-value-closure", "classify")])
    runner.expect_reject("headers: trailing-return operation leak in value closure", mut_trailing_return_leak,
                         [("operational-declaration-in-value-closure", "classify")])
    runner.expect_reject("headers: non-value data header in value closure", mut_value_internal_leak,
                         [("operational-declaration-in-value-closure", "src/simulation/other.h"),
                          ("operational-declaration-in-value-closure", "non-value header")])
    runner.expect_reject("headers: public closure rejects non-public same-module header", mut_public_private_header_closure,
                         [("internal-header-in-public-closure", "src/simulation/private.h")])
    runner.expect_reject("headers: Qt include in pure target", mut_qt_include_in_pure,
                         [("qt-in-pure-target", "QString")])
    runner.expect_reject("headers: lowercase Qt include in pure target", mut_qt_lowercase_include,
                         [("qt-in-pure-target", "qstring.h")])
    runner.expect_reject("headers: computed macro include rejected", mut_computed_include,
                         [("unresolved-project-include", "BAD_HEADER")])
    runner.expect_reject("headers: unresolved .hh project include rejected", mut_unresolved_hh_include,
                         [("unresolved-project-include", "module.hh")])
    runner.expect_reject("headers: allowed edge outside provider exports rejected", mut_unapproved_export_boundary,
                         [("unapproved-export-boundary", "src/simulation/simulation.h")])
    runner.expect_reject("headers: public header compile cannot use private dependency exports", mut_public_header_private_dep_leak,
                         [("public-header-compile-failure", "chaos/interaction/session.h")])
    runner.expect_reject("headers: namespace alias rejected", mut_namespace_alias,
                         [("forbidden-qualified-reference", "chaos::simulation")])
    runner.expect_reject("headers: nested foreign namespace declaration rejected", mut_nested_namespace_declaration,
                         [("forbidden-forward-declaration", "namespace:chaos::simulation")])
    runner.expect_reject("headers: foreign scoped enum underlying-type forward rejected", mut_enum_underlying_forward,
                         [("forbidden-forward-declaration", "Geometry")])
    runner.expect_reject("headers: foreign unscoped enum forward rejected", mut_plain_enum_forward,
                         [("forbidden-forward-declaration", "Mode")])
    runner.expect_reject("headers: production code cannot include test fixture", mut_production_includes_test_fixture,
                         [("forbidden-test-include", "tests/simulation/fixtures.h")])
    runner.expect_reject("headers: unapproved resolved include rejected", mut_unapproved_resolved_include,
                         [("unapproved-resolved-include", "outside.h")])
    runner.expect_reject("headers: spaces around qualified reference rejected", mut_spaced_qualified_refs,
                         [("forbidden-qualified-reference", "chaos::simulation::Geometry")])
    runner.expect_reject("headers: leading-scope namespace alias rejected", mut_spaced_qualified_refs,
                         [("forbidden-qualified-reference", "chaos::simulation")])
    runner.expect_reject("headers: nested values namespace reference keeps full symbol", mut_values_namespace_reference,
                         [("forbidden-qualified-reference", "chaos::simulation::values::Snapshot")])
    runner.expect_reject("headers: nested values namespace alias rejected", mut_values_namespace_reference,
                         [("forbidden-qualified-reference", "chaos::simulation::values")])
    runner.expect_reject("headers: same-line operational declaration in value closure", mut_same_line_callable,
                         [("operational-declaration-in-value-closure", "classify")])
    runner.expect_reject("headers: defaulted destructor in value closure", mut_defaulted_destructor,
                         [("operational-declaration-in-value-closure", "DefaultedOps")])
    runner.expect_reject("headers: alignas type forward declaration detected", mut_aligned_forward_declaration,
                         [("forbidden-forward-declaration", "Aligned")])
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
    runner.expect_reject("headers: public re-export closure rejects provider operation header",
                         mut_public_closure_operation_header,
                         [("provider-operation-header-in-public-closure",
                           "src/simulation/include/chaos/simulation/geometry.h")])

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
    runner.case("scope: scope outside repository rejected", test_scope_outside_repository_rejected)
    runner.case("scope: uncommitted scope record rejected", test_uncommitted_scope_record)
    runner.case("scope: base tampering rejected", test_scope_base_tampering_rejected)
    runner.case("scope: ticket tampering rejected", test_scope_ticket_tampering_rejected)
    runner.case("scope: narrowing accepted and widening rejected", test_scope_narrowing_accepted_and_widening_rejected)
    runner.case("exceptions: exception_matches requires the allowlist",
                test_exception_matches_requires_allowlist)
    runner.case("exceptions: undeclared-target consumer classification uses source testness",
                test_undeclared_target_consumer_classification)
    runner.case("exceptions: real test-only exceptions match only listed operations", test_real_test_exceptions_are_specific)
    runner.case("exceptions: live test-only consumers and selectors remain isolated",
                test_live_test_only_consumers_and_selectors_are_isolated)
    runner.case("isolation matrix: clean row accepted and unexpected suite rejected", test_isolation_matrix_fixture)
    runner.case("isolation matrix: JUnit outcomes require one verified pass per case", test_isolation_matrix_junit_outcome_fixture)
    runner.case("isolation matrix: skipped, disabled and failed outcomes fail rows", test_isolation_matrix_incomplete_outcome_fixture)
    runner.case("isolation matrix: GUI staging does not require legacy root sources", test_isolation_matrix_gui_staging_fixture)
    runner.case("isolation matrix: dependency closure required for staged modules", test_isolation_matrix_dependency_closure_fixture)
    runner.case("isolation matrix: Qt prefix falls back to main worktree", test_isolation_matrix_qt_prefix_fixture)
    runner.case("isolation matrix: unknown row and planned activation fail", test_isolation_matrix_cli_fixtures)
    runner.case("verification scripts: stages run and failures propagate", test_verification_scripts_fixture)

    print(f"\nArchitecture guard fixtures: {runner.passed} passed, {len(runner.failures)} failed")
    if runner.failures:
        for failure in runner.failures:
            print(f"  - {failure}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
