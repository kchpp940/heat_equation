import numpy as np
import re
import os


METADATA_MARKER = "# HEAT_METADATA_V1"
METADATA_END = "# END_METADATA"


def _parse_metadata_line(line):
    match = re.match(r"^#\s*(\w+)\s*:\s*(.+)$", line)
    if match:
        key = match.group(1).strip()
        value = match.group(2).strip()
        return key, value
    return None, None


def _try_convert_value(value):
    try:
        if '.' in value or 'e' in value.lower():
            return float(value)
        return int(value)
    except ValueError:
        return value


def _normalize_metadata(metadata, expected_dims):
    metadata.setdefault('format_version', '?')
    metadata.setdefault('dims', expected_dims)
    metadata.setdefault('nb_x', 0)
    metadata.setdefault('nb_y', 0)
    metadata.setdefault('nb_t', 0)
    if expected_dims == 3:
        metadata.setdefault('nb_z', 0)
    metadata.setdefault('dx', 0.0)
    metadata.setdefault('dy', 0.0)
    if expected_dims == 3:
        metadata.setdefault('dz', 0.0)
    metadata.setdefault('dt', 0.0)
    metadata.setdefault('d', 0.0)

    metadata.setdefault('boundary_mode', '?')
    metadata.setdefault('bc_x', '?')
    metadata.setdefault('bc_y', '?')
    if expected_dims == 3:
        metadata.setdefault('bc_z', '?')
    metadata.setdefault('bc_ux0', '?')
    metadata.setdefault('bc_uxa', '?')
    metadata.setdefault('bc_uy0', '?')
    metadata.setdefault('bc_uya', '?')
    if expected_dims == 3:
        metadata.setdefault('bc_uz0', '?')
        metadata.setdefault('bc_uza', '?')

    metadata.setdefault('init_mode', '?')
    metadata.setdefault('init_temp', '?')
    metadata.setdefault('init_center_x', '?')
    metadata.setdefault('init_center_y', '?')
    if expected_dims == 3:
        metadata.setdefault('init_center_z', '?')
    metadata.setdefault('init_radius', '?')

    return metadata


def read_heat_data(file_path, expected_dims):
    if expected_dims not in (2, 3):
        raise ValueError(f"expected_dims must be 2 or 3, got {expected_dims}")

    metadata = {}
    data_lines = []
    has_metadata = False

    with open(file_path, 'r') as f:
        first_line = f.readline().strip()

        if first_line.startswith(METADATA_MARKER):
            has_metadata = True
            for line in f:
                line = line.strip()
                if line.startswith(METADATA_END):
                    break
                key, value = _parse_metadata_line(line)
                if key:
                    metadata[key] = _try_convert_value(value)

            dims_from_meta = metadata.get('dims')
            if dims_from_meta is not None and dims_from_meta != expected_dims:
                raise ValueError(
                    f"Metadata dims={dims_from_meta} does not match expected_dims={expected_dims}"
                )
        else:
            data_lines.append(first_line)

        for line in f:
            line = line.strip()
            if line:
                data_lines.append(line)

    if not has_metadata:
        metadata = _build_legacy_metadata(data_lines, expected_dims)

    metadata = _normalize_metadata(metadata, expected_dims)
    metadata['dims'] = expected_dims
    metadata['nb_t'] = len(data_lines)

    return metadata, data_lines, has_metadata


def _build_legacy_metadata(data_lines, expected_dims):
    metadata = {'format_version': 'legacy'}
    if not data_lines:
        return metadata

    first_tokens = data_lines[0].split()

    if expected_dims == 2:
        nb_y = int(float(first_tokens[0]))
        nb_x = int(float(first_tokens[1]))
        metadata['nb_x'] = nb_x
        metadata['nb_y'] = nb_y
        metadata['dx'] = 1.0 / (nb_x + 1)
        metadata['dy'] = 1.0 / (nb_y + 1)
        metadata['init_mode'] = '?'
        metadata['init_center_x'] = (nb_x + 1) / 2.0
        metadata['init_center_y'] = (nb_y + 1) / 2.0
        metadata['init_radius'] = min(metadata['init_center_x'], metadata['init_center_y']) / 4
        metadata['init_temp'] = '?'
        metadata['dt'] = '?'
    else:
        nb_x = int(float(first_tokens[0]))
        nb_y = int(float(first_tokens[1]))
        nb_z = int(float(first_tokens[2]))
        metadata['nb_x'] = nb_x
        metadata['nb_y'] = nb_y
        metadata['nb_z'] = nb_z
        metadata['dx'] = 1.0 / (nb_x + 1)
        metadata['dy'] = 1.0 / (nb_y + 1)
        metadata['dz'] = 1.0 / (nb_z + 1)
        metadata['init_mode'] = '?'
        metadata['init_center_x'] = (nb_x + 1) / 2.0
        metadata['init_center_y'] = (nb_y + 1) / 2.0
        metadata['init_center_z'] = (nb_z + 1) / 2.0
        metadata['init_radius'] = min(metadata['init_center_x'], metadata['init_center_y'], metadata['init_center_z']) / 1.5
        metadata['init_temp'] = '?'
        metadata['dt'] = '?'

    metadata['d'] = '?'
    metadata['boundary_mode'] = '?'
    metadata['bc_x'] = '?'
    metadata['bc_y'] = '?'
    if expected_dims == 3:
        metadata['bc_z'] = '?'
    metadata['bc_ux0'] = '?'
    metadata['bc_uxa'] = '?'
    metadata['bc_uy0'] = '?'
    metadata['bc_uya'] = '?'
    if expected_dims == 3:
        metadata['bc_uz0'] = '?'
        metadata['bc_uza'] = '?'

    return metadata


