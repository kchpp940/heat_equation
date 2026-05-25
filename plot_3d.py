import plotly.graph_objects as go
import plotly.io as pio
import numpy as np

import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from heat_io import read_simulation, physical_coords

if len(sys.argv) < 2:
    print("Export simulation x y z T to picture (if one line) or gif (if multiple lines)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]

meta, frames = read_simulation(data_file, ndim=3)
last_frame = frames[-1]
temperature_values = last_frame["data"]
L_X = float(meta.get("L_X", 1.0))
L_Y = float(meta.get("L_Y", 1.0))
L_Z = float(meta.get("L_Z", 1.0))

x_coords = physical_coords(meta, 0)
y_coords = physical_coords(meta, 1)
z_coords = physical_coords(meta, 2)

x, y, z = np.meshgrid(x_coords, y_coords, z_coords, indexing='ij')

min_temp = np.min(temperature_values)
max_temp = np.max(temperature_values)

indices = temperature_values != min_temp
x = x[indices]
y = y[indices]
z = z[indices]
temperature_values = temperature_values[indices]


def subplot(fig, t_range, opacity=None, showlegend=False):
    subset_indices = (temperature_values >= t_range[0] * max_temp) & (temperature_values <= t_range[1] * max_temp)
    subset = temperature_values[subset_indices]

    if len(subset) == 0:
        return

    if not opacity:
        opacity = np.mean(subset)**2 / max_temp**2 * 0.8
        print(opacity)

    fig.add_trace(
        go.Scatter3d(
            x=x[subset_indices].flatten(),
            y=y[subset_indices].flatten(),
            z=z[subset_indices].flatten(),
            mode="markers",
            marker=dict(
                size=5,
                color=subset.flatten(),
                colorscale="plasma",
                colorbar=dict(title="Temperature") if showlegend else None,
            ),
            opacity=opacity,
            showlegend=showlegend,
            hovertext=[f"Temperature: {temp:.2f}" for temp in subset.flatten()],
        ))


fig = go.Figure()
subplot(fig, (0.00, 1.0), opacity=0.07, showlegend=True)

t_ranges = [(0.3, 0.9), (0.9, 1.0)]
for t_range in t_ranges:
    subplot(fig, t_range)

frame = 0
fig.update_layout(
    showlegend=False,
    scene=dict(
        xaxis_title=f"x (L={L_X})",
        yaxis_title=f"y (L={L_Y})",
        zaxis_title=f"z (L={L_Z})",
    ),
    width=1000,
    height=1000,
    title=f"Heat Equation 3D - timestep {frame}" if frame else f"Heat Equation 3D",
)

output_filename = f"heatmap_3d.png"
pio.write_image(fig, output_filename, format="png")
print(f"Heatmap 3D saved at \"{output_filename}\"")

fig.show()