import numpy as np
import plotly.graph_objects as go
from plotly.subplots import make_subplots
import plotly.io as pio

import shutil

import sys
import os
from tempfile import mkdtemp

from heat_io import read_heat_data, parse_frame, generate_title, generate_output_dir_name

# Get data file
if len(sys.argv) < 2:
    print("Export simulation x y T to picture (if one line) or gif (if multiple lines)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]
base_name = os.path.basename(data_file)

print("Reading data file ...", end="\r")
metadata, data_lines, has_metadata = read_heat_data(data_file, expected_dims=2)
num_lines = len(data_lines)
print(f"Number of data frames : {num_lines}")
print(f"Format: {'new (with metadata)' if has_metadata else 'legacy (compatible)'}")

dx = metadata.get('dx', 1.0)
dy = metadata.get('dy', 1.0)


def export_frame(line: str, output_filename: str, frame: str = None, min_t: float = None, max_t: float = None):
    data, SIZE_X_AXIS, SIZE_Y_AXIS = parse_frame(line, metadata)

    fig = make_subplots(rows=1, cols=1, specs=[[{'type': 'heatmap'}]])

    heatmap = go.Heatmap(z=data, colorscale='plasma', zmin=min_t, zmax=max_t)
    fig.add_trace(heatmap, row=1, col=1)

    fig.update_layout(
        xaxis_title=f"x (dx={dx:.6f})",
        yaxis_title=f"y (dy={dy:.6f})",
        width=1200,
        height=1200,
        title=generate_title(metadata, frame=frame),
    )

    pio.write_image(fig, output_filename, format='png')


if num_lines == 0:
    print("Empty file")
    exit(1)

# Export one frame
elif num_lines == 1:
    print("Export heatmap")
    out_filename = "heatmap_2d.png"

    export_frame(data_lines[0], out_filename)

    print(f"Heatmap exported as \"{out_filename}\"")

# Export multiple frames (gif)
else:

    output_directory = generate_output_dir_name(base_name, metadata, "frames")
    if os.path.exists(output_directory):
        print(f"Folder exists already : {output_directory}")
        if input("Overwrite ? [y/N] ") == "y": shutil.rmtree(output_directory)
        else: exit(1)

    os.makedirs(output_directory)

    print(f"Export heatmap frames to folder \"{output_directory}\"")

    for frame, line in enumerate(data_lines):
        if frame == 0:
            data, _, _ = parse_frame(line, metadata)
            min_t = data.min()
            max_t = data.max() * 1.05

        print(f"Export frame {frame: 4d}/{num_lines}", end='\r')
        frame_filename = os.path.join(output_directory, f'frame_{frame:04d}.png')
        export_frame(line, frame_filename, frame=frame, min_t=min_t, max_t=max_t)

    print("Exporting animation frames complete.")
