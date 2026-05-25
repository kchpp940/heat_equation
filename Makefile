CCX=g++
CXXFLAGS=-g3 -Wall -Wextra
OPTIFLAGS=-O3 -g3 -march=native -mtune=native

HEADERS=init_field.h

all: heat_1d heat_2d heat_3d

heat_1d: heat_equation_1d.cxx $(HEADERS)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_1d.cxx -o $@

heat_2d: heat_equation_2d.cxx $(HEADERS)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_2d.cxx -o $@

heat_3d: heat_equation_3d.cxx $(HEADERS)
	$(CCX) $(CXXFLAGS) $(OPTIFLAGS) heat_equation_3d.cxx -o $@

clean:
	rm -f heat_1d heat_2d heat_3d

.PHONY: all clean
