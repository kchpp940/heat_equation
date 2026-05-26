import numpy as np
import matplotlib.pyplot as plt
import sys
import os

PLOTS_DIR = "plots"

if len(sys.argv) < 2:
    print(f"Usage : {sys.argv[0]} <file.data>")
    exit(1)

data_file = sys.argv[1]
data = np.loadtxt(data_file)

x, y = np.meshgrid(np.arange(data.shape[1]), np.arange(data.shape[0]))

plt.pcolormesh(x, y, data, cmap='plasma', shading='auto')
plt.colorbar(label='Temperature', orientation='vertical')
plt.title('Heat Equation 1D')
plt.xlabel('x (dx)')
plt.ylabel('t (dt)')

os.makedirs(PLOTS_DIR, exist_ok=True)
base_name = os.path.splitext(os.path.basename(data_file))[0]
out_filename = os.path.join(PLOTS_DIR, f"{base_name}.png")

print(f"Heatmap exported as \"{out_filename}\"")
plt.savefig(out_filename)

plt.show()
