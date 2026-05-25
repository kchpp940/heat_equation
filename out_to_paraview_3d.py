#!/bin/env python3

import sys
import os
import shutil

from heat_io import count_lines, iter_frames, parse_3d, to_points_3d

if len(sys.argv) < 2:
    print("Export 3d output to CSV files that Paraview can read")
    print(f"Usage: {sys.argv[0]} <file.data>")
    sys.exit(1)

data_file = sys.argv[1]

output_directory = f"csv_{data_file}"
if os.path.exists(output_directory):
    print(f"Folder exists already: {output_directory}")
    if input("Overwrite ? [y/N] ") == "y":
        shutil.rmtree(output_directory)
    else:
        sys.exit(1)

os.makedirs(output_directory)

num_lines = count_lines(data_file)
print(f"Simulation has {num_lines} steps")

for frame_idx, line in iter_frames(data_file):
    frame = parse_3d(line)
    xs, ys, zs, temps = to_points_3d(frame)

    output_filename = f"{output_directory}/{data_file}_{frame_idx:03d}.csv"
    with open(output_filename, "w") as fw:
        fw.write("x, y, z, t\n")
        for xi, yi, zi, val in zip(xs, ys, zs, temps):
            fw.write(f"{int(xi)}, {int(yi)}, {int(zi)}, {val}\n")

print(f"CSV files written to \"{output_directory}/\"")
