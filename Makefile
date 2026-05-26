# ============================================================
#  Build Configuration
# ============================================================
#  Usage: make [MODE=debug|release|sanitize] [TARGETS]
#  Default MODE is release
# ============================================================

# ------------------------------------------------------------
#  Toolchain Configuration
# ------------------------------------------------------------
CXX       := g++
LD        := $(CXX)

# Detect compiler type
COMPILER_IS_CLANG := $(shell $(CXX) --version 2>&1 | grep -q "clang" && echo yes || echo no)
COMPILER_IS_GCC   := $(shell $(CXX) --version 2>&1 | grep -q "gcc" && echo yes || echo no)

# ------------------------------------------------------------
#  Common Warning Flags (applies to all modes)
# ------------------------------------------------------------
WARNFLAGS := -Wall -Wextra
STD       := -std=c++17

# ------------------------------------------------------------
#  Build Mode Configuration
# ------------------------------------------------------------
#  MODE := debug | release | sanitize
# ------------------------------------------------------------
MODE ?= release

# --- Debug Mode ---
ifeq ($(MODE),debug)
  BUILD_DIR := build/debug
  OPTFLAGS  := -O0
  DBGFLAGS  := -g3 -DDEBUG
  SANFLAGS  :=
endif

# --- Release Mode ---
ifeq ($(MODE),release)
  BUILD_DIR := build/release
  OPTFLAGS  := -O3 -march=native -mtune=native
  DBGFLAGS  := -g
  SANFLAGS  :=
endif

# --- Sanitize Mode ---
ifeq ($(MODE),sanitize)
  BUILD_DIR := build/sanitize
  OPTFLAGS  := -O1 -g3
  DBGFLAGS  := -DDEBUG
  ifeq ($(COMPILER_IS_CLANG),yes)
    SANFLAGS := -fsanitize=address,undefined \
                -fno-omit-frame-pointer -fno-optimize-sibling-calls
  else
    SANFLAGS := -fsanitize=address,leak,undefined \
                -fno-omit-frame-pointer -fno-optimize-sibling-calls
  endif
endif

# ------------------------------------------------------------
#  Assembled Flags
# ------------------------------------------------------------
CXXFLAGS := $(OPTFLAGS) $(DBGFLAGS) $(SANFLAGS) $(WARNFLAGS) $(STD)
LDFLAGS  := $(SANFLAGS)

# ------------------------------------------------------------
#  Output Directories
# ------------------------------------------------------------
DATA_DIR  := data
PLOTS_DIR := plots
CSV_DIR   := csv

# ------------------------------------------------------------
#  Targets
# ------------------------------------------------------------
TARGETS := heat_1d heat_2d heat_3d

# ------------------------------------------------------------
#  Source Files
# ------------------------------------------------------------
heat_1d_SRC := heat_equation_1d.cxx
heat_2d_SRC := heat_equation_2d.cxx
heat_3d_SRC := heat_equation_3d.cxx

# ============================================================
#  Build Rules
# ============================================================

.PHONY: all clean clean-all clean-data help $(TARGETS) \
        run-1d run-2d run-3d \
        example-1d example-2d example-3d \
        plot-1d plot-2d plot-3d \
        paraview-2d paraview-3d \
        csv-2d csv-3d

all: $(TARGETS)

$(TARGETS):
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $($@_SRC) -o $(BUILD_DIR)/$@ $(LDFLAGS)

# ------------------------------------------------------------
#  Clean Rules
# ------------------------------------------------------------
clean:
	@rm -rf $(BUILD_DIR)

clean-all:
	@rm -rf build/

clean-data:
	@rm -rf $(DATA_DIR) $(PLOTS_DIR) $(CSV_DIR)

