#!/bin/env python3

import sys
import numpy as np
import os
import shutil

from heat_io import read_heat_data, parse_frame, generate_output_dir_name, generate_paraview_coords

# Get data file
if len(sys.argv) < 2:
    print("Export 3d output to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]
base_name = os.path.basename(data_file)

print("Reading data file ...", end="\r")
metadata, data_lines, has_metadata = read_heat_data(data_file, expected_dims=3)
num_lines = len(data_lines)
print(f"Number of data frames : {num_lines}")
print(f"Format: {'new (with metadata)' if has_metadata else 'legacy (compatible)'}")

SIZE_X_AXIS = metadata.get('nb_x', 0)
SIZE_Y_AXIS = metadata.get('nb_y', 0)
SIZE_Z_AXIS = metadata.get('nb_z', 0)
print(f"Simulation dimensions are {SIZE_X_AXIS} x {SIZE_Y_AXIS} x {SIZE_Z_AXIS}")
print(f"Simulation has {num_lines} steps")

# Create folder
output_directory = generate_output_dir_name(base_name, metadata, "csv")
if os.path.exists(output_directory):
    print(f"Folder exists already : {output_directory}")
    if input("Overwrite ? [y/N] ") == "y": shutil.rmtree(output_directory)
    else: exit(1)

os.makedirs(output_directory)

# Create CSV files
for t, line in enumerate(data_lines):
    data, _, _, _ = parse_frame(line, metadata)
    data_flat = data.flatten()

    output_filename = f"{output_directory}/{base_name}_{t:03d}.csv"
    fw = open(output_filename, "w")

    fw.write("x, y, z, t\n")

    print(SIZE_X_AXIS, SIZE_Y_AXIS, SIZE_Z_AXIS, len(data_flat), SIZE_X_AXIS * SIZE_Y_AXIS * SIZE_Z_AXIS)

    for i in range(len(data_flat)):
        x, y, z = generate_paraview_coords(i, metadata)
        fw.write(f"{x}, {y}, {z}, {data_flat[i]}\n")

    fw.close()

print(f"CSV files written to \"{output_directory}/\"")
