# Heat Equation Solvers in C++

This codebase provides illustrative examples of solving the heat equation in 1, 2, and 3 dimensions using C++. Our approach to solving the heat equation leverages both the Finite Element Method (FEM) and the Finite Volume Method (FVM) and periodic boundary conditions.

This repository is designed for educational purposes, with the goal of providing clear, easy-to-understand code for those interested in numerical methods, using heat transfer simulations as an example.

## Features

- **Dimensionality**: Includes examples for solving the heat equation in 1, 2, and 3 dimensions
- **Numerical Methods**:
  - **FEM** Implementation: Utilizes the Taylor-Young expansion to approximate solutions, offering an intuitive approach to the Finite Element Method.
  - **FVM** Implementation: Employs a method akin to FEM but uses fluxes for computation. This approach ensures a flux calculation by simulating a finite element difference calculation at the interface.
- **Initial state**: By default a circle/sphere of high temperature is set, but the init function can be customized.
- **Boundary Conditions**: By default, periodic boundary conditions are applied, but it can be changed to set static boundary conditions.

---

## Directory Structure

```
heat_equation/
├── build/          # Compiled binaries (generated)
├── data/           # Simulation output data (generated)
├── plots/          # Generated plots and frames (generated)
├── csv/            # CSV files for ParaView (generated)
├── heat_equation_1d.cxx
├── heat_equation_2d.cxx
├── heat_equation_3d.cxx
├── plot_1d.py
├── plot_2d.py
├── plot_3d.py
├── out_to_paraview_2d.py
├── out_to_paraview_3d.py
└── Makefile
```

## Quick Start

```bash
# Clone and build
git clone https://github.com/fm16191/heat_equation
cd heat_equation
make

# Run 1D example (simulate + plot)
make example-1d

# Run 2D example (simulate + plot)
make example-2d

# Run 3D example (simulate + plot)
make example-3d
```

## Make Targets

### Build Targets
- `make` or `make all` - Build all solvers
- `make build` - Build all solvers (alias for `make all`)
- `make heat_1d` - Build 1D solver only
- `make heat_2d` - Build 2D solver only
- `make heat_3d` - Build 3D solver only

### Run Targets
- `make run-1d` - Run 1D solver with default parameters, output: `data/heat_1d.txt`
- `make run-2d` - Run 2D solver with default parameters, output: `data/heat_2d.txt`
- `make run-3d` - Run 3D solver with default parameters, output: `data/heat_3d.txt`

### Plot Targets
- `make plot-1d` - Plot 1D results from `data/heat_1d.txt`, output: `plots/heat_1d.png`
- `make plot-2d` - Plot 2D results from `data/heat_2d.txt`, output: `plots/frames_heat_2d/`
- `make plot-3d` - Plot 3D results from `data/heat_3d.txt`, output: `plots/heat_3d.png`

### ParaView Targets
- `make paraview-2d` - Export 2D results from `data/heat_2d.txt` to CSV, output: `csv/heat_2d/`
- `make paraview-3d` - Export 3D results from `data/heat_3d.txt` to CSV, output: `csv/heat_3d/`

### Example Targets
- `make example-1d` - Run + plot 1D example, output: `data/heat_1d_example.txt` → `plots/heat_1d_example.png`
- `make example-2d` - Run + plot 2D example, output: `data/heat_2d_example.txt` → `plots/frames_heat_2d_example/`
- `make example-3d` - Run + plot 3D example, output: `data/heat_3d_example.txt` → `plots/heat_3d_example.png`

### Clean Targets
- `make clean` - Remove build directory
- `make clean-all` - Remove all generated directories

## Manual Usage

The procedure is the same for all dimensions. Let's say X dimension (replace X with a number between 1 to 3)

### Compile
```bash
make heat_Xd
```

### Execute
```bash
./build/heat_Xd [options]
```

**Default output file**: `data/heat_Xd.txt`

### Visualise
```bash
python3 plot_Xd.py data/heat_Xd.txt
python3 out_to_paraview_Xd.py data/heat_Xd.txt
```

## Command Line Options

### 1D Solver Options
```bash
./build/heat_1d [-vxtdoh]

Options:
 -v                  Use Finite Volume Method. Default: Finite Element Method
 -x <points>         Set the number of spatial grid points. Default: 80
 -t <steps>          Set the number of temporal grid points. Default: 5000
 -d <diffusivity>    Set the thermal diffusivity coefficient. Default: 2.3e-5
 -o <filename>       Set the output filename. Default: data/heat_1d.txt
 -h, --help          Show this message and exit
```

