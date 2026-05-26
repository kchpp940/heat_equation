CCX=g++
CXXFLAGS=-g3 -Wall -Wextra
OPTIFLAGS=-O3 -g3 -march=native -mtune=native

PYTHON=python3
SHELL=/bin/bash

all: heat_1d heat_2d heat_3d

heat_1d:
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_1d.cxx -o $@

heat_2d:
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_2d.cxx -o $@

heat_3d:
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_3d.cxx -o $@

clean:
	rm -f heat_1d heat_2d heat_3d

# ── Output directory layout ───────────────────────────────────────────────────

DATA_DIR  = data
PLOTS_DIR = plots
CSV_DIR   = csv

DATA1D  = $(DATA_DIR)/data1D_100x_2000t.txt
DATA2D  = $(DATA_DIR)/data2D_gold_500xy_3000t.txt
DATA3D  = $(DATA_DIR)/data3D_gold_80xyz_5000t.txt
PLOT1D  = $(PLOTS_DIR)/heatmap_1d.png
PLOT2D  = $(PLOTS_DIR)/heatmap_2d.png
PLOT3D  = $(PLOTS_DIR)/heatmap_3d.png
FRAMES2D_SRC = frames_$(notdir $(DATA2D))
CSV2D_SRC    = csv_$(notdir $(DATA2D))
CSV3D_SRC    = csv_$(notdir $(DATA3D))
FRAMES2D_DST = $(PLOTS_DIR)/$(FRAMES2D_SRC)
CSV2D_DST    = $(CSV_DIR)/$(notdir $(CSV2D_SRC))
CSV3D_DST    = $(CSV_DIR)/$(notdir $(CSV3D_SRC))

DIRS = $(DATA_DIR) $(PLOTS_DIR) $(CSV_DIR)

# ── Primitive targets (reusable, used by selfcheck) ──────────────────────────

.PHONY: check-deps check-format check-sources check-build check-smoke \
        data-1d data-2d data-3d data-all \
        plot-1d plot-2d plot-3d plot-all \
        csv-2d csv-3d csv-all \
        check-dirs check-readme \
        selfcheck selfcheck-full clean-check

$(DIRS):
	@mkdir -p $@

check-deps:
	@echo "=== [check-deps] Tools and Python packages ==="
	@$(PYTHON) check_deps.py || { echo "FAIL: check_deps.py found missing dependencies"; exit 1; }

check-format:
	@echo "=== [check-format] Source formatting ==="
	@ok=true; \
	for f in heat_equation_1d.cxx heat_equation_2d.cxx heat_equation_3d.cxx; do \
		if command -v clang-format >/dev/null 2>&1; then \
			d=$$(clang-format -style="{BasedOnStyle: Google, ColumnLimit: 100}" $$f 2>/dev/null | diff -u $$f - 2>/dev/null | grep "^[+-]" | grep -v "^[+-][+-][+-]" | head -10); \
			[ -n "$$d" ] && { echo "WARN: clang-format diff in $$f:"; echo "$$d"; }; \
		fi; \
		t=$$(grep -n "$$(printf '\t')" $$f 2>/dev/null | head -3); \
		[ -n "$$t" ] && { echo "FAIL: Tab in $$f:"; echo "$$t"; ok=false; }; \
	done; \
	for f in plot_1d.py plot_2d.py plot_3d.py out_to_paraview_2d.py out_to_paraview_3d.py; do \
		$(PYTHON) -m py_compile $$f 2>&1 || { echo "FAIL: Syntax error in $$f"; ok=false; }; \
	done; \
	[ "$$ok" = true ] || { echo "FAIL: Source formatting check failed"; exit 1; }
	@echo "PASS: Source formatting OK"

check-sources:
	@echo "=== [check-sources] Source files ==="
	@for f in check_deps.py \
		heat_equation_1d.cxx heat_equation_2d.cxx heat_equation_3d.cxx \
		plot_1d.py plot_2d.py plot_3d.py \
		out_to_paraview_2d.py out_to_paraview_3d.py; do \
		[ -f $$f ] || { echo "FAIL: Missing: $$f"; exit 1; }; \
	done
	@echo "PASS: All source files present"

check-build: | $(DIRS)
	@echo "=== [check-build] Building executables ==="
	@$(MAKE) -s clean
	@for t in heat_1d heat_2d heat_3d; do \
		echo "  Building $$t ..."; \
		$(MAKE) -s $$t 2>&1 || { echo "FAIL: Build failed: $$t"; exit 1; }; \
	done
	@echo "PASS: All executables built"

