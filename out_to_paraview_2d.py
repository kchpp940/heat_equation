#!/bin/env python3

import sys
import numpy as np
import os
import shutil

CSV_DIR = "csv"

if len(sys.argv) < 2:
    print("Export 2d output to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data> [--force]")
    exit(1)

force_overwrite = "--force" in sys.argv
data_file = sys.argv[1]
base_name = os.path.splitext(os.path.basename(data_file))[0]

output_directory = os.path.join(CSV_DIR, base_name)
if os.path.exists(output_directory):
    print(f"Folder exists already : {output_directory}")
    if force_overwrite or input("Overwrite ? [y/N] ") == "y":
        shutil.rmtree(output_directory)
    else:
        exit(1)

os.makedirs(output_directory)

fo = open(data_file, "r")
line = fo.readline()
SIZE_X_AXIS, SIZE_Y_AXIS = map(int, line.split()[:2])
lines = sum(1 for line in fo) + 1
print(f"Simulation dimensions are {SIZE_X_AXIS} x {SIZE_Y_AXIS}")
print(f"Simulation has {lines} steps")
fo.close()
fo = open(data_file, "r")


for t, line in enumerate(fo.readlines()):
    data = np.array(list(map(float, line.split()[2:])))

    output_filename = f"{output_directory}/{base_name}_{t:03d}.csv"
    fw = open(output_filename, "w")

    fw.write("x, y, z, t\n")

    for i in range(len(data)):
        fw.write(f"{int(i / SIZE_Y_AXIS)}, {i % SIZE_Y_AXIS}, 0, {data[i]}\n")
        fw.write(f"{int(i / SIZE_Y_AXIS)}, {i % SIZE_Y_AXIS}, 0.1, {data[i]}\n")

    fw.close()
fo.close()

print(f"CSV files written to \"{output_directory}/\"")
