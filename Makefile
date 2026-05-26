CCX=g++
CXXFLAGS=-g3 -Wall -Wextra
OPTIFLAGS=-O3 -g3 -march=native -mtune=native

BUILD_DIR=build
DATA_DIR=data
PLOTS_DIR=plots
CSV_DIR=csv

TARGETS=heat_1d heat_2d heat_3d
BUILD_TARGETS=$(addprefix $(BUILD_DIR)/,$(TARGETS))

.PHONY: all build clean clean-all dirs
.PHONY: heat_1d heat_2d heat_3d
.PHONY: run-1d run-2d run-3d
.PHONY: plot-1d plot-2d plot-3d
.PHONY: paraview-2d paraview-3d
.PHONY: example-1d example-2d example-3d

all: dirs $(BUILD_TARGETS)

dirs:
	@mkdir -p $(BUILD_DIR) $(DATA_DIR) $(PLOTS_DIR) $(CSV_DIR)

build: all

heat_1d: $(BUILD_DIR)/heat_1d
heat_2d: $(BUILD_DIR)/heat_2d
heat_3d: $(BUILD_DIR)/heat_3d

$(BUILD_DIR)/heat_1d: heat_equation_1d.cxx | dirs
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) $< -o $@

$(BUILD_DIR)/heat_2d: heat_equation_2d.cxx | dirs
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) $< -o $@

$(BUILD_DIR)/heat_3d: heat_equation_3d.cxx | dirs
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) $< -o $@

run-1d: $(BUILD_DIR)/heat_1d
	$(BUILD_DIR)/heat_1d -o $(DATA_DIR)/heat_1d.txt

run-2d: $(BUILD_DIR)/heat_2d
	$(BUILD_DIR)/heat_2d -o $(DATA_DIR)/heat_2d.txt

run-3d: $(BUILD_DIR)/heat_3d
	$(BUILD_DIR)/heat_3d -o $(DATA_DIR)/heat_3d.txt

plot-1d: run-1d
	python3 plot_1d.py $(DATA_DIR)/heat_1d.txt

plot-2d: run-2d
	python3 plot_2d.py $(DATA_DIR)/heat_2d.txt --force

plot-3d: run-3d
	python3 plot_3d.py $(DATA_DIR)/heat_3d.txt

paraview-2d: run-2d
	python3 out_to_paraview_2d.py $(DATA_DIR)/heat_2d.txt --force

paraview-3d: run-3d
	python3 out_to_paraview_3d.py $(DATA_DIR)/heat_3d.txt --force

example-1d: $(BUILD_DIR)/heat_1d
	$(BUILD_DIR)/heat_1d -x 100 -t 2000 -o $(DATA_DIR)/heat_1d_example.txt
	python3 plot_1d.py $(DATA_DIR)/heat_1d_example.txt

example-2d: $(BUILD_DIR)/heat_2d
	$(BUILD_DIR)/heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o $(DATA_DIR)/heat_2d_example.txt
	python3 plot_2d.py $(DATA_DIR)/heat_2d_example.txt --force

example-3d: $(BUILD_DIR)/heat_3d
	$(BUILD_DIR)/heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o $(DATA_DIR)/heat_3d_example.txt
	python3 plot_3d.py $(DATA_DIR)/heat_3d_example.txt

clean:
	rm -rf $(BUILD_DIR)

clean-all: clean
	rm -rf $(DATA_DIR) $(PLOTS_DIR) $(CSV_DIR)
	rm -rf frames_* csv_*
