#!/usr/bin/env python3
"""Shared dependency checking module for visualization scripts.

Usage from a Python script::

    from check_deps import check_deps_for_script
    if not check_deps_for_script(__file__):
        sys.exit(1)

Usage from Makefile::

    python3 -c "from check_deps import check_for_script; check_for_script('plot_1d.py')"
    python3 -m check_deps plot_1d.py
    python3 -m check_deps --all
"""

import sys
import os
import tempfile

DEPS_INFO = {
    'numpy': {
        'pip': 'numpy',
        'conda': 'numpy',
        'desc': 'numerical computing library',
    },
    'matplotlib': {
        'pip': 'matplotlib',
        'conda': 'matplotlib',
        'desc': '2D plotting library',
    },
    'plotly': {
        'pip': 'plotly',
        'conda': 'plotly',
        'desc': 'interactive graphing library',
    },
    'kaleido': {
        'pip': 'kaleido',
        'conda': 'python-kaleido',
        'desc': 'static image export engine for Plotly',
    },
}

SCRIPT_DEPS = {
    'plot_1d.py': ['numpy', 'matplotlib'],
    'plot_2d.py': ['numpy', 'plotly', 'kaleido'],
    'plot_3d.py': ['numpy', 'plotly', 'kaleido'],
    'out_to_paraview_2d.py': ['numpy'],
    'out_to_paraview_3d.py': ['numpy'],
}

RUNTIME_CHECKS = {
    'plotly': '_check_plotly_export',
    'kaleido': '_check_plotly_export',
}


def check_deps(modules, script_name=None, fatal=False):
    """Check that the given Python modules are importable.

    Args:
        modules: List of module names to check.
        script_name: Name of the calling script (for error context).
        fatal: If True, call sys.exit(1) on failure; otherwise return bool.

    Returns:
        True if all modules are available, False otherwise (unless fatal).
    """
    missing = []
    for mod in modules:
        try:
            __import__(mod)
        except ImportError:
            missing.append(mod)

    if missing:
        _print_missing(missing, script_name)
        if fatal:
            sys.exit(1)
        return False

    if not _run_runtime_checks(modules, script_name):
        if fatal:
            sys.exit(1)
        return False

    return True


def _run_runtime_checks(modules, script_name=None):
    """Run additional runtime checks for specific modules."""
    checked = set()
    for mod in modules:
        check_func_name = RUNTIME_CHECKS.get(mod)
        if check_func_name and check_func_name not in checked:
            checked.add(check_func_name)
            check_func = globals().get(check_func_name)
            if check_func:
                ok, msg = check_func()
                if not ok:
                    prefix = f"[{script_name}] " if script_name else ""
                    print(f"\n{prefix}Runtime check failed:", file=sys.stderr)
                    print(f"  {msg}", file=sys.stderr)
                    print(file=sys.stderr)
                    return False
    return True


def _check_plotly_export():
    """Verify that plotly can actually export a PNG image via kaleido.

    This catches cases where kaleido is installed but cannot find
    Chrome/Chromium, or has other runtime issues.
    """
    try:
        import plotly.graph_objects as go
        import plotly.io as pio
    except ImportError:
        return True, None

    try:
        fig = go.Figure(go.Scatter(x=[1, 2], y=[3, 4]))
        with tempfile.NamedTemporaryFile(suffix='.png', delete=False) as f:
            tmp_path = f.name
        try:
            pio.write_image(fig, tmp_path, format='png', width=100, height=100)
            size = os.path.getsize(tmp_path)
            if size < 100:
                return False, (
                    "plotly+kaleido produced an empty or truncated PNG. "
                    "This often means kaleido cannot find Chrome/Chromium. "
                    "Install Chrome/Chromium or set KALEIDO_BINARY_PATH."
                )
        finally:
            try:
                os.unlink(tmp_path)
            except OSError:
                pass
    except Exception as e:
        msg = (
            f"plotly failed to export PNG via kaleido: {e}. "
            "Possible causes:\n"
            "  1. kaleido is installed but Chrome/Chromium is missing\n"
            "  2. kaleido binary is not executable (permission issue)\n"
            "  3. Plotly + kaleido versions are incompatible\n"
            "\n"
            "Solutions:\n"
            "  - Install Google Chrome or Chromium\n"
            "  - Or use: pip install kaleido==0.2.1  (known stable version)\n"
            "  - Or set: export KALEIDO_BINARY_PATH=/path/to/chrome"
        )
        return False, msg

    return True, None


def _print_missing(missing, script_name=None):
    prefix = f"[{script_name}] " if script_name else ""
    print(f"\n{prefix}Missing required Python packages:", file=sys.stderr)
    for mod in missing:
        info = DEPS_INFO.get(mod, {})
        desc = info.get('desc', '')
        label = f" ({desc})" if desc else ""
        print(f"  - {mod}{label}", file=sys.stderr)
    print(file=sys.stderr)
    print("Install with one of:", file=sys.stderr)
    pip_pkgs = ' '.join(DEPS_INFO.get(m, {}).get('pip', m) for m in missing)
    conda_pkgs = ' '.join(DEPS_INFO.get(m, {}).get('conda', m) for m in missing)
    print(f"  pip install {pip_pkgs}", file=sys.stderr)
    print(f"  conda install {conda_pkgs}", file=sys.stderr)
    print(file=sys.stderr)


def check_all(fatal=True):
    """Check all known visualization dependencies (used by Makefile)."""
    all_deps = sorted(set(
        d for deps in SCRIPT_DEPS.values() for d in deps
    ))
    return check_deps(all_deps, script_name='all', fatal=fatal)


def check_for_script(script_path, fatal=True):
    """Check dependencies for a given script file path.

    Args:
        script_path: Path to the script (basename is used to look up deps).
        fatal: If True, exit on failure.
    """
    basename = os.path.basename(script_path)
    deps = SCRIPT_DEPS.get(basename)
    if deps is None:
        print(f"[check_deps] No dependency info for '{basename}', skipping.",
              file=sys.stderr)
        return True
    return check_deps(deps, script_name=basename, fatal=fatal)


def check_deps_for_script(file_path):
    """Convenience wrapper for scripts to call on themselves.

    Usage at top of script::

        from check_deps import check_deps_for_script
        if not check_deps_for_script(__file__):
            sys.exit(1)
    """
    return check_for_script(file_path, fatal=False)


def _main(argv):
    """CLI entry point: python3 -m check_deps [--all] [script.py ...]"""
    if not argv or '--all' in argv:
        check_all(fatal=True)
        return 0
    for arg in argv:
        if arg == '--all':
            continue
        check_for_script(arg, fatal=True)
    return 0


if __name__ == '__main__':
    sys.exit(_main(sys.argv[1:]))
