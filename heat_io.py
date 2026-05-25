"""
Shared I/O for heat-equation solver output files.

Solver output format:
    1D: one line per time step, each line is all x-point temperatures
        v1 v2 v3 ...              # raw values, no header
    2D: one line per time step
        X Y v1 v2 v3 ...         # header "X Y" followed by X*Y values
    3D: one line per time step
        X Y Z v1 v2 v3 ...       # header "X Y Z" followed by X*Y*Z values

Files may optionally start with metadata lines beginning with '#':
    #INIT_FIELD=gauss amplitude=100.0 width=10.0 ...

Data is always laid out in C-order (row-major): the last axis varies fastest.
    2D: x slow,  y fast          -> flat index i = x*Y + y
    3D: x slow,  y mid,  z fast  -> flat index i = x*Y*Z + y*Z + z

Every consumer (plot, paraview) must obtain its arrays through the parse
functions below.  The helper ``flat_xyz`` / ``flat_xy`` yield the coordinate
and value arrays in the same order as the on-disk layout, so callers never
have to re-derive index math.

Consumer helpers
----------------
to_heatmap_z(frame)       -> z-array for ``plotly.Heatmap`` (rows=y, cols=x)
to_points_2d(frame)       -> (xs, ys, temps) as flat arrays (Paraview CSV)
to_points_3d(frame)       -> (xs, ys, zs, temps) as flat arrays (Paraview CSV)
"""

from dataclasses import dataclass
from typing import Iterator, List, Tuple
import numpy as np


@dataclass
class Frame1D:
    """A single 1D time-step frame.

    Attributes
    ----------
    x_axis : np.ndarray
        1-D coordinate vector (indices) along the x axis.
    values : np.ndarray
        1-D array with shape ``(len(x_axis),)``.
    """
    x_axis: np.ndarray
    values: np.ndarray


@dataclass
class Frame2D:
    """A single 2D time-step frame.

    Attributes
    ----------
    x_axis, y_axis : np.ndarray
        1-D coordinate vectors (indices) along each axis.
    values : np.ndarray
        2-D array with shape ``(len(x_axis), len(y_axis))``.  ``values[x, y]``
        is the temperature at grid point ``(x_axis[x], y_axis[y])``.
    """
    x_axis: np.ndarray
    y_axis: np.ndarray
    values: np.ndarray


@dataclass
class Frame3D:
    """A single 3D time-step frame.

    Attributes
    ----------
    x_axis, y_axis, z_axis : np.ndarray
        1-D coordinate vectors (indices) along each axis.
    values : np.ndarray
        3-D array with shape ``(len(x_axis), len(y_axis), len(z_axis))``.
        ``values[x, y, z]`` is the temperature at grid point
        ``(x_axis[x], y_axis[y], z_axis[z])``.
    """
    x_axis: np.ndarray
    y_axis: np.ndarray
    z_axis: np.ndarray
    values: np.ndarray


def parse_1d(lines: List[str]) -> Tuple[np.ndarray, np.ndarray]:
    """Parse all 1D data lines into a 2D array ``(nt, nx)``.

    Returns (time_axis, values) where values has shape ``(nt, nx).
    """
    rows = []
    for line in lines:
        row = [float(v) for v in line.split()]
        rows.append(row)
    values = np.array(rows) if rows else np.empty((0, 0))
    nt = values.shape[0]
    time_axis = np.arange(nt)
    return time_axis, values


def _split_header_and_data(line: str, ndim: int) -> Tuple[List[int], List[float]]:
    """Split a data line into header tokens (int) and value tokens (float)."""
    tokens = line.split()
    if len(tokens) < ndim:
        raise ValueError(f'Line has fewer than {ndim} header tokens')
    header = [int(t) for t in tokens[:ndim]]
    data = [float(t) for t in tokens[ndim:]]
    return header, data


def parse_2d(line: str) -> Frame2D:
    """Parse a single 2D data line into a Frame2D."""
    (nx, ny), data = _split_header_and_data(line, 2)
    flat = np.asarray(data, dtype=float)
    expected = nx * ny
    if flat.size != expected:
        raise ValueError(
            f'Header declares {nx}*{ny}={expected} values but line has {flat.size}'
        )
    values = flat.reshape((nx, ny), order='C')
    return Frame2D(
        x_axis=np.arange(nx),
        y_axis=np.arange(ny),
        values=values,
    )


