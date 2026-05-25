import plotly.graph_objects as go
import plotly.io as pio
import numpy as np

import sys

from heat_io import read_file, parse_3d, build_title

if len(sys.argv) < 2:
    print("Export simulation x y z T to picture (if one line) or gif (if multiple lines)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]
metadata, data_lines = read_file(data_file)

if not data_lines:
    print("Empty data file")
    exit(1)

line = data_lines[-1]

frame = parse_3d(line)
temperature_values = frame.values

nx = len(frame.x_axis)
ny = len(frame.y_axis)
nz = len(frame.z_axis)

x, y, z = np.meshgrid(range(nx), range(ny), range(nz), indexing='ij')

min_temp = np.min(temperature_values)
max_temp = np.max(temperature_values)
temp_diff = max_temp - min_temp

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

frame_idx = len(data_lines) - 1

fig.update_layout(
    showlegend=False,
    width=1000,
    height=1000,
    title=build_title(metadata, 3, frame_idx),
)

output_filename = "heatmap_3d.png"
pio.write_image(fig, output_filename, format="png")
print(f"Heatmap 3D saved at \"{output_filename}\"")

fig.show()
