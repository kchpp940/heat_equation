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

![Example](images/example.gif)

## Build System

The project uses a Makefile with three build modes:

| Mode | Optimization | Debug Info | Output Directory |
|------|-------------|------------|------------------|
| `debug` | `-O0` | `-g3 -DDEBUG` | `build/debug/` |
| `release` (default) | `-O3 -march=native` | `-g` | `build/release/` |
| `sanitize` | `-O1` | `-g3 -DDEBUG` | `build/sanitize/` |

### Output Directories

| Directory | Content |
|-----------|---------|
| `build/` | Compiled binaries organized by mode |
| `data/` | Solver output data files |
| `plots/` | Generated plots and animation frames |
| `csv/` | CSV files for ParaView visualization |

## Usage

All targets respect the `MODE` variable and automatically use the corresponding build directory.

### Build

```bash
# Build all targets in release mode (default)
make

# Build in debug mode
make MODE=debug

# Build in sanitize mode (AddressSanitizer + UBSanitizer)
make MODE=sanitize

# Build a single target
make heat_1d
make MODE=debug heat_2d
```

### Run Examples

Predefined example targets with parameters from the original README:

```bash
# 1D example: 100 points, 2000 timesteps
make example-1d

# 2D example: 500x500, 3000 timesteps, gold material, output every 100 steps
make example-2d

# 3D example: 80x80x80, 5000 timesteps, gold material, output every 100 steps
make example-3d
```

### Custom Runs

Use `ARGS` to pass custom parameters to the solver:

```bash
make run-1d ARGS="-x 100 -t 2000 -o data/my_1d_run.txt"
make run-2d ARGS="-x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o data/my_2d_run.txt"
make run-3d ARGS="-x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o data/my_3d_run.txt"
```

### Plot

Use `DATA` to specify the input file. Output names are derived from the input filename:

```bash
# Plot 1D data → plots/heatmap_1d_data1D_100x_2000t.png
make plot-1d DATA=data/data1D_100x_2000t.txt

# Plot 2D data → plots/heatmap_2d_data2D_gold_500xy_3000t.png or plots/frames_data2D_gold_500xy_3000t/
make plot-2d DATA=data/data2D_gold_500xy_3000t.txt

# Plot 3D data → plots/heatmap_3d_data3D_gold_80xyz_5000t.png
make plot-3d DATA=data/data3D_gold_80xyz_5000t.txt
```

### ParaView / CSV Export

Convert output data to CSV format for ParaView:

```bash
# 2D → csv/data2D_gold_500xy_3000t/
make csv-2d DATA=data/data2D_gold_500xy_3000t.txt

# 3D → csv/data3D_gold_80xyz_5000t/
make csv-3d DATA=data/data3D_gold_80xyz_5000t.txt
```

### Clean

```bash
# Clean build artifacts for current mode
make clean

# Clean all build artifacts
make clean-all

# Clean data, plots, and CSV outputs
make clean-data
```

### Help

```bash
make help
```

## Complete Workflow Example

```bash
# Build and run 1D example
make example-1d

# Plot the results
make plot-1d DATA=data/data1D_100x_2000t.txt

# Build and run 2D example in debug mode
make MODE=debug example-2d

# Convert 2D output to ParaView CSV
make csv-2d DATA=data/data2D_gold_500xy_3000t.txt

# Build and run 3D example
make example-3d

# Plot 3D results
make plot-3d DATA=data/data3D_gold_80xyz_5000t.txt

# Convert 3D output to ParaView CSV
make csv-3d DATA=data/data3D_gold_80xyz_5000t.txt
```

## Visualisation

### Visualizing 1 Dimension

```bash
make example-1d
make plot-1d DATA=data/data1D_100x_2000t.txt
```

![images/heatmap_1d.png](images/heatmap_1d.png)

### Visualizing 2 Dimensions

```bash
make example-2d
make plot-2d DATA=data/data2D_gold_500xy_3000t.txt
```

For multi-frame output, frames are saved to `plots/frames_data2D_gold_500xy_3000t/`.

![images/frames_data2D_gold_500xy_3000t.txt_frame_0030.png](images/frames_data2D_gold_500xy_3000t.txt_frame_0030.png)

Make it a gif!

```bash
# ImageMagick is required
cd plots/frames_data2D_gold_500xy_3000t
convert -delay 10 -loop 0 *.png output.gif
```

![images/data2D_gold_500xy_3000t.gif](images/data2D_gold_500xy_3000t.gif)

### Visualizing 3 Dimensions

```bash
make example-3d
make plot-3d DATA=data/data3D_gold_80xyz_5000t.txt
```

![images/heatmap_3d.png](images/heatmap_3d.png)

Better visualise it with ParaView:

> It currently uses CSV files, which isn't ideal, and it should be updated to use VTK files at some point.

```bash
make csv-3d DATA=data/data3D_gold_80xyz_5000t.txt
```

Open ParaView:
- open the `csv/data3D_gold_80xyz_5000t/data3D_gold_80xyz_5000t_..csv` group, select **CSV reader** and leave default settings, click apply
- add a **TableToStructuredGrid** filter on `data3D_gold_80xyz_5000t_00*`,
- on **whole extent**, set on the right column of the table the dimensions of the simulation, minus one (eg. here it will be 79 79 79 on right column).
- on **x,y,z columns**, set x, y, z
- on representation set to **Volume** for example, and **t** for coloring and click apply

![images/data3D_gold_80xyz_5000t_paraview.gif](images/data3D_gold_80xyz_5000t_paraview.gif)
