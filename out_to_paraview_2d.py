#!/bin/env python3

import sys
import numpy as np
import os
import shutil
from pathlib import Path

if len(sys.argv) < 2:
    print("Export 2d output to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]
data_path = Path(data_file)
data_basename = data_path.name

output_directory = f"csv_{data_basename}"
if os.path.exists(output_directory):
    print(f"Folder exists already : {output_directory}")
    if input("Overwrite ? [y/N] ") == "y": shutil.rmtree(output_directory)
    else: exit(1)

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

    output_filename = f"{output_directory}/{data_basename}_{t:03d}.csv"
    fw = open(output_filename, "w")

    fw.write("x, y, z, t\n")

    print(SIZE_X_AXIS, SIZE_Y_AXIS, len(data), SIZE_X_AXIS * SIZE_Y_AXIS)

    for i in range(len(data)):
        fw.write(f"{int(i / SIZE_Y_AXIS)}, {i % SIZE_Y_AXIS}, 0, {data[i]}\n")
        fw.write(f"{int(i / SIZE_Y_AXIS)}, {i % SIZE_Y_AXIS}, 0.1, {data[i]}\n")

    fw.close()
fo.close()

print(f"CSV files written to \"{output_directory}/\"")
