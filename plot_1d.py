import numpy as np
import plotly.graph_objects as go
import plotly.io as pio

import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from heat_io import read_simulation, physical_coords

if len(sys.argv) < 2:
    print("Export 1D simulation to picture (if one frame) or gif (if multiple frames)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]

meta, frames = read_simulation(data_file, ndim=1)
L_X = float(meta.get("L_X", 1.0))
x_coords = physical_coords(meta, 0)
num_frames = len(frames)

print(f"Number of frames: {num_frames}")
print(f"Physical length L_X = {L_X}")
print(f"Grid points NB_X = {int(meta.get('NB_X', len(x_coords)))}")

if num_frames == 0:
    print("Empty file")
    exit(1)

fig = go.Figure()

for idx, frame in enumerate(frames):
    y_data = frame["data"]
    if y_data.shape[0] == len(x_coords) + 2:
        y_data = y_data[1:-1]

    fig.add_trace(go.Scatter(
        x=x_coords,
        y=y_data,
        mode='lines',
        name=f"t={idx}" if num_frames > 1 else "Temperature",
    ))

fig.update_layout(
    xaxis_title=f"x (physical, L={L_X})",
    yaxis_title="Temperature",
    width=1000,
    height=600,
    title="Heat Equation 1D",
)

output_filename = "heatmap_1d.png"
pio.write_image(fig, output_filename, format="png")
print(f"Heatmap 1D saved at \"{output_filename}\"")

fig.show()