def parse_frame(line, metadata):
    dims = metadata.get('dims', 2)
    tokens = list(map(float, line.split()))

    if dims == 2:
        nb_y = int(tokens[0])
        nb_x = int(tokens[1])
        data = np.array(tokens[2:])
        data = data.reshape((nb_y, nb_x))
        return data, nb_x, nb_y
    else:
        nb_x = int(tokens[0])
        nb_y = int(tokens[1])
        nb_z = int(tokens[2])
        data = np.array(tokens[3:])
        data = data.reshape((nb_x, nb_y, nb_z))
        return data, nb_x, nb_y, nb_z


def _fmt(v):
    if v == '?':
        return '?'
    if isinstance(v, float):
        return f"{v:.3g}"
    return str(v)


def generate_title(metadata, frame=None):
    dims = metadata.get('dims', 2)
    d = metadata.get('d', '?')
    boundary_mode = metadata.get('boundary_mode', '?')
    init_mode = metadata.get('init_mode', '?')
    init_temp = metadata.get('init_temp', '?')
    init_r = metadata.get('init_radius', '?')

    title = f"Heat Equation {dims}D"
    if frame is not None:
        title += f" - timestep {frame}"

    parts = []
    parts.append(f"D={_fmt(d)}")
    parts.append(f"bc={boundary_mode}")
    if boundary_mode != '?' and boundary_mode != 'periodic':
        bc_parts = []
        ux0 = metadata.get('bc_ux0', '?')
        uxa = metadata.get('bc_uxa', '?')
        uy0 = metadata.get('bc_uy0', '?')
        uya = metadata.get('bc_uya', '?')
        if ux0 != '?' or uxa != '?':
            bc_parts.append(f"x=[{_fmt(ux0)},{_fmt(uxa)}]")
        if uy0 != '?' or uya != '?':
            bc_parts.append(f"y=[{_fmt(uy0)},{_fmt(uya)}]")
        if dims == 3:
            uz0 = metadata.get('bc_uz0', '?')
            uza = metadata.get('bc_uza', '?')
            if uz0 != '?' or uza != '?':
                bc_parts.append(f"z=[{_fmt(uz0)},{_fmt(uza)}]")
        if bc_parts:
            parts.append("bv=(" + ",".join(bc_parts) + ")")
    parts.append(f"init={init_mode}")
    if init_mode != '?':
        if init_temp != '?':
            parts.append(f"T0={_fmt(init_temp)}")
        if init_r != '?':
            parts.append(f"R0={_fmt(init_r)}")

    title += " (" + ", ".join(parts) + ")"
    return title


def generate_output_dir_name(base_name, metadata, suffix):
    dims = metadata.get('dims', 2)
    nb_x = metadata.get('nb_x', '?')
    nb_y = metadata.get('nb_y', '?')
    if dims == 3:
        nb_z = metadata.get('nb_z', '?')
        dim_str = f"{nb_x}x{nb_y}x{nb_z}"
    else:
        dim_str = f"{nb_x}x{nb_y}"
    return f"{suffix}_{base_name}_{dim_str}"


def generate_paraview_coords(i, metadata):
    dims = metadata.get('dims', 2)
    dx = metadata.get('dx', 1.0)
    dy = metadata.get('dy', 1.0)

    if dims == 2:
        nb_y = metadata.get('nb_y', 1)
        x = int(i / nb_y) * dx
        y = (i % nb_y) * dy
        return x, y
    else:
        nb_y = metadata.get('nb_y', 1)
        nb_z = metadata.get('nb_z', 1)
        dz = metadata.get('dz', 1.0)
        x = int(i / nb_y / nb_z) * dx
        y = int(i / nb_z) % nb_y * dy
        z = (i % nb_z) * dz
        return x, y, z
