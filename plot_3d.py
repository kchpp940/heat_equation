import plotly.graph_objects as go
import plotly.io as pio
import numpy as np

import heat_io


def main():
    description = "Export simulation x y z T to picture"
    data_file = heat_io.parse_args(description)

    size_x, size_y, size_z, temperature_values = heat_io.read_last_frame(data_file, dim=3)

    x, y, z = heat_io.generate_meshgrid_3d(size_x, size_y, size_z, indexing='ij')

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
        width=1000,
        height=1000,
        title=f"Heat Equation 3D - timestep {frame}" if frame else f"Heat Equation 3D",
    )

    output_filename = heat_io.get_heatmap_output_filename(dim=3)
    pio.write_image(fig, output_filename, format="png")
    print(f"Heatmap 3D saved at \"{output_filename}\"")

    fig.show()


if __name__ == "__main__":
    main()
