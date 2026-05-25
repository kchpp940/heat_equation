import numpy as np
import plotly.graph_objects as go
from plotly.subplots import make_subplots
import plotly.io as pio

import shutil

import sys
import os

from heat_io import read_file, parse_2d, to_heatmap_z, build_title

if len(sys.argv) < 2:
    print("Export simulation x y T to picture (if one line) or gif (if multiple lines)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]
metadata, data_lines = read_file(data_file)

num_lines = len(data_lines)
print(f"Number of data lines: {num_lines}")

if num_lines == 0:
    print("Empty file")
    exit(1)


def export_frame(line, output_filename, frame=None, min_t=None, max_t=None):
    frame_data = parse_2d(line)
    z = to_heatmap_z(frame_data)

    fig = make_subplots(rows=1, cols=1, specs=[[{'type': 'heatmap'}]])

    heatmap = go.Heatmap(z=z, colorscale='plasma', zmin=min_t, zmax=max_t)
    fig.add_trace(heatmap, row=1, col=1)

    fig.update_layout(
        xaxis_title="x (dx)",
        yaxis_title="y (dy)",
        width=1200,
        height=1200,
        title=build_title(metadata, 2, frame),
    )

    pio.write_image(fig, output_filename, format='png')


if num_lines == 1:
    print("Export heatmap")
    out_filename = "heatmap_2d.png"
    export_frame(data_lines[0], out_filename)
    print(f"Heatmap exported as \"{out_filename}\"")

else:
    output_directory = f"frames_{data_file}"
    if os.path.exists(output_directory):
        print(f"Folder exists already : {output_directory}")
        if input("Overwrite ? [y/N] ") == "y": shutil.rmtree(output_directory)
        else: exit(1)

    os.makedirs(output_directory)

    print(f"Export heatmap frames to folder \"{output_directory}\"")

    min_t = None
    max_t = None
    for frame, line in enumerate(data_lines):
        if frame == 0:
            first = parse_2d(line)
            min_t = first.values.min()
            max_t = first.values.max() * 1.05

        print(f"Export frame {frame: 4d}/{num_lines}", end='\r')
        frame_filename = os.path.join(output_directory, f'frame_{frame:04d}.png')
        export_frame(line, frame_filename, frame=frame, min_t=min_t, max_t=max_t)

    print("Exporting animation frames complete.")