def parse_3d(line: str) -> Frame3D:
    """Parse a single 3D data line into a Frame3D."""
    (nx, ny, nz), data = _split_header_and_data(line, 3)
    flat = np.asarray(data, dtype=float)
    expected = nx * ny * nz
    if flat.size != expected:
        raise ValueError(
            f'Header declares {nx}*{ny}*{nz}={expected} values but line has {flat.size}'
        )
    values = flat.reshape((nx, ny, nz), order='C')
    return Frame3D(
        x_axis=np.arange(nx),
        y_axis=np.arange(ny),
        z_axis=np.arange(nz),
        values=values,
    )


def parse_metadata(line: str) -> dict:
    """Parse a metadata line starting with '#' into a dict.

    Returns empty dict if line is not metadata.
    """
    meta = {}
    if not line.startswith('#'):
        return meta
    content = line[1:].strip()
    for part in content.split():
        if '=' in part:
            key, val = part.split('=', 1)
            try:
                meta[key] = float(val)
            except ValueError:
                meta[key] = val
    return meta


def read_file(path: str) -> Tuple[dict, List[str]]:
    """Read a solver output file, separating metadata and data lines.

    Returns
    -------
    metadata : dict
        Parsed metadata from any '#'-prefixed lines.
    data_lines : list of str
        Non-empty data lines (no '#' prefix, stripped).
    """
    metadata = {}
    data_lines = []
    with open(path, 'r') as f:
        for line in f:
            line = line.strip()
            if line.startswith('#'):
                parsed = parse_metadata(line)
                if parsed:
                    metadata.update(parsed)
            elif line:
                data_lines.append(line)
    return metadata, data_lines


def iter_frames(path: str) -> Iterator[Frame2D | Frame3D]:
    """Iterate over all frames in a file, auto-detecting 2D vs 3D.

    Each non-metadata line is parsed; the first line determines 2D vs 3D.
    """
    metadata, data_lines = read_file(path)
    if not data_lines:
        return
    ndim = len(data_lines[0].split())
    if ndim >= 6:  # at least 3 header tokens + some values
        parser = parse_3d
    else:
        parser = parse_2d
    for line in data_lines:
        yield parser(line)


def count_lines(path: str) -> int:
    """Return the number of data lines (non-empty, non-metadata) in a file."""
    _, data_lines = read_file(path)
    return len(data_lines)


def to_heatmap_z(frame: Frame2D) -> np.ndarray:
    """Return z-array for ``plotly.Heatmap`` (rows=y, cols=x).

    The heatmap expects z[row=y][col=x], so we transpose the C-order
    ``values[x, y]`` array.
    """
    return frame.values.T


def to_points_2d(frame: Frame2D) -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Return (xs, ys, temps) as flat arrays for Paraview CSV export.

    C-order flat: i = x * ny + y
    """
    nx, ny = frame.values.shape
    flat = frame.values.ravel(order='C')
    xs = np.repeat(np.arange(nx), ny)
    ys = np.tile(np.arange(ny), nx)
    return xs, ys, flat


def to_points_3d(frame: Frame3D) -> Tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """Return (xs, ys, zs, temps) as flat arrays for Paraview CSV export.

    C-order flat: i = x * ny * nz + y * nz + z
    """
    nx, ny, nz = frame.values.shape
    flat = frame.values.ravel(order='C')
    xs = np.repeat(np.arange(nx), ny * nz)
    ys = np.tile(np.repeat(np.arange(ny), nz), nx)
    zs = np.tile(np.arange(nz), nx * ny)
    return xs, ys, zs, flat


def build_title(metadata: dict, dim: int, frame: int | None = None) -> str:
    """Build a plot title from metadata.

    Parameters
    ----------
    metadata : dict
        Parsed metadata dict from read_file().
    dim : int
        Dimension (1, 2, or 3).
    frame : int or None
        Frame index, if applicable.
    """
    base = f"Heat Equation {dim}D"
    if metadata:
        mode = metadata.get('INIT_FIELD', '')
        if mode:
            extra = f" — mode={mode}"
            amp = metadata.get('amplitude', '')
            if amp != '':
                extra += f", amp={amp}"
            width = metadata.get('width', '')
            if width != '':
                extra += f", width={width}"
            bg = metadata.get('background', '')
            if bg != '':
                extra += f", bg={bg}"
        else:
            extra = ""
    else:
        extra = ""

    if frame is not None:
        return f"{base} - timestep {frame}{extra}"
    return f"{base}{extra}"
