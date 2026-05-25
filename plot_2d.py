import numpy as np
import plotly.graph_objects as go
from plotly.subplots import make_subplots
import plotly.io as pio

import shutil

import sys
import os
from tempfile import mkdtemp

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from heat_io import read_simulation, physical_coords

if len(sys.argv) < 2:
    print("Export simulation x y T to picture (if one line) or gif (if multiple lines)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]

meta, frames = read_simulation(data_file, ndim=2)
L_X = float(meta.get("L_X", 1.0))
L_Y = float(meta.get("L_Y", 1.0))
x_coords = physical_coords(meta, 0)
y_coords = physical_coords(meta, 1)


def export_frame(data, output_filename: str, frame: str = None, min_t: float = None, max_t: float = None):
    fig = make_subplots(rows=1, cols=1, specs=[[{'type': 'heatmap'}]])

    heatmap = go.Heatmap(
        z=data,
        x=x_coords,
        y=y_coords,
        colorscale='plasma',
        zmin=min_t,
        zmax=max_t,
        colorbar=dict(title="Temperature")
    )
    fig.add_trace(heatmap, row=1, col=1)

    fig.update_layout(
        xaxis_title=f"x (physical, L={L_X})",
        yaxis_title=f"y (physical, L={L_Y})",
        width=1200,
        height=1200,
        title=f"Heat Equation 2D - timestep {frame}" if frame else f"Heat Equation 2D",
    )

    pio.write_image(fig, output_filename, format='png')


num_lines = len(frames)
print("Number of lines :", num_lines)

if num_lines == 0:
    print("Empty file")
    exit(1)

elif num_lines == 1:
    print("Export heatmap")
    out_filename = "heatmap_2d.png"
    export_frame(frames[0]["data"], out_filename)
    print(f"Heatmap exported as \"{out_filename}\"")

else:
    output_directory = f"frames_{data_file}"
    if os.path.exists(output_directory):
        print(f"Folder exists already : {output_directory}")
        if input("Overwrite ? [y/N] ") == "y":
            shutil.rmtree(output_directory)
        else:
            exit(1)

    os.makedirs(output_directory)
    print(f"Export heatmap frames to folder \"{output_directory}\"")

    for frame_idx, frame_data in enumerate(frames):
        if frame_idx == 0:
            data = frame_data["data"]
            min_t = data.min()
            max_t = data.max() * 1.05

        print(f"Export frame {frame_idx: 4d}/{num_lines}", end='\r')
        frame_filename = os.path.join(output_directory, f'frame_{frame_idx:04d}.png')
        export_frame(frame_data["data"], frame_filename, frame=frame_idx, min_t=min_t, max_t=max_t)

    print("Exporting animation frames complete.")