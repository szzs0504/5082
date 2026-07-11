# parameters.py - Parameter groups and dependencies based on DEMO.xml
from dataclasses import dataclass
from typing import Optional, List, Dict, Set, Any
from enum import Enum

# ============================================================
# Parameter Groups (matching DEMO.xml Category definitions)
# ============================================================

PARAM_GROUPS = {
    'DeviceControl': [
        'DeviceType', 'DeviceScanType', 'DeviceVendorName', 'DeviceModelName',
        'DeviceManufacturerInfo', 'DeviceVersion', 'DeviceFirmwareVersion',
        'DeviceSerialNumber', 'DeviceUserID', 'DeviceMaxThroughput',
        'DeviceLinkSelector', 'DeviceLinkSpeed', 'DeviceLinkHeartbeatTimeout',
    ],
    'ImageFormatControl': [
        'Width', 'Height', 'OffsetX', 'OffsetY',
        'PixelFormat', 'CacheFramesNumber',
        'ConversionGain', 'AnalogGain',
        'ExposureTime_ms', 'FrameRate_FPS', 'FrameRate_FPS_MAX',
        'TrigMode', 'SensorWidth', 'SensorHeight',
    ],
    'AcquisitionControl': [
        'AcquisitionMode', 'AcquisitionStart', 'AcquisitionStop', 'StreamControl',
    ],
    'TransportLayerControl': [
        'GevCurrentIPAddress', 'GevCurrentSubnetMask', 'GevCurrentDefaultGateway',
        'GevPersistentIPAddress', 'GevPersistentSubnetMask',
        'GevSCPSPacketSize', 'GevSCPD',
    ],
    'UserSetControl': [
        'UserSetSelector', 'UserSetLoad', 'UserSetSave', 'UserSetDefault',
    ],
    'EventControl': [
        'EventSelector', 'EventNotification', 'EventTest', 'EventDebug',
    ],
}

# ============================================================
# Pixel Format Definitions (from DEMO.xml)
# ============================================================

class PixelFormat(Enum):
    MONO12 = 'Mono12'
    MONO14 = 'Mono14'

    @property
    def value_hex(self):
        if self == PixelFormat.MONO12:
            return 0x010C0047
        else:
            return 0x01100005

    @property
    def bits(self):
        if self == PixelFormat.MONO12:
            return 12
        else:
            return 14


# ============================================================
# ConversionGain (from DEMO.xml)
# ============================================================

class ConversionGain(Enum):
    LCG = 'LCG'   # Gain=1, Value=0
    HCG = 'HCG'   # Gain=21.5, Value=1


# ============================================================
# AnalogGain (from DEMO.xml)
# ============================================================

class AnalogGain(Enum):
    GAIN_X1 = 'GainX1'  # Value=0
    GAIN_X2 = 'GainX2'  # Value=1
    GAIN_X3 = 'GainX3'  # Value=2
    GAIN_X4 = 'GainX4'  # Value=3
    GAIN_X5 = 'GainX5'  # Value=4
    GAIN_X6 = 'GainX6'  # Value=5
    GAIN_X7 = 'GainX7'  # Value=6
    GAIN_X8 = 'GainX8'  # Value=7


# ============================================================
# TrigMode (from DEMO.xml)
# ============================================================

class TrigMode(Enum):
    EXT_TRIG = 'ExtTrig'   # Value=0
    INT_TRIG = 'IntTrig'   # Value=1


# ============================================================
# Parameter Availability (based on PixelFormat)
# ============================================================

# From DEMO.xml formulas:
# - ConversionGainImplExpr: (VAR_PIXELFORMAT = 0x010C0047) ? true : false
#   -> ConversionGain 节点仅在 Mono12 时实现
# - ConversionGainHCGAvailExpr: VAR_PIXELFORMAT = 0x01100005
#   -> HCG 仅在 Mono14 时可用
# - AnalogGainImplExpr: (VAR_PIXELFORMAT = 0x01100005) ? true : false
#   -> AnalogGain 仅在 Mono14 时实现

# 实际行为：
# - Mono12: ConversionGain 可用 (LCG+HCG)，AnalogGain 不可用
# - Mono14: ConversionGain 可用 (仅 LCG)，AnalogGain 可用 (GainX1-X8)

PARAM_DEPENDENCIES = {
    'PixelFormat': {
        # When PixelFormat is Mono12 (0x010C0047)
        'Mono12': {
            'ConversionGain': ['LCG', 'HCG'],  # Both available
            'AnalogGain': None,  # NOT available in Mono12
            'ExposureTime_ms': {'min': 0.5, 'max': 10000},
        },
        # When PixelFormat is Mono14 (0x01100005)
        'Mono14': {
            'ConversionGain': ['LCG'],  # Only LCG available (HCG not available)
            'AnalogGain': ['GainX1', 'GainX2', 'GainX3', 'GainX4',
                          'GainX5', 'GainX6', 'GainX7', 'GainX8'],  # Available in Mono14
            'ExposureTime_ms': {'min': 0.001, 'max': 10000},
        },
    }
}


# ============================================================
# Parameter Info
# ============================================================

