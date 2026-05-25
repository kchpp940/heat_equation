#!/bin/env python3

import sys
import os
import shutil

from heat_io import read_file, parse_2d, to_points_2d

if len(sys.argv) < 2:
    print("Export 2d output to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]

metadata, data_lines = read_file(data_file)

if not data_lines:
    print("Empty data file")
    exit(1)

first = parse_2d(data_lines[0])
nx = len(first.x_axis)
ny = len(first.y_axis)
lines = len(data_lines)

print(f"Simulation dimensions are {nx} x {ny}")
print(f"Simulation has {lines} steps")
if metadata:
    print(f"Initial field: {metadata.get('INIT_FIELD', 'unknown')}")

output_directory = f"csv_{data_file}"
if os.path.exists(output_directory):
    print(f"Folder exists already : {output_directory}")
    if input("Overwrite ? [y/N] ") == "y": shutil.rmtree(output_directory)
    else: exit(1)

os.makedirs(output_directory)

for t, line in enumerate(data_lines):
    frame = parse_2d(line)
    xs, ys, temps = to_points_2d(frame)

    output_filename = f"{output_directory}/{data_file}_{t:03d}.csv"
    with open(output_filename, "w") as fw:
        fw.write("x, y, z, t\n")
        for i in range(len(temps)):
            fw.write(f"{xs[i]}, {ys[i]}, 0, {temps[i]}\n")
            fw.write(f"{xs[i]}, {ys[i]}, 0.1, {temps[i]}\n")

print(f"CSV files written to \"{output_directory}/\"")
