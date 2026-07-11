# device.py
# Device and DeviceInfo wrappers

from . import bindings
from .bindings import DeviceType, AccessMode, to_bytes, from_bytes
from .nodemap import NodeMap
from .stream import Stream


class DeviceInfo:
    """Wrapper for device information"""

    def __init__(self, handle):
        self._handle = handle

    @property
    def handle(self):
        return self._handle

    @property
    def type(self):
        """Get device type (U3V/GIGE)"""
        return DeviceType(bindings.DeviceInfoGetType(self._handle))

    @property
    def access_mode(self):
        """Get access mode"""
        return AccessMode(bindings.DeviceInfoGetAccessMode(self._handle))

    @property
    def name(self):
        """Get device name"""
        return bindings.DeviceInfoGetName(self._handle).decode('utf-8')

    @property
    def device_path(self):
        """Get device path"""
        return bindings.DeviceInfoGetDevicePath(self._handle).decode('utf-8')

    @property
    def manufacturer_name(self):
        """Get manufacturer name"""
        return bindings.DeviceInfoGetManufacturerName(self._handle).decode('utf-8')

    @property
    def model_name(self):
        """Get model name"""
        return bindings.DeviceInfoGetModelName(self._handle).decode('utf-8')

    @property
    def serial_number(self):
        """Get serial number"""
        return bindings.DeviceInfoGetSerialNumber(self._handle).decode('utf-8')

    @property
    def device_version(self):
        """Get device version"""
        return bindings.DeviceInfoGetDeviceVersion(self._handle).decode('utf-8')

    @property
    def is_driver_installed(self):
        """Check if driver is installed"""
        return bindings.DeviceInfoIsDriverInstalled(self._handle) == 1

    @property
    def is_capture_card_device(self):
        """Check if device is from capture card"""
        return bindings.DeviceInfoIsCaptureCardDevice(self._handle) == 1

    @property
    def is_can_connect(self):
        """Check if device can connect"""
        return bindings.DeviceInfoIsCanConnect(self._handle) == 1

    def clone(self):
        """Clone device info"""
        handle = bindings.DeviceInfoClone(self._handle)
        if handle:
            return DeviceInfo(handle)
        return None

    def __del__(self):
        """Cleanup device info handle"""
        if self._handle:
            bindings.DestroyDeviceInfo(self._handle)
            self._handle = None


class Device:
    """Wrapper for OcDevice - main device interface"""

    def __init__(self, device_info):
        """
        Create device from DeviceInfo

        Args:
            device_info: DeviceInfo object
        """
        self._handle = bindings.CreateDevice(device_info.handle)
        self._nodemap = None
        self._stream = None
        self._connected = False

    @property
    def handle(self):
        return self._handle

    @property
    def is_connected(self):
        """Check if device is connected"""
        if not self._handle:
            return False
        return bindings.DeviceIsConnected(self._handle) == 1

    @property
    def device_type(self):
        """Get device type"""
        if not self._handle:
            return DeviceType.UNKNOWN
        return DeviceType(bindings.DeviceGetType(self._handle))

    def connect(self):
        """Connect to device"""
        if not self._handle:
            return False

        result = bindings.DeviceConnect(self._handle)
        self._connected = (result == 0)
        return self._connected

    def disconnect(self):
        """Disconnect from device"""
        if not self._handle:
            return

        bindings.DeviceDisconnect(self._handle)
        self._connected = False

    @property
    def nodemap(self):
        """Get NodeMap for parameter access"""
        if not self._handle:
            return None

        if self._nodemap is None:
            node_map_handle = bindings.DeviceGetNodeMap(self._handle)
            if node_map_handle:
                self._nodemap = NodeMap(node_map_handle)
        return self._nodemap

    @property
    def stream(self):
        """Get Stream for image acquisition"""
        if not self._handle or not self._connected:
            return None

        if self._stream is None:
            self._stream = Stream(self._handle)
        return self._stream

    def negotiate_packet_size(self, packet_size=0):
        """Negotiate packet size for GigE devices

        Args:
            packet_size: Packet size to negotiate (0 = auto)

        Returns:
            True on success, False on failure
        """
        if not self._handle:
            return False

        if self.device_type != DeviceType.GIGE:
            return False

        result = bindings.DeviceNegotiatePacketSize(self._handle, packet_size)
        if result != 0:
            error = bindings.GetLastErrorString().decode('utf-8') if bindings.GetLastErrorString() else f"Error code: {result}"
            print(f"[DEVICE] NegotiatePacketSize failed: {error}")
            return False
        return True

    def close_stream(self):
        """Close the stream"""
        if self._stream:
            self._stream.close()
            self._stream = None

    def __del__(self):
        """Cleanup device"""
        if self._handle:
            bindings.DestroyDevice(self._handle)
            self._handle = None


class DeviceDiscovery:
    """Wrapper for device discovery"""

    def __init__(self, device_type=1):
        """
        Create device discovery

        Args:
            device_type: 0=ALL, 1=Gige, 2=U3V
        """
        self._handle = bindings.CreateDeviceDiscovery(device_type)
        self._devices = []
        self._device_type = device_type

    @property
    def handle(self):
        return self._handle

    def set_cross_network_ip_list(self, ip_list):
        """Set cross-network IP list for discovery

        Args:
            ip_list: list of IP strings
        """
        if not ip_list:
            return

        ip_str = ";".join(ip_list)
        bindings.DiscoverySetCrossNetworkIPList(self._handle, to_bytes(ip_str))

    def find(self, timeout=5000):
        """
        Find devices

        Args:
            timeout: discovery timeout in ms

        Returns:
            list of DeviceInfo objects
        """
        if not self._handle:
            return []

        # Perform discovery
        bindings.DiscoveryFind(self._handle)

        # Get device count
        count = bindings.DiscoveryGetDeviceCount(self._handle)

        # Get device info list
        # IMPORTANT: Must clone the device info handle - the original handle
        # from DiscoveryGetDeviceInfo may not be independently usable
        self._devices = []
        for i in range(count):
            info_handle = bindings.DiscoveryGetDeviceInfo(self._handle, i)
            if info_handle:
                # Clone the handle to get an independent device info
                cloned_handle = bindings.DeviceInfoClone(info_handle)
                if cloned_handle:
                    self._devices.append(DeviceInfo(cloned_handle))
                    # Also destroy the original handle
                    bindings.DestroyDeviceInfo(info_handle)
                else:
                    # Fallback: use original handle if clone fails
                    self._devices.append(DeviceInfo(info_handle))

        return self._devices

    @property
    def devices(self):
        """Get list of discovered devices"""
        return self._devices

    @property
    def device_count(self):
        """Get number of discovered devices"""
        if not self._handle:
            return 0
        return bindings.DiscoveryGetDeviceCount(self._handle)

    def clear(self):
        """Clear discovered devices"""
        if self._handle:
            bindings.DiscoveryClearAllDeviceList(self._handle)
        self._devices = []

    def __del__(self):
        """Cleanup discovery"""
        if self._handle:
            bindings.DestroyDeviceDiscovery(self._handle)
            self._handle = None