# ============================================================
#  Workflow Targets
# ============================================================
#  All targets respect MODE and use $(BUILD_DIR)/heat_*
#
#  Output directories:
#    DATA_DIR  - solver output files (default: data/)
#    PLOTS_DIR - plot output files (default: plots/)
#    CSV_DIR   - ParaView CSV output files (default: csv/)
#
#  Parameters:
#    ARGS  - Extra arguments passed to the solver
#    DATA  - Data file for plot/paraview targets
# ============================================================

PYTHON ?= python3

# ------------------------------------------------------------
#  Run Targets - execute the solver from $(BUILD_DIR)
# ------------------------------------------------------------
run-1d: heat_1d
	@mkdir -p $(DATA_DIR)
	@echo "Running 1D heat equation solver ($(MODE) mode)..."
	$(BUILD_DIR)/heat_1d $(ARGS)

run-2d: heat_2d
	@mkdir -p $(DATA_DIR)
	@echo "Running 2D heat equation solver ($(MODE) mode)..."
	$(BUILD_DIR)/heat_2d $(ARGS)

run-3d: heat_3d
	@mkdir -p $(DATA_DIR)
	@echo "Running 3D heat equation solver ($(MODE) mode)..."
	$(BUILD_DIR)/heat_3d $(ARGS)

# ------------------------------------------------------------
#  Example Targets - run with example parameters from README
# ------------------------------------------------------------
example-1d: heat_1d
	@mkdir -p $(DATA_DIR)
	@echo "Running 1D example: 100x2000 timesteps ($(MODE) mode)..."
	$(BUILD_DIR)/heat_1d -x 100 -t 2000 -o $(DATA_DIR)/data1D_100x_2000t.txt

example-2d: heat_2d
	@mkdir -p $(DATA_DIR)
	@echo "Running 2D example: 500x500x3000 timesteps, gold material ($(MODE) mode)..."
	$(BUILD_DIR)/heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o $(DATA_DIR)/data2D_gold_500xy_3000t.txt

example-3d: heat_3d
	@mkdir -p $(DATA_DIR)
	@echo "Running 3D example: 80x80x80x5000 timesteps, gold material ($(MODE) mode)..."
	$(BUILD_DIR)/heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o $(DATA_DIR)/data3D_gold_80xyz_5000t.txt

# ------------------------------------------------------------
#  Plot Targets - call Python plotting scripts
# ------------------------------------------------------------
plot-1d:
	@if [ -z "$(DATA)" ]; then \
		echo "Usage: make plot-1d DATA=<data_file>"; \
		exit 1; \
	fi
	@mkdir -p $(PLOTS_DIR)
	@echo "Plotting 1D data from $(DATA)..."
	$(PYTHON) plot_1d.py $(DATA) $(PLOTS_DIR)

plot-2d:
	@if [ -z "$(DATA)" ]; then \
		echo "Usage: make plot-2d DATA=<data_file>"; \
		exit 1; \
	fi
	@mkdir -p $(PLOTS_DIR)
	@echo "Plotting 2D data from $(DATA)..."
	$(PYTHON) plot_2d.py $(DATA) $(PLOTS_DIR)

plot-3d:
	@if [ -z "$(DATA)" ]; then \
		echo "Usage: make plot-3d DATA=<data_file>"; \
		exit 1; \
	fi
	@mkdir -p $(PLOTS_DIR)
	@echo "Plotting 3D data from $(DATA)..."
	$(PYTHON) plot_3d.py $(DATA) $(PLOTS_DIR)

# ------------------------------------------------------------
#  ParaView / CSV Targets - convert output to CSV for ParaView
# ------------------------------------------------------------
paraview-2d:
	@if [ -z "$(DATA)" ]; then \
		echo "Usage: make paraview-2d DATA=<data_file>"; \
		exit 1; \
	fi
	@mkdir -p $(CSV_DIR)
	@echo "Converting 2D data from $(DATA) to ParaView CSV..."
	$(PYTHON) out_to_paraview_2d.py $(DATA) $(CSV_DIR)

