# nodemap.py
# NodeMap wrapper for GenICam parameter access

from . import bindings
from .bindings import to_bytes, from_bytes, get_enum_entries


class NodeMap:
    """Wrapper for OcGenINodeMap - GenICam parameter access"""

    def __init__(self, handle):
        self._handle = handle

    @property
    def handle(self):
        return self._handle

    # Integer parameter access
    def get_int(self, name):
        """Get integer parameter value"""
        value = bindings.c_int64()
        if bindings.NodeMapGetIntValue(self._handle, to_bytes(name), value) == 0:
            return value.value
        return None

    def set_int(self, name, value):
        """Set integer parameter value"""
        return bindings.NodeMapSetIntValue(self._handle, to_bytes(name), value) == 0

    def get_int_range(self, name):
        """Get integer parameter range (min, max, inc)"""
        min_val = bindings.c_int64()
        max_val = bindings.c_int64()
        inc_val = bindings.c_int64()
        if bindings.NodeMapGetIntRange(self._handle, to_bytes(name), min_val, max_val, inc_val) == 0:
            return (min_val.value, max_val.value, inc_val.value)
        return None

    # Float parameter access
    def get_float(self, name):
        """Get float parameter value"""
        value = bindings.c_double()
        if bindings.NodeMapGetFloatValue(self._handle, to_bytes(name), value) == 0:
            return value.value
        return None

    def set_float(self, name, value):
        """Set float parameter value"""
        return bindings.NodeMapSetFloatValue(self._handle, to_bytes(name), value) == 0

    def get_float_range(self, name):
        """Get float parameter range (min, max)"""
        min_val = bindings.c_double()
        max_val = bindings.c_double()
        if bindings.NodeMapGetFloatRange(self._handle, to_bytes(name), min_val, max_val) == 0:
            return (min_val.value, max_val.value)
        return None

    # Enumeration parameter access
    def get_enum(self, name):
        """Get enumeration value as string"""
        buf = bindings.create_string_buffer(64)
        if bindings.NodeMapGetEnumStr(self._handle, to_bytes(name), buf, 64) == 0:
            return buf.value.decode('utf-8')
        return None

    def set_enum(self, name, value):
        """Set enumeration value by string. Returns True on success, False on failure."""
        result = bindings.NodeMapSetEnumStr(self._handle, to_bytes(name), to_bytes(value))
        if result != 0:
            # Log error for debugging
            import logging
            logging.debug(f"set_enum failed for {name}={value}: {self.get_last_error()}")
        return result == 0

    def set_enum_with_retry(self, name, value, retries=2):
        """Set enumeration with retry logic - useful when camera is busy"""
        for attempt in range(retries + 1):
            if self.set_enum(name, value):
                return True
            if attempt < retries:
                import time
                time.sleep(0.05)  # 50ms retry delay
        return False

    def get_enum_raw(self, name):
        """Get raw enum value without checking return"""
        buf = bindings.create_string_buffer(64)
        result = bindings.NodeMapGetEnumStr(self._handle, to_bytes(name), buf, 64)
        return buf.value.decode('utf-8') if result == 0 else None

    def get_enum_entries(self, name):
        """Get all available entries for an enumeration"""
        return bindings.get_enum_entries(self._handle, name)

    # Command execution
    def execute_command(self, name):
        """Execute a command (e.g., AcquisitionStart)"""
        return bindings.NodeMapExecuteCommand(self._handle, to_bytes(name)) == 0

    # Node existence check
    def node_exists(self, name):
        """Check if a node exists"""
        return bindings.NodeMapNodeExists(self._handle, to_bytes(name)) == 1

    def get_last_error(self):
        """Get the last error message from the SDK"""
        return bindings.GetLastErrorString().decode('utf-8') if bindings.GetLastErrorString() else ""

    def is_node_available(self, name):
        """Check if a node is both implemented and available (not greyed out)"""
        # Try to get the node type to check if it's accessible
        node_type = self.get_node_type(name)
        return node_type is not None

    # Node type check
    def get_node_type(self, name):
        """Get node type as string (Integer, Float, Enumeration, etc.)"""
        buf = bindings.create_string_buffer(64)
        result = bindings.NodeMapGetNodeType(self._handle, to_bytes(name), buf, 64)
        if result == 0:
            return buf.value.decode('utf-8')
        return None

    # Convenience methods for OCT camera parameters
    @property
    def exposure_time(self):
        """Get exposure time in ms"""
        return self.get_float("ExposureTime_ms")

    @exposure_time.setter
    def exposure_time(self, value):
        """Set exposure time in ms"""
        return self.set_float("ExposureTime_ms", value)

    @property
    def exposure_time_range(self):
        """Get exposure time range (min, max) from camera (GenICam pMin/pMax expressions)"""
        return self.get_float_range("ExposureTime_ms")

    @property
    def conversion_gain(self):
        """Get conversion gain (LCG/HCG)"""
        return self.get_enum("ConversionGain")

    @conversion_gain.setter
    def conversion_gain(self, value):
        """Set conversion gain (LCG or HCG)"""
        return self.set_enum("ConversionGain", value)

    @property
    def analog_gain(self):
        """Get analog gain level (GainX1-GainX8)"""
        return self.get_enum("AnalogGain")

    @analog_gain.setter
    def analog_gain(self, value):
        """Set analog gain level (GainX1-GainX8)"""
        return self.set_enum("AnalogGain", value)

    @property
    def pixel_format(self):
        """Get pixel format (Mono12/Mono14)"""
        return self.get_enum("PixelFormat")

    @pixel_format.setter
    def pixel_format(self, value):
        """Set pixel format (Mono12 or Mono14)"""
        return self.set_enum("PixelFormat", value)

    def is_analog_gain_available(self):
        """Check if AnalogGain is available (only when PixelFormat = Mono12/12bit)"""
        fmt = self.pixel_format
        # AnalogGain (GainX1-X8) is only available in 12-bit mode (Mono12)
        return fmt == "Mono12"

    def is_hcg_available(self):
        """Check if HCG mode is available (only when PixelFormat = Mono12/12bit)"""
        fmt = self.pixel_format
        # HCG is only available in 12-bit mode (Mono12)
        return fmt == "Mono12"

    def is_lcg_available(self):
        """Check if LCG mode is available (available in both 12bit and 14bit modes)"""
        # LCG is available in both Mono12 (12-bit) and Mono14 (14-bit) modes
        return True

    def is_conversion_gain_available(self):
        """Check if ConversionGain (LCG/HCG) is available"""
        fmt = self.pixel_format
        # ConversionGain node is available in both modes, but HCG only in 12bit
        return fmt in ("Mono12", "Mono14")

    @property
    def frame_rate(self):
        """Get frame rate in Hz (from FrameRate_FPS node)"""
        return self.get_float("FrameRate_FPS")

    @frame_rate.setter
    def frame_rate(self, value):
        """Set frame rate in Hz (via FrameRate_FPS node)"""
        return self.set_float("FrameRate_FPS", value)

    @property
    def frame_rate_range(self):
        """Get frame rate range (min, max) from FrameRate_FPS node"""
        return self.get_float_range("FrameRate_FPS")

    @property
    def frame_rate_max(self):
        """Get maximum frame rate from FrameRate_FPS_MAX node"""
        return self.get_int("FrameRate_FPS_MAX")

    @property
    def width(self):
        """Get image width"""
        return self.get_int("Width")

    @width.setter
    def width(self, value):
        """Set image width"""
        return self.set_int("Width", value)

    @property
    def height(self):
        """Get image height"""
        return self.get_int("Height")

    @height.setter
    def height(self, value):
        """Set image height"""
        return self.set_int("Height", value)

    def start_acquisition(self):
        """Start acquisition"""
        return self.execute_command("AcquisitionStart")

    def stop_acquisition(self):
        """Stop acquisition"""
        return self.execute_command("AcquisitionStop")

    # ========== GigE Stream Configuration ==========

    def get_stream_destination_ip(self):
        """Get GigE stream destination IP as integer"""
        if not self.node_exists('GevStreamChannelDestinationAddress'):
            return None
        val = self.get_int('GevStreamChannelDestinationAddress')
        return val

    def set_stream_destination_ip(self, ip_int):
        """Set GigE stream destination IP from integer"""
        if not self.node_exists('GevStreamChannelDestinationAddress'):
            return False
        return self.set_int('GevStreamChannelDestinationAddress', ip_int)

    def get_camera_ip(self):
        """Get GigE camera IP as integer"""
        if not self.node_exists('GevCurrentIPAddress'):
            return None
        return self.get_int('GevCurrentIPAddress')

    def set_camera_ip(self, ip_int):
        """Set GigE camera IP address (persistent)"""
        if not self.node_exists('GevDeviceIPAddress'):
            return False
        return self.set_int('GevDeviceIPAddress', ip_int)

    def get_camera_subnet_mask(self):
        """Get GigE camera subnet mask"""
        if not self.node_exists('GevCurrentSubnetMask'):
            return None
        return self.get_int('GevCurrentSubnetMask')

    def set_camera_subnet_mask(self, mask_int):
        """Set GigE camera subnet mask (persistent)"""
        if not self.node_exists('GevSubnetMask'):
            return False
        return self.set_int('GevSubnetMask', mask_int)

    @staticmethod
    def ip_int_to_str(val):
        """Convert integer IP to dotted string (GigE stores as big-endian uint32)"""
        if val is None or val <= 0:
            return None
        # SDK returns big-endian, but x86 is little-endian, so swap byte order
        val = ((val & 0xFF) << 24) | ((val >> 8) & 0xFF) << 16 | ((val >> 16) & 0xFF) << 8 | ((val >> 24) & 0xFF)
        return f"{val & 0xFF}.{(val >> 8) & 0xFF}.{(val >> 16) & 0xFF}.{(val >> 24) & 0xFF}"

    @staticmethod
    def ip_str_to_int(ip_str):
        """Convert dotted IP string to integer (big-endian uint32)"""
        parts = ip_str.strip().split('.')
        if len(parts) != 4:
            return None
        try:
            return (int(parts[0]) << 24) | (int(parts[1]) << 16) | (int(parts[2]) << 8) | int(parts[3])
        except ValueError:
            return None
