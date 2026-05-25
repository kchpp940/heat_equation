import sys
import numpy as np


META_LINE_PREFIX = "#META"


def _parse_meta_line(line):
    meta = {}
    line = line.strip()
    if not line.startswith(META_LINE_PREFIX):
        return meta
    content = line[len(META_LINE_PREFIX):].strip()
    tokens = content.split()
    for token in tokens:
        if "=" in token:
            key, val = token.split("=", 1)
            try:
                if "." in val or "e" in val.lower():
                    meta[key] = float(val)
                else:
                    meta[key] = int(val)
            except ValueError:
                meta[key] = val
    return meta


def _infer_ndim_from_meta(meta):
    if "L_Z" in meta or "NB_Z" in meta:
        return 3
    if "L_Y" in meta or "NB_Y" in meta:
        return 2
    if "L_X" in meta or "NB_X" in meta:
        return 1
    return None


def read_simulation(data_file, ndim=None):
    meta = {}
    frames = []

    with open(data_file, "r") as f:
        all_lines = f.readlines()

    data_start_idx = 0
    for i, line in enumerate(all_lines):
        stripped = line.strip()
        if stripped.startswith(META_LINE_PREFIX):
            meta.update(_parse_meta_line(stripped))
            data_start_idx = i + 1
        elif stripped:
            break

    if ndim is None:
        ndim = _infer_ndim_from_meta(meta)

    for line in all_lines[data_start_idx:]:
        line = line.strip()
        if not line:
            continue
        parts = list(map(float, line.split()))
        if not parts:
            continue

        dims = []
        data_offset = 0

        if ndim == 3:
            dims = [int(parts[0]), int(parts[1]), int(parts[2])]
            data_offset = 3
            meta.setdefault("NB_X", dims[0])
            meta.setdefault("NB_Y", dims[1])
            meta.setdefault("NB_Z", dims[2])
            meta.setdefault("L_X", 1.0)
            meta.setdefault("L_Y", 1.0)
            meta.setdefault("L_Z", 1.0)
        elif ndim == 2:
            dims = [int(parts[0]), int(parts[1])]
            data_offset = 2
            meta.setdefault("NB_Y", dims[0])
            meta.setdefault("NB_X", dims[1])
            meta.setdefault("L_X", 1.0)
            meta.setdefault("L_Y", 1.0)
        elif ndim == 1:
            n = len(parts)
            dims = [n]
            data_offset = 0
            meta.setdefault("NB_X", dims[0])
            meta.setdefault("L_X", 1.0)
        else:
            print(f"Warning: cannot determine dimensionality for frame, skipping line", file=sys.stderr)
            continue

        data = np.array(parts[data_offset:])
        if len(dims) == 3:
            data = data.reshape((dims[0], dims[1], dims[2]))
        elif len(dims) == 2:
            data = data.reshape((dims[0], dims[1]))

        frames.append({"dims": dims, "data": data})

    return meta, frames


def physical_coords(meta, dim_idx):
    if dim_idx == 0:
        n = int(meta.get("NB_X", 1))
        L = float(meta.get("L_X", 1.0))
    elif dim_idx == 1:
        n = int(meta.get("NB_Y", 1))
        L = float(meta.get("L_Y", 1.0))
    elif dim_idx == 2:
        n = int(meta.get("NB_Z", 1))
        L = float(meta.get("L_Z", 1.0))
    else:
        raise ValueError(f"Invalid dim_idx: {dim_idx}")
    dx = L / n
    return np.linspace(dx / 2, L - dx / 2, n)


def cell_size(meta, dim_idx):
    if dim_idx == 0:
        return float(meta.get("L_X", 1.0)) / int(meta.get("NB_X", 1))
    elif dim_idx == 1:
        return float(meta.get("L_Y", 1.0)) / int(meta.get("NB_Y", 1))
    elif dim_idx == 2:
        return float(meta.get("L_Z", 1.0)) / int(meta.get("NB_Z", 1))
    else:
        raise ValueError(f"Invalid dim_idx: {dim_idx}")
