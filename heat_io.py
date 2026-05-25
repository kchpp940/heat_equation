"""
Shared I/O for heat-equation solver output files.

Solver output format (one line per written time step):
    2D: X Y v1 v2 v3 ...         # header "X Y" followed by X*Y values
    3D: X Y Z v1 v2 v3 ...       # header "X Y Z" followed by X*Y*Z values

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


def _split_header_and_data(line: str, ndim: int) -> Tuple[List[int], List[float]]:
    tokens = line.split()
    if len(tokens) < ndim:
        raise ValueError(f"Line has fewer than {ndim} header tokens")
    header = [int(t) for t in tokens[:ndim]]
    data = [float(t) for t in tokens[ndim:]]
    return header, data


def parse_2d(line: str) -> Frame2D:
    """Parse a 2D output line into (x_axis, y_axis, values)."""
    (nx, ny), data = _split_header_and_data(line, 2)
    flat = np.asarray(data, dtype=float)
    expected = nx * ny
    if flat.size != expected:
        raise ValueError(
            f"Header declares {nx}*{ny}={expected} values but line has {flat.size}"
        )
    values = flat.reshape((nx, ny), order="C")
    return Frame2D(
        x_axis=np.arange(nx),
        y_axis=np.arange(ny),
        values=values,
    )


def parse_3d(line: str) -> Frame3D:
    """Parse a 3D output line into (x_axis, y_axis, z_axis, values)."""
    (nx, ny, nz), data = _split_header_and_data(line, 3)
    flat = np.asarray(data, dtype=float)
    expected = nx * ny * nz
    if flat.size != expected:
        raise ValueError(
            f"Header declares {nx}*{ny}*{nz}={expected} values "
            f"but line has {flat.size}"
        )
    values = flat.reshape((nx, ny, nz), order="C")
    return Frame3D(
        x_axis=np.arange(nx),
        y_axis=np.arange(ny),
        z_axis=np.arange(nz),
        values=values,
    )


def iter_frames(path: str) -> Iterator[Tuple[int, str]]:
    """Yield ``(frame_index, raw_line)`` for every non-empty line in *path*.

    Callers are responsible for passing each *line* to :func:`parse_2d` or
    :func:`parse_3d`.
    """
    with open(path, "r") as fh:
        for idx, line in enumerate(fh):
            line = line.strip()
            if not line:
                continue
            yield idx, line


def count_lines(path: str) -> int:
    with open(path, "r") as fh:
        return sum(1 for line in fh if line.strip())


# ---------------------------------------------------------------------------
# Consumer helpers: emit data in the exact layout expected by each downstream
# library, so callers never do their own transpose / ravel / index math.
# ---------------------------------------------------------------------------


def to_heatmap_z(frame: Frame2D) -> np.ndarray:
    """Return the z-array expected by ``plotly.graph_objects.Heatmap``.

    Plotly treats ``z[row=y, col=x]``.  Our canonical layout is
    ``values[x, y]``, so this helper transposes once.
    """
    return frame.values.T


def to_points_2d(frame: Frame2D) -> Tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Return flat (xs, ys, temps) aligned with the on-disk C-order (y fastest).

    Suitable for Paraview CSV export where each row is ``x, y, z, t``.
    """
    xg, yg = np.meshgrid(frame.x_axis, frame.y_axis, indexing="ij")
    return xg.ravel(), yg.ravel(), frame.values.ravel()


def to_points_3d(frame: Frame3D) -> Tuple[np.ndarray, np.ndarray, np.ndarray, np.ndarray]:
    """Return flat (xs, ys, zs, temps) aligned with the on-disk C-order (z fastest).

    Suitable for Paraview CSV export where each row is ``x, y, z, t``.
    """
    xg, yg, zg = np.meshgrid(frame.x_axis, frame.y_axis, frame.z_axis,
                              indexing="ij")
    return xg.ravel(), yg.ravel(), zg.ravel(), frame.values.ravel()
