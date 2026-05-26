CCX=g++
CXXFLAGS=-g3 -Wall -Wextra
OPTIFLAGS=-O3 -g3 -march=native -mtune=native

PYTHON3=python3

BUILD_DIR=build/release
BINARIES=heat_1d heat_2d heat_3d
BUILD_BINS=$(addprefix $(BUILD_DIR)/,$(BINARIES))

DATA_DIR  = data
PLOTS_DIR = plots
CSV_DIR   = csv

.PHONY: all clean distclean cleandata cleancsv cleanplots cleanbuild \
        cleangold builddir check-deps plot-1d plot-2d plot-3d \
        csv-2d csv-3d clean-examples $(BINARIES)

all: heat_1d heat_2d heat_3d

heat_1d:
	@mkdir -p $(DATA_DIR)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_1d.cxx -o $@

heat_2d:
	@mkdir -p $(DATA_DIR)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_2d.cxx -o $@

heat_3d:
	@mkdir -p $(DATA_DIR)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_3d.cxx -o $@

builddir:
	@mkdir -p $(BUILD_DIR)

# --- Dependency checking ---
#
# `check-deps` verifies every Python package required by any
# visualisation / export script.  Individual `plot-*` / `csv-*` targets
# also call `check_deps` on their specific script before running it,
# so a missing dependency is reported with a clear install hint instead
# of surfacing as a raw ImportError half-way through execution.

check-deps:
	@$(PYTHON3) -m check_deps --all

# --- Visualisation / export targets ---
#
# Each target:
#   1. Runs `python3 -m check_deps <script>` to verify the script's
#      specific dependencies (includes a plotly+kaleido runtime export
#      smoke-test so Chrome-less environments fail fast).
#   2. Invokes the script with $(DATA).
#
# Usage:
#   make plot-1d DATA=data/data1D_100x_2000t.txt
#   make plot-2d DATA=data/data2D_gold_500xy_3000t.txt
#   make plot-3d DATA=data/data3D_gold_80xyz_5000t.txt
#   make csv-2d  DATA=data/data2D_gold_500xy_3000t.txt
#   make csv-3d  DATA=data/data3D_gold_80xyz_5000t.txt

plot-1d:
	@$(PYTHON3) -m check_deps plot_1d.py
	@$(PYTHON3) plot_1d.py $(DATA)

plot-2d:
	@$(PYTHON3) -m check_deps plot_2d.py
	@$(PYTHON3) plot_2d.py $(DATA)

plot-3d:
	@$(PYTHON3) -m check_deps plot_3d.py
	@$(PYTHON3) plot_3d.py $(DATA)

csv-2d:
	@$(PYTHON3) -m check_deps out_to_paraview_2d.py
	@$(PYTHON3) out_to_paraview_2d.py $(DATA)

csv-3d:
	@$(PYTHON3) -m check_deps out_to_paraview_3d.py
	@$(PYTHON3) out_to_paraview_3d.py $(DATA)

# --- Granular cleanup targets ---
#
# Generated artefacts live in three managed directories:
#   data/   — simulation output (primary, expensive to regenerate)
#   plots/  — images / animations (regenerateable from data/)
#   csv/    — ParaView CSV dumps (regenerateable from data/)
#
# All cleanup targets are conservative: they only touch files matching
# known script-generated patterns.  Any user-placed or user-renamed
# files in these directories are left untouched.  Use distclean to
# wipe the managed directories entirely.

cleanbuild:
	@rm -rf build
	@rm -f $(BINARIES)
	@rm -rf *.dSYM

# Remove KNOWN script-generated files inside data/ (default filenames
# from the simulators).  Preserves anything the user explicitly named.
cleandata:
	@if [ -d '$(DATA_DIR)' ]; then \
		find '$(DATA_DIR)' -maxdepth 1 -name "output_*.txt" -type f -delete; \
	fi

# Remove KNOWN script-generated files inside plots/ that match the
# naming conventions used by plot_1d.py, plot_2d.py and plot_3d.py.
# User-named files (e.g. "my_custom_plot.png") are NOT touched.
cleanplots:
	@if [ -d '$(PLOTS_DIR)' ]; then \
		find '$(PLOTS_DIR)' -maxdepth 1 -name "heatmap_*.png" -type f -delete; \
		find '$(PLOTS_DIR)' -maxdepth 1 -type d -name "frames_*" -exec rm -rf {} +; \
	fi

# Remove KNOWN script-generated subdirectories inside csv/ that match
# the naming convention used by out_to_paraview_{2d,3d}.py (csv_*).
# User-named subdirectories or loose CSV files are NOT touched.
cleancsv:
	@if [ -d '$(CSV_DIR)' ]; then \
		find '$(CSV_DIR)' -maxdepth 1 -type d -name "csv_*" -exec rm -rf {} +; \
	fi

# Known "gold" / example outputs from the README (exact paths only).
# The narrowest possible cleanup — touches nothing else.
cleangold:
	@rm -f \
		$(DATA_DIR)/data1D_100x_2000t.txt \
		$(DATA_DIR)/data2D_gold_500xy_3000t.txt \
		$(DATA_DIR)/data3D_gold_80xyz_5000t.txt \
		$(PLOTS_DIR)/heatmap_1d_data1D_100x_2000t.png \
		$(PLOTS_DIR)/heatmap_2d_data2D_gold_500xy_3000t.png \
		$(PLOTS_DIR)/heatmap_3d_data3D_gold_80xyz_5000t.png
	@rm -rf $(PLOTS_DIR)/frames_data2D_gold_500xy_3000t
	@rm -rf $(CSV_DIR)/csv_data2D_gold_500xy_3000t
	@rm -rf $(CSV_DIR)/csv_data3D_gold_80xyz_5000t

# --- Composite cleanup entry points ---

# "Regular" clean: build artefacts + ALL script-generated derived artefacts
# (plots/*, csv/*) that follow known naming patterns.  Preserves user-named
# files in every managed directory, and NEVER touches data/.
clean: cleanbuild cleanplots cleancsv
	@echo "Cleaned build artefacts and known script-generated plots/CSV files."
	@echo "User-named files in plots/ and csv/ are preserved."
	@echo "User simulation data ($(DATA_DIR)/) is always preserved by 'make clean'."
	@echo "Run 'make distclean' to remove ALL managed directories."

# "Deep" clean: returns the tree to a pristine checkout.  Removes the
# entire data/, plots/ and csv/ directories — use deliberately.
distclean: cleanbuild
	@rm -rf '$(DATA_DIR)' '$(PLOTS_DIR)' '$(CSV_DIR)'
	@echo "Distclean complete: data/, plots/ and csv/ directories removed."
	@echo "Workspace restored to a clean state."

# Narrow example cleanup: removes ONLY the README "gold" examples by
# exact path.  Touches nothing else — your own runs in data/, plots/,
# csv/ are 100 % preserved.
clean-examples: cleangold
	@echo "README example artefacts removed; all user files are untouched."