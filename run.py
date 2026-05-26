#!/usr/bin/env python3
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent

DATA_DIR = SCRIPT_DIR / "data"
PLOTS_DIR = SCRIPT_DIR / "plots"
CSV_DIR = SCRIPT_DIR / "csv"

EXAMPLES = {
    "1d": {
        "description": "1D heat equation - 100 points, 2000 timesteps",
        "args": ["-x", "100", "-t", "2000", "-o", "data1D_100x_2000t.txt"],
    },
    "2d": {
        "description": "2D heat equation - 500x500 points, 3000 timesteps, gold material",
        "args": [
            "-x", "500", "-y", "500", "-t", "3000",
            "-d", "1.272e-4", "-w", "100",
            "-o", "data2D_gold_500xy_3000t.txt",
        ],
    },
    "3d": {
        "description": "3D heat equation - 80x80x80 points, 5000 timesteps, gold material",
        "args": [
            "-x", "80", "-y", "80", "-z", "80", "-t", "5000",
            "-d", "1.272e-4", "-w", "100",
            "-o", "data3D_gold_80xyz_5000t.txt",
        ],
    },
}

REQUIRED_COMMANDS = ["make", "g++"]
REQUIRED_PYTHON_PACKAGES = ["numpy", "matplotlib", "plotly"]