check-smoke:
	@echo "=== [check-smoke] Smoke tests ==="
	@echo "  heat_1d ..." && \
	./heat_1d -x 20 -t 50 -o .smoke_1d.txt >/dev/null 2>&1 || { echo "FAIL: heat_1d smoke test failed"; exit 1; }; \
	[ -s .smoke_1d.txt ] || { echo "FAIL: heat_1d smoke output missing"; exit 1; }; \
	rm -f .smoke_1d.txt
	@echo "  heat_2d ..." && \
	./heat_2d -x 20 -y 20 -t 50 -o .smoke_2d.txt >/dev/null 2>&1 || { echo "FAIL: heat_2d smoke test failed"; exit 1; }; \
	[ -s .smoke_2d.txt ] || { echo "FAIL: heat_2d smoke output missing"; exit 1; }; \
	rm -f .smoke_2d.txt
	@echo "  heat_3d ..." && \
	./heat_3d -x 10 -y 10 -z 10 -t 10 -o .smoke_3d.txt >/dev/null 2>&1 || { echo "FAIL: heat_3d smoke test failed"; exit 1; }; \
	[ -s .smoke_3d.txt ] || { echo "FAIL: heat_3d smoke output missing"; exit 1; }; \
	rm -f .smoke_3d.txt
	@echo "PASS: All smoke tests passed"

# ── Data generation targets ───────────────────────────────────────────────────

data-1d: | $(DATA_DIR)
	@./heat_1d -x 100 -t 2000 -o $(DATA1D) >/dev/null 2>&1 \
		|| { echo "FAIL: 1D data generation failed"; exit 1; }
	@[ -s $(DATA1D) ] || { echo "FAIL: $(DATA1D) missing/empty"; exit 1; }

data-2d: | $(DATA_DIR)
	@./heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o $(DATA2D) >/dev/null 2>&1 \
		|| { echo "FAIL: 2D data generation failed"; exit 1; }
	@[ -s $(DATA2D) ] || { echo "FAIL: $(DATA2D) missing/empty"; exit 1; }

data-3d: | $(DATA_DIR)
	@./heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o $(DATA3D) >/dev/null 2>&1 \
		|| { echo "FAIL: 3D data generation failed"; exit 1; }
	@[ -s $(DATA3D) ] || { echo "FAIL: $(DATA3D) missing/empty"; exit 1; }

data-all: data-1d data-2d data-3d
	@echo "PASS: All example data generated"

# ── Plot targets ─────────────────────────────────────────────────────────────

plot-1d: data-1d | $(PLOTS_DIR)
	@cd $(DATA_DIR) && $(PYTHON) ../plot_1d.py $(notdir $(DATA1D)) >/dev/null 2>&1 \
		|| { echo "FAIL: plot_1d.py failed on $(DATA1D)"; exit 1; }
	@mv -f $(DATA_DIR)/heatmap_1d.png $(PLOT1D)
	@[ -s $(PLOT1D) ] || { echo "FAIL: $(PLOT1D) missing"; exit 1; }

plot-2d: data-2d | $(PLOTS_DIR)
	@cd $(DATA_DIR) && echo y | $(PYTHON) ../plot_2d.py $(notdir $(DATA2D)) >/dev/null 2>&1 \
		|| { echo "FAIL: plot_2d.py failed on $(DATA2D)"; exit 1; }
	@[ -d $(DATA_DIR)/$(FRAMES2D_SRC) ] || { echo "FAIL: $(FRAMES2D_SRC) not created"; exit 1; }
	@ls $(DATA_DIR)/$(FRAMES2D_SRC)/frame_*.png >/dev/null 2>&1 \
		|| { echo "FAIL: No frame PNGs in $(FRAMES2D_SRC)"; exit 1; }
	@mv -f $(DATA_DIR)/$(FRAMES2D_SRC) $(FRAMES2D_DST)
	@if [ -f $(DATA_DIR)/heatmap_2d.png ]; then mv -f $(DATA_DIR)/heatmap_2d.png $(PLOT2D); fi

plot-3d: data-3d | $(PLOTS_DIR)
	@cd $(DATA_DIR) && $(PYTHON) ../plot_3d.py $(notdir $(DATA3D)) >/dev/null 2>&1 \
		|| { echo "FAIL: plot_3d.py failed on $(DATA3D)"; exit 1; }
	@mv -f $(DATA_DIR)/heatmap_3d.png $(PLOT3D)
	@[ -s $(PLOT3D) ] || { echo "FAIL: $(PLOT3D) missing"; exit 1; }

