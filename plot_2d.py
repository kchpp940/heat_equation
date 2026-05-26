import numpy as np
import plotly.graph_objects as go
from plotly.subplots import make_subplots
import plotly.io as pio

import heat_io


def export_frame(data: np.ndarray, output_filename: str, frame: str = None,
                 min_t: float = None, max_t: float = None):
    fig = make_subplots(rows=1, cols=1, specs=[[{'type': 'heatmap'}]])

    heatmap = go.Heatmap(z=data, colorscale='plasma', zmin=min_t, zmax=max_t)
    fig.add_trace(heatmap, row=1, col=1)

    fig.update_layout(
        xaxis_title="x (dx)",
        yaxis_title="y (dy)",
        width=1200,
        height=1200,
        title=f"Heat Equation 2D - timestep {frame}" if frame else f"Heat Equation 2D",
    )

    pio.write_image(fig, output_filename, format='png')


def main():
    description = "Export simulation x y T to picture (if one line) or gif (if multiple lines)"
    data_file = heat_io.parse_args(description)

    num_lines = heat_io.count_frames(data_file)
    print("Number of lines :", num_lines)

    if num_lines == 0:
        print("Empty file")
        exit(1)

    elif num_lines == 1:
        print("Export heatmap")
        out_filename = heat_io.get_heatmap_output_filename(dim=2)

        _, _, data = heat_io.read_frame(data_file, 0, dim=2)
        export_frame(data, out_filename)

        print(f"Heatmap exported as \"{out_filename}\"")

    else:
        output_directory = heat_io.get_output_directory(data_file, "frames")
        heat_io.create_output_directory(output_directory)

        print(f"Export heatmap frames to folder \"{output_directory}\"")

        min_t = None
        max_t = None

        for frame_idx, frame_data in heat_io.iterate_frames(data_file, dim=2):
            _, _, data = frame_data

            if frame_idx == 0:
                min_t = data.min()
                max_t = data.max() * 1.05

            print(f"Export frame {frame_idx: 4d}/{num_lines}", end='\r')
            frame_filename = heat_io.get_frame_filename(output_directory, frame_idx)
            export_frame(data, frame_filename, frame=frame_idx, min_t=min_t, max_t=max_t)

        print("\nExporting animation frames complete.")


if __name__ == "__main__":
    main()
