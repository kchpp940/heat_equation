import numpy as np
import matplotlib.pyplot as plt
import os

import sys
if len(sys.argv) < 2:
    print(f"Usage : {sys.argv[0]} <file.data>")
    exit(1)

data_path = sys.argv[1]
data = np.loadtxt(data_path)

x, y = np.meshgrid(np.arange(data.shape[1]), np.arange(data.shape[0]))

plt.pcolormesh(x, y, data, cmap='plasma', shading='auto')
plt.colorbar(label='Temperature', orientation='vertical')
plt.title('Heat Equation 1D')
plt.xlabel('x (dx)')
plt.ylabel('t (dt)')

os.makedirs('plots', exist_ok=True)
base = os.path.splitext(os.path.basename(data_path))[0]
out_filename = f'plots/heatmap_1d_{base}.png'
print(f"Heatmap exported as \"{out_filename}\"")
plt.savefig(out_filename)

plt.show()
