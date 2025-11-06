import sys
import platform
import numpy as np

print("Hello from Python")

print("--- Python Version Check ---")
print(f"Python interpreter path: {sys.executable}")
print(f"Python version: {sys.version}")
print(f"Platform: {platform.platform()}")
print("--------------------------")

print(np.zeros(10))