#!/usr/bin/env python3

import shutil
import sys
import subprocess

PY_PACKAGES = {
    "numpy": "numpy",
    "matplotlib": "matplotlib",
    "plotly": "plotly",
}

CXX_TOOL = "g++"
PYTHON_TOOL = "python3"


def check_tool(name):
    path = shutil.which(name)
    return (True, path) if path else (False, None)


def check_py_package(import_name):
    try:
        __import__(import_name)
        return True
    except ImportError:
        return False


def main():
    errors = []

    ok, path = check_tool(CXX_TOOL)
    if ok:
        version = subprocess.run(
            [CXX_TOOL, "--version"],
            capture_output=True, text=True
        ).stdout.split("\n")[0]
        print(f"[OK] {CXX_TOOL}: {path} ({version})")
    else:
        errors.append(f"[MISS] {CXX_TOOL} not found in PATH")

    ok, path = check_tool(PYTHON_TOOL)
    if ok:
        version = subprocess.run(
            [PYTHON_TOOL, "--version"],
            capture_output=True, text=True
        ).stdout.strip()
        print(f"[OK] {PYTHON_TOOL}: {path} ({version})")
    else:
        errors.append(f"[MISS] {PYTHON_TOOL} not found in PATH")

    for pkg_name, import_name in PY_PACKAGES.items():
        if check_py_package(import_name):
            print(f"[OK] python:{pkg_name}")
        else:
            errors.append(f"[MISS] python:{pkg_name} not installed (pip install {pkg_name})")

    if errors:
        print()
        print("Dependency check FAILED:")
        for e in errors:
            print(f"  {e}")
        sys.exit(1)
    else:
        print()
        print("All dependencies satisfied.")


if __name__ == "__main__":
    main()