paraview-3d:
	@if [ -z "$(DATA)" ]; then \
		echo "Usage: make paraview-3d DATA=<data_file>"; \
		exit 1; \
	fi
	@mkdir -p $(CSV_DIR)
	@echo "Converting 3D data from $(DATA) to ParaView CSV..."
	$(PYTHON) out_to_paraview_3d.py $(DATA) $(CSV_DIR)

csv-2d: paraview-2d
csv-3d: paraview-3d

# ------------------------------------------------------------
#  Help
# ------------------------------------------------------------
help:
	@echo "Heat Equation Solver Build System"
	@echo "================================="
	@echo ""
	@echo "Usage:"
	@echo "  make [MODE=<mode>] [TARGET] [ARGS=...] [DATA=...]"
	@echo ""
	@echo "Output Directories:"
	@echo "  DATA_DIR=$(DATA_DIR)    - solver output files"
	@echo "  PLOTS_DIR=$(PLOTS_DIR)  - plot output files"
	@echo "  CSV_DIR=$(CSV_DIR)      - ParaView CSV output files"
	@echo ""
	@echo "Build Modes:"
	@echo "  MODE=debug      - Debug build with no optimization and full debug info"
	@echo "  MODE=release    - Release build with maximum optimization (default)"
	@echo "  MODE=sanitize   - Build with AddressSanitizer and UBSanitizer"
	@echo ""
	@echo "Build Targets:"
	@echo "  all             - Build all targets (default)"
	@echo "  heat_1d         - Build 1D heat equation solver"
	@echo "  heat_2d         - Build 2D heat equation solver"
	@echo "  heat_3d         - Build 3D heat equation solver"
	@echo ""
	@echo "Run Targets (use ARGS to pass solver options):"
	@echo "  run-1d          - Run 1D solver: make run-1d ARGS=\"-x 100 -t 2000 -o $(DATA_DIR)/file.txt\""
	@echo "  run-2d          - Run 2D solver: make run-2d ARGS=\"-x 500 -y 500 -t 3000 -o $(DATA_DIR)/file.txt\""
	@echo "  run-3d          - Run 3D solver: make run-3d ARGS=\"-x 80 -y 80 -z 80 -t 5000 -o $(DATA_DIR)/file.txt\""
	@echo ""
	@echo "Example Targets (predefined parameters from README):"
	@echo "  example-1d      - Run 1D example: 100x2000 timesteps -> $(DATA_DIR)/data1D_100x_2000t.txt"
	@echo "  example-2d      - Run 2D example: 500x500x3000 gold, w=100 -> $(DATA_DIR)/data2D_gold_500xy_3000t.txt"
	@echo "  example-3d      - Run 3D example: 80x80x80x5000 gold, w=100 -> $(DATA_DIR)/data3D_gold_80xyz_5000t.txt"
	@echo ""
	@echo "Plot Targets (use DATA to specify input file):"
	@echo "  plot-1d         - Plot 1D data: make plot-1d DATA=$(DATA_DIR)/data1D_100x_2000t.txt"
	@echo "  plot-2d         - Plot 2D data: make plot-2d DATA=$(DATA_DIR)/data2D_gold_500xy_3000t.txt"
	@echo "  plot-3d         - Plot 3D data: make plot-3d DATA=$(DATA_DIR)/data3D_gold_80xyz_5000t.txt"
	@echo ""
	@echo "ParaView / CSV Targets:"
	@echo "  paraview-2d     - Convert 2D to CSV: make paraview-2d DATA=$(DATA_DIR)/file.txt"
	@echo "  paraview-3d     - Convert 3D to CSV: make paraview-3d DATA=$(DATA_DIR)/file.txt"
	@echo "  csv-2d / csv-3d - Aliases for paraview-*"
	@echo ""
	@echo "Clean Targets:"
	@echo "  clean           - Remove build artifacts for current MODE"
	@echo "  clean-all       - Remove all build artifacts"
	@echo "  clean-data      - Remove data/, plots/, csv/ directories"
	@echo "  help            - Show this help message"
