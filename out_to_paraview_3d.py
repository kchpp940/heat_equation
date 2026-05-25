#!/bin/env python3

import sys
import numpy as np
import os
import shutil

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from heat_io import read_simulation, cell_size

if len(sys.argv) < 2:
    print("Export 3d output to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]

output_directory = f"csv_{data_file}"
if os.path.exists(output_directory):
    print(f"Folder exists already : {output_directory}")
    if input("Overwrite ? [y/N] ") == "y":
        shutil.rmtree(output_directory)
    else:
        exit(1)

os.makedirs(output_directory)

meta, frames = read_simulation(data_file, ndim=3)
L_X = float(meta.get("L_X", 1.0))
L_Y = float(meta.get("L_Y", 1.0))
L_Z = float(meta.get("L_Z", 1.0))
SIZE_X_AXIS = int(meta.get("NB_X", frames[0]["dims"][0]))
SIZE_Y_AXIS = int(meta.get("NB_Y", frames[0]["dims"][1]))
SIZE_Z_AXIS = int(meta.get("NB_Z", frames[0]["dims"][2]))
dx = cell_size(meta, 0)
dy = cell_size(meta, 1)
dz = cell_size(meta, 2)
lines = len(frames)

print(f"Simulation dimensions are {SIZE_X_AXIS} x {SIZE_Y_AXIS} x {SIZE_Z_AXIS}")
print(f"Physical lengths: L_X={L_X}, L_Y={L_Y}, L_Z={L_Z}")
print(f"Simulation has {lines} steps")

for t, frame in enumerate(frames):
    data = frame["data"]

    output_filename = f"{output_directory}/{data_file}_{t:03d}.csv"
    fw = open(output_filename, "w")

    fw.write("x, y, z, t\n")

    print(SIZE_X_AXIS, SIZE_Y_AXIS, SIZE_Z_AXIS, data.size, SIZE_X_AXIS * SIZE_Y_AXIS * SIZE_Z_AXIS)

    for i in range(data.size):
        x_idx = int(i / SIZE_Y_AXIS / SIZE_Z_AXIS)
        y_idx = int(i / SIZE_Z_AXIS) % SIZE_Y_AXIS
        z_idx = i % SIZE_Z_AXIS
        x_coord = (x_idx + 0.5) * dx
        y_coord = (y_idx + 0.5) * dy
        z_coord = (z_idx + 0.5) * dz
        temp = data[x_idx, y_idx, z_idx]
        fw.write(f"{x_coord}, {y_coord}, {z_coord}, {temp}\n")

    fw.close()

print(f"CSV files written to \"{output_directory}/\"")