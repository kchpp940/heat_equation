import numpy as np
import matplotlib.pyplot as plt

import sys

from heat_io import read_file, parse_1d, build_title

if len(sys.argv) < 2:
    print(f"Usage : {sys.argv[0]} <file.data>")
    exit(1)

metadata, data_lines = read_file(sys.argv[1])

if not data_lines:
    print("Empty data file")
    exit(1)

time_axis, data = parse_1d(data_lines)

if data.size == 0:
    print("Empty data")
    exit(1)

x, y = np.meshgrid(np.arange(data.shape[1]), np.arange(data.shape[0]))

plt.pcolormesh(x, y, data, cmap='plasma', shading='auto')
plt.colorbar(label='Temperature', orientation='vertical')
plt.title(build_title(metadata, 1))
plt.xlabel('x (dx)')
plt.ylabel('t (dt)')

out_filename = 'heatmap_1d.png'
print(f"Heatmap exported as \"{out_filename}\"")
plt.savefig(out_filename)

plt.show()
