CCX=g++
CXXFLAGS=-g3 -Wall -Wextra
OPTIFLAGS=-O3 -g3 -march=native -mtune=native

all: heat_1d heat_2d heat_3d

heat_1d: heat_equation_1d.cxx heat_stats.h
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_1d.cxx -o $@

heat_2d: heat_equation_2d.cxx heat_stats.h
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_2d.cxx -o $@

heat_3d: heat_equation_3d.cxx heat_stats.h
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_3d.cxx -o $@

.PHONY: all
