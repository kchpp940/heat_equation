import numpy as np
import matplotlib.pyplot as plt

import heat_io


def main():
    data_file = heat_io.parse_args("Heat Equation 1D visualization")

    frames = heat_io.read_all_frames(data_file, dim=1)
    data = np.vstack(frames)

    x, y = heat_io.generate_meshgrid_1d_heatmap(data.shape[0], data.shape[1])

    plt.pcolormesh(x, y, data, cmap='plasma', shading='auto')
    plt.colorbar(label='Temperature', orientation='vertical')
    plt.title('Heat Equation 1D')
    plt.xlabel('x (dx)')
    plt.ylabel('t (dt)')

    out_filename = heat_io.get_heatmap_output_filename(dim=1)
    print(f"Heatmap exported as \"{out_filename}\"")
    plt.savefig(out_filename)

    plt.show()


if __name__ == "__main__":
    main()
