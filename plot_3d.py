import plotly.graph_objects as go
import plotly.io as pio
import numpy as np
import sys

from heat_io import iter_frames, parse_3d, to_points_3d

if len(sys.argv) < 2:
    print("Export 3D simulation to picture")
    print(f"Usage: {sys.argv[0]} <file.data>")
    sys.exit(1)

data_file = sys.argv[1]

# Read the last frame
last_line = None
for _, line in iter_frames(data_file):
    last_line = line
if last_line is None:
    print("Empty file")
    sys.exit(1)

frame = parse_3d(last_line)

# Obtain flat (xs, ys, zs, temps) in canonical C-order (z fastest).
xs, ys, zs, temps = to_points_3d(frame)

# Filter out the lowest temperature points so the plot is legible.
min_temp = float(temps.min())
max_temp = float(temps.max())

mask = temps != min_temp
x_pts = xs[mask]
y_pts = ys[mask]
z_pts = zs[mask]
t_pts = temps[mask]


def add_trace(fig: go.Figure, t_range: tuple[float, float],
              opacity: float = None, showlegend: bool = False):
    subset_mask = (t_pts >= t_range[0] * max_temp) & (t_pts <= t_range[1] * max_temp)
    subset = t_pts[subset_mask]
    if subset.size == 0:
        return

    if opacity is None:
        opacity = float(np.mean(subset) ** 2 / max_temp ** 2 * 0.8)
        print(opacity)

    fig.add_trace(
        go.Scatter3d(
            x=x_pts[subset_mask],
            y=y_pts[subset_mask],
            z=z_pts[subset_mask],
            mode="markers",
            marker=dict(
                size=5,
                color=subset,
                colorscale="plasma",
                colorbar=dict(title="Temperature") if showlegend else None,
            ),
            opacity=opacity,
            showlegend=showlegend,
            hovertext=[f"Temperature: {temp:.2f}" for temp in subset],
        )
    )


fig = go.Figure()
add_trace(fig, (0.00, 1.0), opacity=0.07, showlegend=True)

for t_range in [(0.3, 0.9), (0.9, 1.0)]:
    add_trace(fig, t_range)

frame_idx = 0
fig.update_layout(
    showlegend=False,
    width=1000,
    height=1000,
    title=f"Heat Equation 3D - timestep {frame_idx}" if frame_idx else "Heat Equation 3D",
)

output_filename = "heatmap_3d.png"
pio.write_image(fig, output_filename, format="png")
print(f"Heatmap 3D saved at \"{output_filename}\"")

fig.show()
