import numpy as np
import os
import sys
from typing import Iterator, Tuple, List, Union

FrameData = Union[np.ndarray, Tuple[int, int, np.ndarray], Tuple[int, int, int, np.ndarray]]


def parse_args(description: str) -> str:
    if len(sys.argv) < 2:
        print(description)
        print(f"Usage: {sys.argv[0]} <file.data>")
        sys.exit(1)
    return sys.argv[1]


def get_output_directory(data_file: str, prefix: str) -> str:
    return f"{prefix}_{os.path.basename(data_file)}"


def create_output_directory(output_directory: str) -> None:
    import shutil
    if os.path.exists(output_directory):
        print(f"Folder exists already : {output_directory}")
        if input("Overwrite ? [y/N] ") == "y":
            shutil.rmtree(output_directory)
        else:
            sys.exit(1)
    os.makedirs(output_directory)


def count_frames(data_file: str) -> int:
    with open(data_file, 'r') as file:
        return sum(1 for _ in file)


def parse_2d_line(line: str) -> Tuple[int, int, np.ndarray]:
    parts = list(map(float, line.split()))
    size_x = int(parts[0])
    size_y = int(parts[1])
    data = np.array(parts[2:]).reshape((size_x, size_y))
    return size_x, size_y, data


def parse_3d_line(line: str) -> Tuple[int, int, int, np.ndarray]:
    parts = list(map(float, line.split()))
    size_x = int(parts[0])
    size_y = int(parts[1])
    size_z = int(parts[2])
    data = np.array(parts[3:]).reshape((size_x, size_y, size_z))
    return size_x, size_y, size_z, data


def parse_line(line: str, dim: int) -> FrameData:
    if dim == 1:
        return np.array(list(map(float, line.split())))
    elif dim == 2:
        return parse_2d_line(line)
    elif dim == 3:
        return parse_3d_line(line)
    else:
        raise ValueError(f"Unsupported dimension: {dim}")


def iterate_frames(data_file: str, dim: int) -> Iterator[Tuple[int, FrameData]]:
    with open(data_file, 'r') as file:
        for frame_idx, line in enumerate(file):
            yield frame_idx, parse_line(line, dim)


def read_all_frames(data_file: str, dim: int) -> List[FrameData]:
    frames = []
    with open(data_file, 'r') as file:
        for line in file:
            frames.append(parse_line(line, dim))
    return frames


def read_frame(data_file: str, frame_index: int, dim: int) -> FrameData:
    with open(data_file, 'r') as file:
        for idx, line in enumerate(file):
            if idx == frame_index:
                return parse_line(line, dim)
    raise IndexError(f"Frame index {frame_index} out of range")


def read_last_frame(data_file: str, dim: int) -> FrameData:
    with open(data_file, 'r') as file:
        lines = file.readlines()
        if not lines:
            raise ValueError("Empty file")
        return parse_line(lines[-1], dim)


def generate_coordinates_1d(num_points: int) -> np.ndarray:
    return np.arange(num_points)


def generate_coordinates_2d(size_x: int, size_y: int, indexing: str = 'xy') -> Tuple[np.ndarray, np.ndarray]:
    if indexing == 'ij':
        x, y = np.meshgrid(range(size_x), range(size_y), indexing='ij')
    else:
        x, y = np.meshgrid(range(size_y), range(size_x))
    return x, y


def generate_coordinates_3d(size_x: int, size_y: int, size_z: int, indexing: str = 'ij') -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
    return np.meshgrid(range(size_x), range(size_y), range(size_z), indexing=indexing)


def generate_flat_coordinates_2d(size_x: int, size_y: int) -> Tuple[np.ndarray, np.ndarray]:
    indices = np.arange(size_x * size_y)
    x = indices // size_y
    y = indices % size_y
    return x, y


def generate_flat_coordinates_3d(size_x: int, size_y: int, size_z: int) -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
    indices = np.arange(size_x * size_y * size_z)
    x = indices // (size_y * size_z)
    y = (indices // size_z) % size_y
    z = indices % size_z
    return x, y, z


def generate_meshgrid_1d_heatmap(num_timesteps: int, num_x_points: int) -> Tuple[np.ndarray, np.ndarray]:
    x, t = np.meshgrid(generate_coordinates_1d(num_x_points),
                       generate_coordinates_1d(num_timesteps))
    return x, t


def generate_meshgrid_2d(size_x: int, size_y: int, indexing: str = 'xy') -> Tuple[np.ndarray, np.ndarray]:
    return generate_coordinates_2d(size_x, size_y, indexing=indexing)


def generate_meshgrid_3d(size_x: int, size_y: int, size_z: int, indexing: str = 'ij') -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
    return generate_coordinates_3d(size_x, size_y, size_z, indexing=indexing)


def get_heatmap_output_filename(dim: int) -> str:
    return f"heatmap_{dim}d.png"


def get_frame_filename(output_directory: str, frame_index: int) -> str:
    return os.path.join(output_directory, f'frame_{frame_index:04d}.png')


def get_paraview_csv_filename(output_directory: str, data_file: str, frame_index: int) -> str:
    return f"{output_directory}/{data_file}_{frame_index:03d}.csv"
