#!/bin/env python3

import sys
import numpy as np
import os
import shutil

# Get data file
if len(sys.argv) < 2:
    print("Export 3d utput to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]

# Create folder
output_directory = f"csv_{data_file}"
if os.path.exists(output_directory):
    print(f"Folder exists already : {output_directory}")
    if input("Overwrite ? [y/N] ") == "y": shutil.rmtree(output_directory)
    else: exit(1)

os.makedirs(output_directory)

# Get simulation dimensions
fo = open(data_file, "r")
line = fo.readline()
# Skip metadata / comment header lines
while line.startswith("#"):
    line = fo.readline()
SIZE_X_AXIS, SIZE_Y_AXIS, SIZE_Z_AXIS = map(int, line.split()[:3])
# Count only data lines (skip metadata / comment lines)
lines = 1 + sum(1 for line in fo if not line.startswith("#"))
print(f"Simulation dimensions are {SIZE_X_AXIS} x {SIZE_Y_AXIS} x {SIZE_Z_AXIS}")
print(f"Simulation has {lines} steps")
fo.close()
fo = open(data_file, "r")


# Create CSV files
t_step = 0
for line in fo.readlines():
    if line.startswith("#"):
        continue  # skip metadata / comment lines
    data = np.array(list(map(float, line.split()[3:])))

    output_filename = f"{output_directory}/{data_file}_{t_step:03d}.csv"
    t_step += 1
    fw = open(output_filename, "w")

    fw.write("x, y, z, t\n")

    print(SIZE_X_AXIS, SIZE_Y_AXIS, SIZE_Z_AXIS, len(data), SIZE_X_AXIS * SIZE_Y_AXIS * SIZE_Z_AXIS)

    for i in range(len(data)):
        fw.write(f"{int(i / SIZE_Y_AXIS / SIZE_Z_AXIS)}, {int(i / SIZE_Z_AXIS) % SIZE_Y_AXIS}, {i % SIZE_Z_AXIS}, {data[i]}\n")

    fw.close()
fo.close()

print(f"CSV files written to \"{output_directory}/\"")
