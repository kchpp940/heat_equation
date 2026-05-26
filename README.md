# Heat Equation Solvers in C++

This codebase provides illustrative examples of solving the heat equation in 1, 2, and 3 dimensions using C++. Our approach to solving the heat equation leverages both the Finite Element Method (FEM) and the Finite Volume Method (FVM) and periodic boundary conditions.

This repository is designed for educational purposes, with the goal of providing clear, easy-to-understand code for those interested in numerical methods, using heat transfer simulations as an example.

Features
- **Dimensionality**: Includes examples for solving the heat equation in 1, 2, and 3 dimensions
- **Numerical Methods**:
  - **FEM** Implementation: Utilizes the Taylor-Young expansion to approximate solutions, offering an intuitive approach to the Finite Element Method.
  - **FVM** Implementation: Employs a method akin to FEM but uses fluxes for computation. This approach ensures a flux calculation by simulating a finite element difference calculation at the interface.
- **Initial state**: By default a circle/sphere of high temperature is set, but the init function can be customized.
- **Boundary Conditions**: By default, periodic boundary conditions are applied, but it can be changed to set static boundary conditions.

<!-- This repository provides basic heat equation codes in C++ for 1, 2 and 3 dimensions. It uses finite element difference method (FEM) or finite volume difference method (FVM) discretization using the Taylor-Young formula with periodic boundary conditions. -->

---

![Example](images/example.gif)

## Directory Structure

```
heat_equation/
├── build/
│   ├── release/          # Release mode binaries (optimized)
│   │   ├── heat_1d
│   │   ├── heat_2d
│   │   └── heat_3d
│   ├── debug/            # Debug mode binaries
│   │   ├── heat_1d
│   │   ├── heat_2d
│   │   └── heat_3d
│   └── sanitize/         # Sanitize mode binaries (AddressSanitizer + UBSan)
│       ├── heat_1d
│       ├── heat_2d
│       └── heat_3d
├── data/                 # Simulation output data (*.txt)
├── plots/                # Generated plots (*.png, frames/)
├── csv/                  # CSV exports for Paraview
│   └── <name>/           # Per-simulation CSV files
├── heat_equation_1d.cxx
├── heat_equation_2d.cxx
├── heat_equation_3d.cxx
├── plot_1d.py
├── plot_2d.py
├── plot_3d.py
├── out_to_paraview_2d.py
├── out_to_paraview_3d.py
├── run.py                # Unified entry script
├── Makefile
└── README.md
```

## Quick Start (Recommended)

Use the unified `run.py` script for all operations:

```bash
# Check dependencies
python3 run.py check

# List available examples
python3 run.py examples

# Build all targets (release mode)
python3 run.py build

# Run a full pipeline for an example
python3 run.py run --example 1d           # 1D simulation
python3 run.py run --example 2d           # 2D simulation
python3 run.py run --example 3d           # 3D simulation

# Run with custom parameters
python3 run.py run -d 1 --build -- -x 200 -t 1000 -o custom.txt

# Run all examples
python3 run.py run --example all

# Clean everything
python3 run.py clean
```

## Manual Usage

The procedure is the same for all dimensions. Let's say X dimension (replace X with a number between 1 to 3)

```bash
$ git clone https://github.com/fm16191/heat_equation
$ cd heat_equation
# Compile the code (release mode)
$ make release
# Execute
$ ./build/release/heat_Xd
# Visualise
$ python3 plot_Xd.py data/output.txt
$ python3 out_to_paraview_Xd.py data/output.txt
```

## Build Modes

```bash
# Release mode (optimized)
make release

# Debug mode (with debug symbols)
make debug

# Build all
make all

# Clean build artifacts
make clean

# Clean everything (build, data, plots, csv)
make clean-all
```

## Examples

```bash
# Using run.py (recommended)
python3 run.py run --example 1d
python3 run.py run --example 2d
python3 run.py run --example 3d

# Or manually
make release
./build/release/heat_1d -x 100 -t 2000 -o data/data1D_100x_2000t.txt
./build/release/heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o data/data2D_gold_500xy_3000t.txt
./build/release/heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o data/data3D_gold_80xyz_5000t.txt
```

Above are three examples :
- A 100 points simulation over 2000 timesteps with output to `data/data1D_100x_2000t.txt`
- A 500 by 500 points simulation of 3000 timesteps, for a gold material (thermal diffusivity of 1.272e-4), with output each 100 timesteps to `data/data2D_gold_500xy_3000t.txt` (31 data dumps)
- A 80 by 80 by 80 points simulation of 5000 timesteps for a gold material(thermal diffusivity of 1.272e-4), with output each 100 timesteps to `data/data3D_gold_80xyz_5000t.txt` (50 data dumps)