def run_cmd(cmd, cwd=None, check=True, env=None):
    print(f"$ {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=cwd or SCRIPT_DIR, check=check, env=env)
    return result


def ensure_dirs():
    for d in [DATA_DIR, PLOTS_DIR, CSV_DIR]:
        d.mkdir(parents=True, exist_ok=True)


def check_dependencies():
    print("Checking dependencies...\n")
    all_ok = True

    print("Required commands:")
    for cmd in REQUIRED_COMMANDS:
        if shutil.which(cmd):
            print(f"  ✓ {cmd}: {shutil.which(cmd)}")
        else:
            print(f"  ✗ {cmd}: NOT FOUND")
            all_ok = False

    print("\nRequired Python packages:")
    for pkg in REQUIRED_PYTHON_PACKAGES:
        try:
            result = subprocess.run(
                [sys.executable, "-c", f"import {pkg}; print({pkg}.__version__)"],
                capture_output=True, text=True, check=False
            )
            if result.returncode == 0:
                version = result.stdout.strip()
                print(f"  ✓ {pkg}: {version}")
            else:
                print(f"  ✗ {pkg}: NOT INSTALLED")
                all_ok = False
        except Exception:
            print(f"  ✗ {pkg}: NOT INSTALLED")
            all_ok = False

    print()
    if all_ok:
        print("All dependencies are satisfied.")
    else:
        print("Some dependencies are missing. Please install them and try again.")
    return all_ok


def list_examples():
    print("Available examples:\n")
    for name, info in EXAMPLES.items():
        print(f"  {name}")
        print(f"    {info['description']}")
        print(f"    Command: make release && ./build/release/heat_{name} {' '.join(info['args'])}")
        print()


def clean_all():
    print("Cleaning build artifacts and output files...\n")
    run_cmd(["make", "clean-all"])
    print("\nClean complete.")


def build(mode="release"):
    print(f"Building all targets ({mode} mode)...\n")
    run_cmd(["make", mode])
    print(f"\nBuild complete. Binaries in build/{mode}/")


def run_simulation(dim, mode="release", extra_args=None):
    exe = SCRIPT_DIR / "build" / mode / f"heat_{dim}d"
    if not exe.exists():
        print(f"Error: {exe} not found. Build it first with --build.")
        sys.exit(1)

    ensure_dirs()

    output_filename = "output.txt"
    if extra_args:
        for i, arg in enumerate(extra_args):
            if arg == "-o" and i + 1 < len(extra_args):
                output_filename = extra_args[i + 1]
                break

    output_path = DATA_DIR / output_filename
    output_path.parent.mkdir(parents=True, exist_ok=True)

    cmd = [str(exe)]
    if extra_args:
        skip_next = False
        for i, arg in enumerate(extra_args):
            if skip_next:
                skip_next = False
                continue
            if arg == "-o" and i + 1 < len(extra_args):
                cmd.extend(["-o", str(output_path)])
                skip_next = True
            else:
                cmd.append(arg)
    else:
        cmd.extend(["-o", str(output_path)])

    print(f"Running {dim}D simulation...\n")
    run_cmd(cmd)
    print("\nSimulation complete.")
    return output_path


def get_output_file_from_args(args):
    if not args:
        return "output.txt"
    try:
        idx = args.index("-o")
        if idx + 1 < len(args):
            return args[idx + 1]
    except ValueError:
        pass
    return "output.txt"


def resolve_data_path(output_file):
    p = Path(output_file)
    if p.is_absolute() and p.exists():
        return p
    data_path = DATA_DIR / output_file
    if data_path.exists():
        return data_path
    root_path = SCRIPT_DIR / output_file
    if root_path.exists():
        return root_path
    return data_path


def plot(dim, output_file):
    script = f"plot_{dim}d.py"
    script_path = SCRIPT_DIR / script
    if not script_path.exists():
        print(f"Error: {script} not found.")
        sys.exit(1)

    data_file = resolve_data_path(output_file)
    if not data_file.exists():
        print(f"Error: Data file {data_file} not found.")
        sys.exit(1)

    ensure_dirs()

    print(f"Plotting {dim}D results from {data_file.name}...\n")
    env = os.environ.copy()
    env.pop("DISPLAY", None)
    env["MPLBACKEND"] = "Agg"

    result = subprocess.run(
        [sys.executable, str(script_path), str(data_file)],
        cwd=str(SCRIPT_DIR),
        capture_output=True,
        text=True,
        env=env
    )
    print(result.stdout)
    if result.stderr:
        print(result.stderr, file=sys.stderr)
    if result.returncode != 0:
        print(f"Warning: Plotting script returned exit code {result.returncode}")

    for pattern in ["heatmap_*.png", "frames_*"]:
        for f in SCRIPT_DIR.glob(pattern):
            if f.is_file():
                dest = PLOTS_DIR / f.name
                if dest.exists():
                    dest.unlink()
                f.rename(dest)
                print(f"  Moved {f.name} -> plots/{f.name}")
            elif f.is_dir():
                dest = PLOTS_DIR / f.name
                if dest.exists():
                    shutil.rmtree(dest)
                f.rename(dest)
                print(f"  Moved {f.name}/ -> plots/{f.name}/")

    print("\nPlotting complete.")


def export_csv(dim, output_file):
    script = f"out_to_paraview_{dim}d.py"
    script_path = SCRIPT_DIR / script
    if not script_path.exists():
        print(f"Error: {script} not found.")
        sys.exit(1)

    data_file = resolve_data_path(output_file)
    if not data_file.exists():
        print(f"Error: Data file {data_file} not found.")
        sys.exit(1)

    ensure_dirs()

    print(f"Exporting {dim}D results from {data_file.name} to CSV...\n")

    result = subprocess.run(
        [sys.executable, str(script_path), str(data_file)],
        cwd=str(SCRIPT_DIR),
        capture_output=True,
        text=True
    )
    print(result.stdout)
    if result.stderr:
        print(result.stderr, file=sys.stderr)
    if result.returncode != 0:
        print(f"Warning: CSV export script returned exit code {result.returncode}")

    csv_prefix = f"csv_{data_file.name}"
    src_dir = SCRIPT_DIR / csv_prefix
    if src_dir.exists():
        dest_dir = CSV_DIR / data_file.stem
        if dest_dir.exists():
            shutil.rmtree(dest_dir)
        src_dir.rename(dest_dir)
        print(f"  Moved {csv_prefix}/ -> csv/{dest_dir.name}/")

    print("\nCSV export complete.")


def main():
    parser = argparse.ArgumentParser(
        description="Heat Equation - Unified entry script for 1D, 2D, and 3D simulations"
    )

    parser.add_argument(
        "command",
        nargs="?",
        default="run",
        choices=["run", "build", "plot", "csv", "examples", "check", "clean"],
        help="Command to execute (default: run)",
    )

    parser.add_argument(
        "-d", "--dim",
        choices=["1", "2", "3", "1d", "2d", "3d", "all"],
        help="Dimension(s) to operate on: 1, 2, 3, or all",
    )

    parser.add_argument(
        "--example",
        choices=list(EXAMPLES.keys()) + ["all"],
        help="Use a predefined example configuration",
    )

    parser.add_argument(
        "--mode",
        choices=["release", "debug", "sanitize"],
        default="release",
        help="Build mode (default: release)",
    )

    parser.add_argument(
        "--build",
        action="store_true",
        help="Build before running",
    )

    parser.add_argument(
        "--no-plot",
        action="store_true",
        help="Skip plotting step",
    )

    parser.add_argument(
        "--no-csv",
        action="store_true",
        help="Skip CSV export step",
    )

    args, sim_args = parser.parse_known_args()
    extra_args = [a for a in sim_args if a != "--"]

    if args.command == "examples":
        list_examples()
        return

    if args.command == "check":
        ok = check_dependencies()
        sys.exit(0 if ok else 1)

    if args.command == "clean":
        clean_all()
        return

    dims = []

    if args.example:
        if args.example == "all":
            dims = ["1d", "2d", "3d"]
        else:
            dims = [args.example]
            info = EXAMPLES[args.example]
            if not extra_args:
                extra_args = info["args"]
    elif args.dim:
        if args.dim == "all":
            dims = ["1d", "2d", "3d"]
        else:
            dims = [args.dim.lower() if args.dim.lower().endswith("d") else f"{args.dim}d"]
    else:
        dims = ["1d"]

    if args.command == "build":
        build(args.mode)
        return

    if args.command == "plot":
        for d in dims:
            num = d[0]
            output_file = get_output_file_from_args(extra_args)
            if output_file == "output.txt" and len(dims) == 1:
                info = EXAMPLES.get(d)
                if info:
                    output_file = get_output_file_from_args(info["args"])
            plot(num, output_file)
        return

    if args.command == "csv":
        for d in dims:
            num = d[0]
            if num == "1":
                print("Note: CSV export is not supported for 1D simulations (no Paraview script).")
                continue
            output_file = get_output_file_from_args(extra_args)
            if output_file == "output.txt" and len(dims) == 1:
                info = EXAMPLES.get(d)
                if info:
                    output_file = get_output_file_from_args(info["args"])
            export_csv(num, output_file)
        return

    if args.command == "run":
        if args.build:
            build(args.mode)

        results = []
        for d in dims:
            num = d[0]
            dim_extra_args = extra_args
            if not extra_args and EXAMPLES.get(d):
                dim_extra_args = EXAMPLES[d]["args"]

            print(f"\n{'='*60}")
            print(f"Running {num}D example...")
            print(f"{'='*60}")

            try:
                output_path = run_simulation(num, args.mode, dim_extra_args)

                if not args.no_plot:
                    try:
                        plot(num, output_path.name)
                    except Exception as e:
                        print(f"Warning: Plotting failed for {num}D: {e}")

                if not args.no_csv and num in ("2", "3"):
                    try:
                        export_csv(num, output_path.name)
                    except Exception as e:
                        print(f"Warning: CSV export failed for {num}D: {e}")

                results.append((d, True, None))
                print(f"\n✓ {num}D run completed.")
                print(f"  Output file: data/{output_path.name}")
                if not args.no_plot:
                    if num == "1":
                        print(f"  Plot: plots/heatmap_1d_{output_path.stem}.png")
                    elif num == "2":
                        print(f"  Frames: plots/frames_{output_path.name}/")
                    elif num == "3":
                        print(f"  Plot: plots/heatmap_3d_{output_path.stem}.png")
                if num in ("2", "3") and not args.no_csv:
                    print(f"  CSV directory: csv/{output_path.stem}/")
            except Exception as e:
                results.append((d, False, str(e)))
                print(f"\n✗ {num}D run FAILED: {e}")
            print()

        if len(dims) > 1:
            print(f"\n{'='*60}")
            print("Summary:")
            print(f"{'='*60}")
            for name, success, error in results:
                status = "✓ PASS" if success else "✗ FAIL"
                print(f"  {name}: {status}")
                if error:
                    print(f"    Error: {error}")
            passed = sum(1 for _, s, _ in results if s)
            print(f"\nTotal: {passed}/{len(results)} examples passed")


if __name__ == "__main__":
    main()
