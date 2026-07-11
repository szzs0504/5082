# config.py - Configuration management
import os

# Base paths
BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
APP_DIR = os.path.dirname(os.path.abspath(__file__))

# DLL paths
DLL_PATHS = [
    os.path.join(BASE_DIR, 'wrapper', 'x64', 'Release', 'OcSdkWrapper.dll'),
    os.path.join(APP_DIR, 'OcSdkWrapper.dll'),
    os.path.join(APP_DIR, '..', 'wrapper', 'x64', 'Release', 'OcSdkWrapper.dll'),
]

# XML config
XML_PATH = os.path.join(BASE_DIR, 'DEMO.xml')

# Default capture settings
DEFAULT_CAPTURE_SETTINGS = {
    'pixel_format': 'Mono14',
    'conversion_gain': 'LCG',
    'analog_gain': 'GainX1',
    'exposure_time': 10.0,  # ms
    'frame_rate': 30.0,  # fps
    'trig_mode': 'IntTrig',
}

# Image dimensions (from DEMO.xml)
IMAGE_WIDTH_MAX = 2568
IMAGE_HEIGHT_MAX = 2056

# Logging
import logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)

def get_dll_path():
    """Find the first existing DLL path"""
    for path in DLL_PATHS:
        if os.path.exists(path):
            return path
    return None

def get_capture_dir():
    """Get default capture directory"""
    return os.path.join(APP_DIR, 'capture')
