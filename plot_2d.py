import plotly.graph_objects as go
import plotly.io as pio
from plotly.subplots import make_subplots

import shutil
import sys
import os

from heat_io import Frame2D, count_lines, iter_frames, parse_2d, to_heatmap_z

if len(sys.argv) < 2:
    print("Export simulation x y T to picture (if one line) or gif (if multiple lines)")
    print(f"Usage: {sys.argv[0]} <file.data>")
    sys.exit(1)

data_file = sys.argv[1]


def export_frame(frame: Frame2D, output_filename: str,
                 frame_idx: int = None, min_t: float = None, max_t: float = None):
    fig = make_subplots(rows=1, cols=1, specs=[[{"type": "heatmap"}]])

    heatmap = go.Heatmap(
        z=to_heatmap_z(frame),
        x=frame.x_axis,
        y=frame.y_axis,
        colorscale="plasma",
        zmin=min_t,
        zmax=max_t,
    )
    fig.add_trace(heatmap, row=1, col=1)

    fig.update_layout(
        xaxis_title="x (dx)",
        yaxis_title="y (dy)",
        width=1200,
        height=1200,
        title=(f"Heat Equation 2D - timestep {frame_idx}"
               if frame_idx is not None else "Heat Equation 2D"),
    )

    pio.write_image(fig, output_filename, format="png")


num_lines = count_lines(data_file)
print(f"Number of lines: {num_lines}")

if num_lines == 0:
    print("Empty file")
    sys.exit(1)

# Export one frame
if num_lines == 1:
    print("Export heatmap")
    out_filename = "heatmap_2d.png"

    for _, line in iter_frames(data_file):
        frame = parse_2d(line)
        export_frame(frame, out_filename)

    print(f"Heatmap exported as \"{out_filename}\"")

# Export multiple frames
else:
    output_directory = f"frames_{data_file}"
    if os.path.exists(output_directory):
        print(f"Folder exists already: {output_directory}")
        if input("Overwrite ? [y/N] ") == "y":
            shutil.rmtree(output_directory)
        else:
            sys.exit(1)

    os.makedirs(output_directory)
    print(f"Export heatmap frames to folder \"{output_directory}\"")

    # Determine value range from the first frame so every PNG uses the same scale.
    first = True
    for frame_idx, line in iter_frames(data_file):
        frame = parse_2d(line)
        if first:
            min_t = float(frame.values.min())
            max_t = float(frame.values.max()) * 1.05
            first = False

        print(f"Export frame {frame_idx: 4d}/{num_lines}", end="\r")
        frame_filename = os.path.join(output_directory, f"frame_{frame_idx:04d}.png")
        export_frame(frame, frame_filename, frame_idx=frame_idx,
                     min_t=min_t, max_t=max_t)

    print("Exporting animation frames complete.")
