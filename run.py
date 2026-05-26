#!/usr/bin/env python3
"""Unified entry point for visualization and dependency checking.

Provides the same workflow as the Makefile targets but callable from
Python, so users who bypass ``make`` still get dependency checks with
clear install advice before a raw ``ImportError`` can surface.

Commands::

    python3 run.py check                         # check ALL visualization deps
    python3 run.py check <script> [<script> ...] # check deps for specific scripts
    python3 run.py plot-1d <data>                # check + run plot_1d.py
    python3 run.py plot-2d <data>                # check + run plot_2d.py
    python3 run.py plot-3d <data>                # check + run plot_3d.py
    python3 run.py csv-2d  <data>                # check + run out_to_paraview_2d.py
    python3 run.py csv-3d  <data>                # check + run out_to_paraview_3d.py

The ``check`` sub-command also triggers the plotly+kaleido runtime
export smoke-test, so a missing Chrome or a broken kaleido install is
reported before any plotting script runs.
"""

import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_deps import check_all, check_for_script


COMMANDS = {
    'plot-1d': ('plot_1d.py', 'plot'),
    'plot-2d': ('plot_2d.py', 'plot'),
    'plot-3d': ('plot_3d.py', 'plot'),
    'csv-2d':  ('out_to_paraview_2d.py', 'csv'),
    'csv-3d':  ('out_to_paraview_3d.py', 'csv'),
}


def _usage():
    print(__doc__)
    sys.exit(1)


def _run_script(script, data_path):
    here = os.path.dirname(os.path.abspath(__file__))
    script_path = os.path.join(here, script)
    os.execv(sys.executable, [sys.executable, script_path, data_path])


def main(argv):
    if not argv:
        _usage()

    cmd = argv[0]

    if cmd == 'check':
        rest = argv[1:]
        if not rest or '--all' in rest:
            check_all(fatal=True)
        else:
            for s in rest:
                check_for_script(s, fatal=True)
        return 0

    if cmd in COMMANDS:
        script, _ = COMMANDS[cmd]
        if len(argv) < 2:
            print(f"Usage: python3 run.py {cmd} <data>", file=sys.stderr)
            sys.exit(1)
        data_path = argv[1]
        check_for_script(script, fatal=True)
        _run_script(script, data_path)
        return 0

    print(f"Unknown command: {cmd}", file=sys.stderr)
    _usage()
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
