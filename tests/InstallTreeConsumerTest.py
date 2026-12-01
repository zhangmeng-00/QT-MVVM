#!/usr/bin/env python3
"""Build, install, and consume every exported Mediator module."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def run(command: list[str], cwd: Path | None = None) -> None:
    print("+", " ".join(command))
    subprocess.run(command, cwd=cwd, check=True)


def write_consumer_project(root: Path) -> None:
    root.mkdir(parents=True, exist_ok=True)
    (root / "CMakeLists.txt").write_text(
        """cmake_minimum_required(VERSION 3.16)
project(MediatorInstallConsumer LANGUAGES CXX)

find_package(MediatorCore CONFIG REQUIRED
    PATHS "${MEDIATOR_FRAMEWORK_PREFIX}/lib/cmake/MediatorCore"
    NO_DEFAULT_PATH
)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE
    Mediator::MediatorCore
    Mediator::MediatorRuntime
    Mediator::MediatorBinding
    Mediator::MediatorLoggingCore
    Mediator::MediatorLoggingUi
    Mediator::MediatorQml
)
""",
        encoding="utf-8",
    )
    (root / "main.cpp").write_text(
        """#include \"BaseModel.h\"
#include \"BaseViewModel.h\"
#include \"AppContext.h\"
#include \"Binding.h\"
#include \"LogEntry.h\"
#include \"Logger.h\"
#include \"LogModel.h\"
#include \"LogListViewModel.h\"
#include \"LogListView.h\"
#include \"QmlMediatorBridge.h\"
#include \"QmlViewModelRegistration.h\"

int main() { return 0; }
""",
        encoding="utf-8",
    )


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path,
                        default=Path(__file__).resolve().parents[1])
    parser.add_argument("--qt-prefix", type=Path,
                        default=Path(os.environ.get(
                            "MEDIATOR_QT_PREFIX", "C:/Qt/5.15.2/msvc2019/lib/cmake")))
    parser.add_argument("--generator", default="Visual Studio 16 2019")
    parser.add_argument("--architecture", default="Win32")
    parser.add_argument("--keep", action="store_true",
                        help="Keep temporary build and consumer directories")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    source = args.source.resolve()
    qt_prefix = args.qt_prefix.resolve()
    cmake = shutil.which("cmake")
    if not cmake:
        raise SystemExit("cmake was not found on PATH")
    if not (source / "CMakeLists.txt").is_file():
        raise SystemExit(f"framework source does not exist: {source}")

    root = Path(tempfile.mkdtemp(prefix="mediator-install-consumer-"))
    try:
        framework_build = root / "framework-build"
        framework_install = root / "framework-install"
        consumer = root / "consumer"
        write_consumer_project(consumer)

        run([
            cmake, "-S", str(source), "-B", str(framework_build),
            "-G", args.generator, "-A", args.architecture,
            f"-DCMAKE_PREFIX_PATH={qt_prefix}",
            "-DMEDIATOR_BUILD_DEMOS=OFF",
            "-DMEDIATOR_BUILD_TESTS=OFF",
            "-DMEDIATOR_ENABLE_BINDING=ON",
            "-DMEDIATOR_ENABLE_LOGGING_CORE=ON",
            "-DMEDIATOR_ENABLE_LOGGING_UI=ON",
            "-DMEDIATOR_ENABLE_QML=ON",
        ])
        run([cmake, "--build", str(framework_build), "--config", "Debug"])
        run([cmake, "--install", str(framework_build), "--config", "Debug",
             "--prefix", str(framework_install)])
        run([
            cmake, "-S", str(consumer), "-B", str(root / "consumer-build"),
            "-G", args.generator, "-A", args.architecture,
            f"-DCMAKE_PREFIX_PATH={qt_prefix}",
            f"-DMEDIATOR_FRAMEWORK_PREFIX={framework_install}",
        ])
        run([cmake, "--build", str(root / "consumer-build"), "--config", "Debug"])
    finally:
        if args.keep:
            print(f"temporary files: {root}")
        else:
            shutil.rmtree(root, ignore_errors=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
