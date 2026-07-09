# test_import.py
# Quick test to check imports

import sys
import os

print("Python starting...")
sys.stdout.flush()

# Check DLL directory
dll_dir = os.getcwd()
print(f"Working dir: {dll_dir}")
sys.stdout.flush()

# Try adding DLL directory
try:
    os.add_dll_directory(dll_dir)
    print("Added DLL directory")
except Exception as e:
    print(f"add_dll_directory error: {e}")
sys.stdout.flush()

# Try importing bindings
print("Importing bindings...")
sys.stdout.flush()
try:
    from sdk import bindings
    print("bindings imported OK")
    print(f"DLL path: {bindings._DLL_PATH}")
    print(f"DLL exists: {os.path.exists(bindings._DLL_PATH)}")
except Exception as e:
    print(f"bindings import error: {type(e).__name__}: {e}")
    import traceback
    traceback.print_exc()
sys.stdout.flush()

# Try importing PyQt5
print("Importing PyQt5...")
sys.stdout.flush()
try:
    from PyQt5.QtWidgets import QApplication
    print("PyQt5 imported OK")
except Exception as e:
    print(f"PyQt5 import error: {type(e).__name__}: {e}")
sys.stdout.flush()

print("Test complete")