## Visualisation
After executing one heat_equation code for the dimension X, execute the `plot_Xd.py` with the output filename resulting from the simulation


### visualizing 1 Dimension
```bash
# Example for 1 dimension
$ make release
$ ./build/release/heat_1d -x 100 -t 2000 -o data/data1D_100x_2000t.txt
Configuration : 
    ...
Results written to data/data1D_100x_2000t.txt

$ python3 plot_1d.py data/data1D_100x_2000t.txt
# Output: plots/heatmap_1d_data1D_100x_2000t.png
```

![images/heatmap_1d.png](images/heatmap_1d.png)

### visualizing 2 Dimensions
```bash
# Example for 2 dimensions
$ make release
$ ./build/release/heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o data/data2D_gold_500xy_3000t.txt
Configuration : 
    ...
Results written to data/data2D_gold_500xy_3000t.txt

$ python3 plot_2d.py data/data2D_gold_500xy_3000t.txt
$ open plots/frames_data2D_gold_500xy_3000t.txt/frame_0030.png
```

![images/frames_data2D_gold_500xy_3000t.txt_frame_0030.png](images/frames_data2D_gold_500xy_3000t.txt_frame_0030.png)

Make it a gif !

```bash
$ python3 plot_2d.py data/data2D_gold_500xy_3000t.txt
...
Export heatmap frames to folder "frames_data2D_gold_500xy_3000t.txt"
Exporting animation frames complete.

# ImageMagick is required
$ cd plots/frames_data2D_gold_500xy_3000t.txt
$ convert -delay 10 -loop 0 *.png output.gif
```

![images/data2D_gold_500xy_3000t.gif](images/data2D_gold_500xy_3000t.gif)

### visualizing 3 Dimensions

```bash
# Example for 3 dimensions
$ make release
$ ./build/release/heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o data/data3D_gold_80xyz_5000t.txt
Configuration : 
    ...
Results written to data/data3D_gold_80xyz_5000t.txt

$ python3 plot_3d.py data/data3D_gold_80xyz_5000t.txt
$ open plots/heatmap_3d_data3D_gold_80xyz_5000t.png
```

![images/heatmap_3d.png](images/heatmap_3d.png)

<!-- Make it a gif ! -->

Better visualise it with Paraview ..
> It currently uses CSV files, which isn't ideal, and it should be updated to use VTK files at some point.

```bash
$ python3 out_to_paraview_3d.py data/data3D_gold_80xyz_5000t.txt
Simulation dimensions are 80 x 80 x 80
Simulation has 50 steps
80 80 80 512000 512000
...
CSV files written to "csv/data3D_gold_80xyz_5000t/"

$ ls csv/data3D_gold_80xyz_5000t/
data3D_gold_80xyz_5000t.txt_000.csv
...
data3D_gold_80xyz_5000t.txt_049.csv
```

Open Paraview :
- open the `csv/data3D_gold_80xyz_5000t/data3D_gold_80xyz_5000t.txt_..csv` group, select **CSV reader** and leave default settings, click apply
- add a **TableToStructuredGrid** filter on `data3D_gold_80xyz_5000t.txt_00*`, 
- on **whole extent**, set on the right column of the table the dimensions of the simulation, minus one (eg. here it will be 79 79 79 on right column).
- on **x,y,z columns**, set x, y, z
- on representation set to **Volume** for example, and **t** for coloring and click apply

![images/data3D_gold_80xyz_5000t_paraview.gif](images/data3D_gold_80xyz_5000t_paraview.gif)

## run.py Reference

```bash
# Commands
python3 run.py check          # Check dependencies
python3 run.py examples       # List available examples
python3 run.py clean          # Clean all build artifacts and outputs
python3 run.py build          # Build all targets
python3 run.py run            # Run simulation (default: 1D)

# Options
-d, --dim DIM                 # Dimension: 1, 2, 3, 1d, 2d, 3d, or all
--example NAME                # Use predefined example: 1d, 2d, 3d, or all
--mode MODE                   # Build mode: release (default), debug, or sanitize
--build                       # Build before running
--no-plot                     # Skip plotting
--no-csv                      # Skip CSV export

# Pass additional arguments to the solver after --
python3 run.py run -d 1 -- -x 200 -t 1000 -o custom.txt
```
