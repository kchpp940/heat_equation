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

## Usage

The procedure is the same for all dimensions. Let's say X dimension (replace X with a number between 1 to 3). All generated outputs are organised into three managed directories: `data/` for simulation results, `plots/` for visualisations, and `csv/` for ParaView exports.

```bash
$ git clone https://github.com/fm16191/heat_equation
$ cd heat_equation
# Compile the code
$ make heat_Xd
# Execute (default output: data/output_Xd.txt, dimension-specific)
$ ./heat_Xd
# Visualise (dependency check runs first; reads from data/, writes to plots/)
$ make plot-1d DATA=data/output_Xd.txt
$ make plot-2d DATA=data/output_Xd.txt
$ make plot-3d DATA=data/output_Xd.txt
# Export ParaView CSVs (dependency check runs first; reads from data/, writes to csv/)
$ make csv-2d DATA=data/output_Xd.txt
$ make csv-3d DATA=data/output_Xd.txt
# Or check all dependencies upfront
$ make check-deps
```

### Python dependencies

Visualization scripts require the following Python packages:

| Script | Dependencies |
|--------|-------------|
| `plot_1d.py` | `numpy`, `matplotlib` |
| `plot_2d.py` | `numpy`, `plotly`, `kaleido` |
| `plot_3d.py` | `numpy`, `plotly`, `kaleido` |
| `out_to_paraview_2d.py` | `numpy` |
| `out_to_paraview_3d.py` | `numpy` |

To install all dependencies:

```bash
pip install numpy matplotlib plotly kaleido
# or
conda install numpy matplotlib plotly python-kaleido
```

**Note on Plotly + Kaleido:** Exporting static PNG images with Plotly requires Kaleido, which itself needs Chrome/Chromium to be available on the system. If you see runtime errors about image export:
1. Ensure Google Chrome or Chromium is installed
2. Try `pip install kaleido==0.2.1` (known stable version)
3. Set `KALEIDO_BINARY_PATH` environment variable to your Chrome/Chromium executable path

Run `make check-deps` to verify the full environment is ready.

## Examples

```bash
make
./heat_1d -x 100 -t 2000 -o data/data1D_100x_2000t.txt
./heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o data/data2D_gold_500xy_3000t.txt
./heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o data/data3D_gold_80xyz_5000t.txt
```

Above are three examples :
- A 100 points simulation over 2000 timesteps with output to `data/data1D_100x_2000t.txt`
- A 500 by 500 points simulation of 3000 timesteps, for a gold material (thermal diffusivity of 1.272e-4), with output each 100 timesteps to `data/data2D_gold_500xy_3000t.txt` (31 data dumps)
- A 80 by 80 by 80 points simulation of 5000 timesteps for a gold material(thermal diffusivity of 1.272e-4), with output each 100 timesteps to `data/data3D_gold_80xyz_5000t.txt` (50 data dumps)

## Visualisation
After executing one heat_equation code for the dimension X, use `make plot-Xd DATA=...` (dependencies are checked automatically before the script runs) or call the Python scripts directly.


### visualizing 1 Dimension
```bash
# Example for 1 dimension
$ make heat_1d
$ ./heat_1d -x 100 -t 2000 -o data/data1D_100x_2000t.txt
Configuration : 
    ...
Results written to data/data1D_100x_2000t.txt

$ make plot-1d DATA=data/data1D_100x_2000t.txt
# Writes to plots/heatmap_1d_data1D_100x_2000t.png
```

![images/heatmap_1d.png](images/heatmap_1d.png)

### visualizing 2 Dimensions
```bash
# Example for 2 dimensions
$ make heat_2d
$ ./heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o data/data2D_gold_500xy_3000t.txt
Configuration : 
    ...
Results written to data/data2D_gold_500xy_3000t.txt

$ make plot-2d DATA=data/data2D_gold_500xy_3000t.txt
$ open plots/frames_data2D_gold_500xy_3000t/frame_0030.png
```

![images/frames_data2D_gold_500xy_3000t.txt_frame_0030.png](images/frames_data2D_gold_500xy_3000t.txt_frame_0030.png)

Make it a gif !

```bash
$ make plot-2d DATA=data/data2D_gold_500xy_3000t.txt
...
Export heatmap frames to folder "plots/frames_data2D_gold_500xy_3000t"
Exporting animation frames complete.

# ImageMagick is required
$ cd plots/frames_data2D_gold_500xy_3000t
$ convert -delay 10 -loop 0 *.png output.gif
```

![images/data2D_gold_500xy_3000t.gif](images/data2D_gold_500xy_3000t.gif)

### visualizing 3 Dimensions

```bash
# Example for 3 dimensions
$ make heat_3d
$ ./heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o data/data3D_gold_80xyz_5000t.txt
Configuration : 
    ...
Results written to data/data3D_gold_80xyz_5000t.txt

$ make plot-3d DATA=data/data3D_gold_80xyz_5000t.txt
$ open plots/heatmap_3d_data3D_gold_80xyz_5000t.png
```