@dataclass
class ParamInfo:
    """Parameter information"""
    name: str
    group: str
    type: str  # 'int', 'float', 'enum', 'command', 'bool'
    value: Any = None
    min_val: Any = None
    max_val: Any = None
    inc: Any = None
    unit: str = ''
    available: bool = True
    enum_entries: List[str] = None

    def __post_init__(self):
        if self.enum_entries is None:
            self.enum_entries = []


# ============================================================
# Parameter Manager
# ============================================================

class ParameterManager:
    """Manages parameter groups and dependencies based on DEMO.xml"""

    def __init__(self, nodemap):
        self._nodemap = nodemap
        self._listeners = []
        self._cached_pixel_format = None

    @property
    def nodemap(self):
        return self._nodemap

    def get_group_params(self, group: str) -> List[str]:
        """Get parameter names for a group"""
        return PARAM_GROUPS.get(group, [])

    def get_all_groups(self) -> List[str]:
        """Get all available parameter groups"""
        return list(PARAM_GROUPS.keys())

    def get_pixel_format(self) -> str:
        """Get current pixel format"""
        try:
            return self._nodemap.pixel_format
        except:
            return 'Mono14'  # Default

    def set_pixel_format(self, fmt: str) -> bool:
        """Set pixel format and update dependent parameters"""
        if fmt not in ['Mono12', 'Mono14']:
            return False

        success = self._nodemap.set_enum('PixelFormat', fmt)
        if success:
            old_fmt = self._cached_pixel_format
            self._cached_pixel_format = fmt
            self._notify_param_changed('PixelFormat', fmt, old_fmt)
        return success

    def is_param_available(self, param_name: str) -> bool:
        """Check if a parameter is available based on current pixel format"""
        fmt = self.get_pixel_format()
        deps = PARAM_DEPENDENCIES.get('PixelFormat', {})
        fmt_deps = deps.get(fmt, {})

        # Check if param has availability restrictions
        if param_name == 'AnalogGain':
            return fmt_deps.get('AnalogGain') is not None
        elif param_name == 'ConversionGain':
            # HCG availability check
            return True  # LCG always available
        elif param_name == 'HCG':
            # HCG is only available in Mono14
            return fmt == 'Mono14'
        elif param_name.startswith('GainX'):
            # Individual GainX entries
            return param_name in fmt_deps.get('AnalogGain', [])

        return True  # Default to available

    def get_gain_options(self) -> List[str]:
        """Get available gain options based on current pixel format"""
        fmt = self.get_pixel_format()
        deps = PARAM_DEPENDENCIES.get('PixelFormat', {})
        fmt_deps = deps.get(fmt, {})
        gains = fmt_deps.get('ConversionGain', ['LCG'])
        return gains

    def get_analog_gain_options(self) -> Optional[List[str]]:
        """Get available analog gain options based on current pixel format"""
        fmt = self.get_pixel_format()
        deps = PARAM_DEPENDENCIES.get('PixelFormat', {})
        fmt_deps = deps.get(fmt, {})
        return fmt_deps.get('AnalogGain')

    def get_exposure_range(self) -> tuple:
        """Get exposure time range based on current pixel format"""
        fmt = self.get_pixel_format()
        deps = PARAM_DEPENDENCIES.get('PixelFormat', {})
        fmt_deps = deps.get(fmt, {})
        range_info = fmt_deps.get('ExposureTime_ms', {'min': 0.001, 'max': 10000})
        return (range_info['min'], range_info['max'])

    def on_param_changed(self, listener):
        """Register parameter change listener"""
        self._listeners.append(listener)

    def _notify_param_changed(self, param: str, new_value, old_value=None):
        for listener in self._listeners:
            try:
                listener(param, new_value, old_value)
            except:
                pass


# ============================================================
# UI Parameter Group Mapping
# ============================================================

# Parameters that should be visible and editable in UI
UI_VISIBLE_PARAMS = {
    'ImageFormatControl': [
        {'name': 'Width', 'type': 'int', 'label': 'Width'},
        {'name': 'Height', 'type': 'int', 'label': 'Height'},
        {'name': 'PixelFormat', 'type': 'enum', 'label': 'Pixel Format'},
        {'name': 'ConversionGain', 'type': 'enum', 'label': 'Conversion Gain'},
        {'name': 'AnalogGain', 'type': 'enum', 'label': 'Analog Gain'},
        {'name': 'ExposureTime_ms', 'type': 'float', 'label': 'Exposure Time'},
        {'name': 'FrameRate_FPS', 'type': 'float', 'label': 'Frame Rate'},
        {'name': 'TrigMode', 'type': 'enum', 'label': 'Trigger Mode'},
    ],
    'AcquisitionControl': [
        {'name': 'AcquisitionMode', 'type': 'enum', 'label': 'Acquisition Mode'},
        {'name': 'StreamControl', 'type': 'enum', 'label': 'Stream Control'},
    ],
}


def get_ui_visible_params(group: str) -> List[dict]:
    """Get UI visible parameters for a group"""
    return UI_VISIBLE_PARAMS.get(group, [])
