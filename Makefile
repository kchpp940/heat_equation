CCX=g++
CXXFLAGS=-g3 -Wall -Wextra
OPTIFLAGS=-O3 -g3 -march=native -mtune=native
DBGFLAGS=-g3
SANFLAGS=-g3 -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR ?= build/release
MODE ?= release

ifeq ($(MODE), debug)
BUILD_DIR = build/debug
OPTIFLAGS = $(DBGFLAGS)
endif

ifeq ($(MODE), sanitize)
BUILD_DIR = build/sanitize
OPTIFLAGS = $(SANFLAGS)
endif

EXE_1D = $(BUILD_DIR)/heat_1d
EXE_2D = $(BUILD_DIR)/heat_2d
EXE_3D = $(BUILD_DIR)/heat_3d

.PHONY: all clean clean-all release debug sanitize

all: release

release:
	$(MAKE) build MODE=release

debug:
	$(MAKE) build MODE=debug

sanitize:
	$(MAKE) build MODE=sanitize

build: $(EXE_1D) $(EXE_2D) $(EXE_3D)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(EXE_1D): heat_equation_1d.cxx | $(BUILD_DIR)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) $< -o $@

$(EXE_2D): heat_equation_2d.cxx | $(BUILD_DIR)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) $< -o $@

$(EXE_3D): heat_equation_3d.cxx | $(BUILD_DIR)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) $< -o $@

heat_1d: $(EXE_1D)
heat_2d: $(EXE_2D)
heat_3d: $(EXE_3D)

clean:
	rm -rf $(BUILD_DIR)

clean-all:
	rm -rf build
	rm -rf data
	rm -rf plots
	rm -rf csv/*
	rm -rf *.dSYM
