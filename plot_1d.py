import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check_deps import check_deps_for_script
if not check_deps_for_script(__file__):
    sys.exit(1)

import numpy as np
import matplotlib.pyplot as plt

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