![images/heatmap_3d.png](images/heatmap_3d.png)

<!-- Make it a gif ! -->

Better visualise it with Paraview ..
> It currently uses CSV files, which isn't ideal, and it should be updated to use VTK files at some point.

```bash
$ make csv-3d DATA=data/data3D_gold_80xyz_5000t.txt
Simulation dimensions are 80 x 80 x 80
Simulation has 50 steps
80 80 80 512000 512000
...
CSV files written to "csv/csv_data3D_gold_80xyz_5000t/"

$ ls csv/csv_data3D_gold_80xyz_5000t/
csv_data3D_gold_80xyz_5000t_000.csv
...
csv_data3D_gold_80xyz_5000t_049.csv
```

Open Paraview :
- open the `csv/csv_data3D_gold_80xyz_5000t/csv_data3D_gold_80xyz_5000t_..csv` group, select **CSV reader** and leave default settings, click apply
- add a **TableToStructuredGrid** filter on `csv_data3D_gold_80xyz_5000t_00*`, 
- on **whole extent**, set on the right column of the table the dimensions of the simulation, minus one (eg. here it will be 79 79 79 on right column).
- on **x,y,z columns**, set x, y, z
- on representation set to **Volume** for example, and **t** for coloring and click apply

![images/data3D_gold_80xyz_5000t_paraview.gif](images/data3D_gold_80xyz_5000t_paraview.gif)

## Cleanup strategy & artefact lifecycle

All generated artefacts are confined to three managed directories at the
project root. This keeps the workspace tidy and makes cleanup predictable.
The cleanup targets are **conservative** — they only touch files matching
known script-generated patterns. Any user-placed or user-renamed files in
these directories are left untouched.

### Managed output directories

| Directory | Contents | Lifetime |
|-----------|----------|----------|
| `data/`   | Simulation output (`*.txt` / `*.data` from `./heat_Xd -o …`) | User-driven — expensive to regenerate, **never touched by `make clean`** |
| `plots/`  | Generated images / animations (`heatmap_*.png`, `frames_*/`) | Regenerateable from `data/` — only script-generated patterns removed by `make clean` |
| `csv/`    | ParaView CSV subdirectories from `out_to_paraview_{2d,3d}.py` | Regenerateable from `data/` — all subdirectories removed by `make clean` |
| `build/`  | Compiled binaries, `.dSYM` bundles | Build-time — removed by `make clean` |

**Rule of thumb**: everything inside `data/` is the primary deliverable and
is *not* regenerateable without re-running the simulation. Everything in
`plots/` and `csv/` can be rebuilt from `data/`, so `make clean` safely
removes only the known script-generated patterns from those directories.

### Cleanup safety model

Each target operates on a clearly-defined scope:

| Target | Scope | What gets deleted | What is PRESERVED |
|--------|-------|-------------------|-------------------|
| `make clean` | Build + known script-derived artefacts | `build/`, `heat_Xd`, `*.dSYM`, `plots/heatmap_*.png`, `plots/frames_*/`, all `csv/*/` subdirectories | **Everything in `data/`**, user-named files in `plots/` (e.g. `my_plot.png`), loose CSV files in `csv/` |
| `make clean-examples` | Only README "gold" examples (exact paths) | The 3 example data files + their plots/CSV derivatives | **Everything else** in `data/`, `plots/`, `csv/` |
| `make distclean` | Full workspace reset | **Entire** `data/`, `plots/`, `csv/`, `build/` directories | Only source files and repository assets |

### Available targets

```
make clean            # Build artefacts + known script-generated plots/CSV
                      # NEVER touches data/, never deletes user-named files

make distclean        # Deep clean: REMOVES ENTIRE data/, plots/, csv/ dirs
                      # Restores the tree to a pristine checkout state

make clean-examples   # Narrow: only README gold examples (exact paths)
                      # ALL your own files in data/, plots/, csv/ are untouched

# Individual category targets (safe to compose):
make cleanbuild       # Compiled binaries and build/ tree
make cleandata        # Only data/output.txt (default simulator output)
make cleanplots       # Known script-generated files in plots/
make cleancsv         # All subdirectories in csv/
make cleangold        # Only the README example paths (same as clean-examples)
```

### Decision guide

| Scenario | Command |
|----------|---------|
| Rebuild from source but keep all simulation data | `make clean` |
| Re-run visualisations but keep raw simulation data | `make cleanplots cleancsv` |
| Drop only the README bundled examples, keep all your runs | `make clean-examples` |
| Fresh checkout with zero generated artefacts | `make distclean` |

The set of directories and patterns covered by each target mirrors
`.gitignore`, so `make distclean` leaves `git status` clean.
