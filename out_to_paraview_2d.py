#!/bin/env python3

import numpy as np

import heat_io


def main():
    description = "Export 2d output to CSV files that Paraview can read"
    data_file = heat_io.parse_args(description)

    output_directory = heat_io.get_output_directory(data_file, "csv")
    heat_io.create_output_directory(output_directory)

    size_x, size_y, _ = heat_io.read_frame(data_file, 0, dim=2)
    num_frames = heat_io.count_frames(data_file)
    print(f"Simulation dimensions are {size_x} x {size_y}")
    print(f"Simulation has {num_frames} steps")

    x_coords, y_coords = heat_io.generate_flat_coordinates_2d(size_x, size_y)

    for t, frame_data in heat_io.iterate_frames(data_file, dim=2):
        _, _, data = frame_data
        data_flat = data.flatten()

        output_filename = heat_io.get_paraview_csv_filename(output_directory, data_file, t)

        with open(output_filename, "w") as fw:
            fw.write("x, y, z, t\n")

            print(size_x, size_y, len(data_flat), size_x * size_y)

            for i in range(len(data_flat)):
                fw.write(f"{x_coords[i]}, {y_coords[i]}, 0, {data_flat[i]}\n")
                fw.write(f"{x_coords[i]}, {y_coords[i]}, 0.1, {data_flat[i]}\n")

    print(f"CSV files written to \"{output_directory}/\"")


if __name__ == "__main__":
    main()