### 2D Solver Options
```bash
./build/heat_2d [-vxytdowh]

Options:
 -v                  Use Finite Volume Method. Default: Finite Element Method
 -x <points>         Set the number of spatial grid points in X axis. Default: 200
 -y <points>         Set the number of spatial grid points in Y axis. Default: 200
 -t <steps>          Set the number of temporal grid points. Default: 2000
 -d <diffusivity>    Set the thermal diffusivity coefficient. Default: 2.3e-5
 -o <filename>       Set the output filename. Default: data/heat_2d.txt
 -w <interval>       Set the interval between each data write. Default: only final result
 -h, --help          Show this message and exit
```

### 3D Solver Options
```bash
./build/heat_3d [-vxyztdowh]

Options:
 -v                  Use Finite Volume Method. Default: Finite Element Method
 -x <points>         Set the number of spatial grid points in X axis. Default: 100
 -y <points>         Set the number of spatial grid points in Y axis. Default: 100
 -z <points>         Set the number of spatial grid points in Z axis. Default: 100
 -t <steps>          Set the number of temporal grid points. Default: 100
 -d <diffusivity>    Set the thermal diffusivity coefficient. Default: 2.3e-5
 -o <filename>       Set the output filename. Default: data/heat_3d.txt
 -w <interval>       Set the interval between each data write. Default: only final result
 -h, --help          Show this message and exit
```

## Examples

### Example 1: 1D Simulation
```bash
make
./build/heat_1d -x 100 -t 2000 -o data/heat_1d_example.txt
python3 plot_1d.py data/heat_1d_example.txt
```

A 100 points simulation over 2000 timesteps with output to `data/heat_1d_example.txt`

Plot output: `plots/heat_1d_example.png`

### Example 2: 2D Simulation
```bash
make
./build/heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o data/heat_2d_example.txt
python3 plot_2d.py data/heat_2d_example.txt --force
```

A 500 by 500 points simulation of 3000 timesteps, for a gold material (thermal diffusivity of 1.272e-4), with output each 100 timesteps to `data/heat_2d_example.txt`

Plot output: `plots/frames_heat_2d_example/frame_XXXX.png`

**Make it a GIF:**
```bash
cd plots/frames_heat_2d_example
convert -delay 10 -loop 0 *.png output.gif
```

**Export to CSV for ParaView:**
```bash
python3 out_to_paraview_2d.py data/heat_2d_example.txt --force
```

CSV files written to `csv/heat_2d_example/`

### Example 3: 3D Simulation
```bash
make
./build/heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o data/heat_3d_example.txt
python3 plot_3d.py data/heat_3d_example.txt
```

An 80 by 80 by 80 points simulation of 5000 timesteps for a gold material (thermal diffusivity of 1.272e-4), with output each 100 timesteps to `data/heat_3d_example.txt`

Plot output: `plots/heat_3d_example.png`

**Export to CSV for ParaView:**
```bash
python3 out_to_paraview_3d.py data/heat_3d_example.txt
```

CSV files written to `csv/heat_3d_example/`

## ParaView Visualization

### 2D Visualization
```bash
# Export to CSV
python3 out_to_paraview_2d.py data/heat_2d_example.txt --force
```

CSV files written to `csv/heat_2d_example/`

Open ParaView:
- Open the `csv/heat_2d_example/heat_2d_example_0*.csv` group, select **CSV reader** and leave default settings, click apply
- Add a **TableToStructuredGrid** filter on `heat_2d_example_00*`
- On **whole extent**, set on the right column of the table the dimensions of the simulation, minus one (e.g., 499 499 0)
- On **x,y,z columns**, set x, y, z
- On representation set to **Volume** for example, and **t** for coloring and click apply

### 3D Visualization
```bash
# Export to CSV
python3 out_to_paraview_3d.py data/heat_3d_example.txt
```

CSV files written to `csv/heat_3d_example/`

Open ParaView:
- Open the `csv/heat_3d_example/heat_3d_example_0*.csv` group, select **CSV reader** and leave default settings, click apply
- Add a **TableToStructuredGrid** filter on `heat_3d_example_00*`
- On **whole extent**, set on the right column of the table the dimensions of the simulation, minus one (e.g., 79 79 79)
- On **x,y,z columns**, set x, y, z
- On representation set to **Volume** for example, and **t** for coloring and click apply
