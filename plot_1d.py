import numpy as np
import matplotlib.pyplot as plt
import os

import sys
if len(sys.argv) < 2:
    print(f"Usage : {sys.argv[0]} <file.data> [output_dir]")
    exit(1)

data_file = sys.argv[1]
data = np.loadtxt(data_file)

output_dir = sys.argv[2] if len(sys.argv) > 2 else '.'
os.makedirs(output_dir, exist_ok=True)

basename = os.path.splitext(os.path.basename(data_file))[0]

x, y = np.meshgrid(np.arange(data.shape[1]), np.arange(data.shape[0]))

plt.pcolormesh(x, y, data, cmap='plasma', shading='auto')
plt.colorbar(label='Temperature', orientation='vertical')
plt.title(f'Heat Equation 1D - {basename}')
plt.xlabel('x (dx)')
plt.ylabel('t (dt)')

out_filename = os.path.join(output_dir, f'heatmap_1d_{basename}.png')
print(f"Heatmap exported as \"{out_filename}\"")
plt.savefig(out_filename)

plt.show()