plot-all: plot-1d plot-2d plot-3d
	@echo "PASS: All plots generated in $(PLOTS_DIR)/"

# ── CSV export targets ───────────────────────────────────────────────────────

csv-2d: data-2d | $(CSV_DIR)
	@cd $(DATA_DIR) && echo y | $(PYTHON) ../out_to_paraview_2d.py $(notdir $(DATA2D)) >/dev/null 2>&1 \
		|| { echo "FAIL: out_to_paraview_2d.py failed on $(DATA2D)"; exit 1; }
	@[ -d $(DATA_DIR)/$(CSV2D_SRC) ] || { echo "FAIL: $(CSV2D_SRC) not created"; exit 1; }
	@ls $(DATA_DIR)/$(CSV2D_SRC)/*.csv >/dev/null 2>&1 \
		|| { echo "FAIL: No CSV files in $(CSV2D_SRC)"; exit 1; }
	@mv -f $(DATA_DIR)/$(CSV2D_SRC) $(CSV2D_DST)

csv-3d: data-3d | $(CSV_DIR)
	@cd $(DATA_DIR) && echo y | $(PYTHON) ../out_to_paraview_3d.py $(notdir $(DATA3D)) >/dev/null 2>&1 \
		|| { echo "FAIL: out_to_paraview_3d.py failed on $(DATA3D)"; exit 1; }
	@[ -d $(DATA_DIR)/$(CSV3D_SRC) ] || { echo "FAIL: $(CSV3D_SRC) not created"; exit 1; }
	@ls $(DATA_DIR)/$(CSV3D_SRC)/*.csv >/dev/null 2>&1 \
		|| { echo "FAIL: No CSV files in $(CSV3D_SRC)"; exit 1; }
	@mv -f $(DATA_DIR)/$(CSV3D_SRC) $(CSV3D_DST)

csv-all: csv-2d csv-3d
	@echo "PASS: All CSV files generated in $(CSV_DIR)/"

# ── Directory naming consistency ─────────────────────────────────────────────

check-dirs: plot-all csv-all
	@echo "=== [check-dirs] Output directory naming ==="
	@case "$(notdir $(FRAMES2D_DST))" in frames_*) ;; *) \
		echo "FAIL: 2D frames dir must start with 'frames_': $(FRAMES2D_DST)"; exit 1;; esac
	@case "$(notdir $(CSV2D_DST))" in csv_*) ;; *) \
		echo "FAIL: 2D CSV dir must start with 'csv_': $(CSV2D_DST)"; exit 1;; esac
	@case "$(notdir $(CSV3D_DST))" in csv_*) ;; *) \
		echo "FAIL: 3D CSV dir must start with 'csv_': $(CSV3D_DST)"; exit 1;; esac
	@echo "PASS: Directory naming conventions OK"

# ── README consistency ────────────────────────────────────────────────────────

check-readme:
	@echo "=== [check-readme] README consistency ==="
	@missing=0; \
	for cmd in "heat_1d -x 100 -t 2000 -o" \
		"heat_2d -x 500 -y 500 -t 3000 -d 1.272e-4 -w 100 -o" \
		"heat_3d -x 80 -y 80 -z 80 -t 5000 -d 1.272e-4 -w 100 -o" \
		"plot_1d.py" "plot_2d.py" "plot_3d.py" \
		"out_to_paraview_2d.py" "out_to_paraview_3d.py"; do \
		grep -q "$$cmd" README.md 2>/dev/null || { \
			echo "WARN: README.md may be out of sync - missing: $$cmd"; \
			missing=1; \
		}; \
	done; \
	[ $$missing -eq 0 ] && echo "PASS: README commands consistent" \
		|| echo "WARN: Some commands not found in README.md"

# ── Self-check entry points ───────────────────────────────────────────────────

selfcheck: check-deps check-format check-sources check-build check-smoke
	@echo ""
	@echo "=========================================="
	@echo "SELF-CHECK (lightweight) PASSED"
	@echo "=========================================="
	@echo "For full pipeline: make selfcheck-full"

selfcheck-full: selfcheck plot-all csv-all check-dirs check-readme
	@echo ""
	@echo "=========================================="
	@echo "SELF-CHECK (full) ALL PASSED"
	@echo "=========================================="

# ── Clean ─────────────────────────────────────────────────────────────────────

clean-check:
	rm -rf $(DATA_DIR) $(PLOTS_DIR) $(CSV_DIR) .smoke_*.txt
	@echo "PASS: Cleaned check artifacts"