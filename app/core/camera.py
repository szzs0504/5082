# camera.py - Camera wrapper and parameter management
import logging
from enum import Enum
from typing import Optional, List, Callable

import sys
import os
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from sdk import DeviceDiscovery, Device, DeviceInfo, DeviceType, Stream
from .parameters import ParameterManager, PARAM_DEPENDENCIES

_logger = logging.getLogger(__name__)


class CameraState(Enum):
    """Camera connection state"""
    DISCONNECTED = 'disconnected'
    CONNECTING = 'connecting'
    CONNECTED = 'connected'
    CONFIGURING = 'configuring'
    CAPTURING = 'capturing'
    ERROR = 'error'


class CameraError(Exception):
    """Camera-related errors"""
    pass


class Camera:
    """
    Camera wrapper class that encapsulates device connection,
    parameter management, and acquisition control.

    Usage:
        # Discovery
        discovery = DeviceDiscovery()
        devices = discovery.find()

        # Connect
        camera = Camera(devices[0])
        camera.connect()

        # Configure
        camera.set_pixel_format('Mono14')
        camera.set_exposure_time(10.0)

        # Acquire
        stream = camera.create_stream()
        camera.start_acquisition()

        # ... capture frames ...

        camera.stop_acquisition()
        camera.disconnect()
    """

    def __init__(self, device_info: DeviceInfo):
        """
        Create a Camera wrapper from DeviceInfo

        Args:
            device_info: DeviceInfo from DeviceDiscovery.find()
        """
        self._device_info = device_info
        self._device: Optional[Device] = None
        self._stream: Optional[Stream] = None
        self._nodemap = None
        self._param_manager: Optional[ParameterManager] = None
        self._state = CameraState.DISCONNECTED
        self._state_listeners: List[Callable] = []
        self._error_message = ''

    # ==================== Properties ====================

    @property
    def device_info(self) -> DeviceInfo:
        """Get device info"""
        return self._device_info

    @property
    def is_connected(self) -> bool:
        """Check if camera is connected"""
        return self._device is not None and self._device.is_connected

    @property
    def device_type(self) -> DeviceType:
        """Get device type (GIGE or U3V)"""
        return self._device_info.type

    @property
    def name(self) -> str:
        """Get device name"""
        return self._device_info.name

    @property
    def serial_number(self) -> str:
        """Get device serial number"""
        return self._device_info.serial_number

    @property
    def state(self) -> CameraState:
        """Get current camera state"""
        return self._state

    @property
    def nodemap(self):
        """Get NodeMap for parameter access"""
        return self._nodemap

    @property
    def param_manager(self) -> ParameterManager:
        """Get parameter manager"""
        return self._param_manager

    @property
    def stream(self) -> Optional[Stream]:
        """Get current stream"""
        return self._stream

    @property
    def error_message(self) -> str:
        """Get last error message"""
        return self._error_message

    @property
    def width(self) -> int:
        """Get image width"""
        return self._nodemap.width if self._nodemap else 0

    @property
    def height(self) -> int:
        """Get image height"""
        return self._nodemap.height if self._nodemap else 0

    # ==================== Connection Management ====================

    def connect(self) -> bool:
        """
        Connect to the camera device

        Returns:
            True if connected successfully
        """
        if self._state == CameraState.CONNECTED:
            _logger.warning("Camera already connected")
            return True

        try:
            self._set_state(CameraState.CONNECTING)

            # Create device from info
            self._device = Device(self._device_info)

            # Connect
            if not self._device.connect():
                raise CameraError(f"Failed to connect to {self._device_info.name}")

            # Get nodemap
            self._nodemap = self._device.nodemap

            # Create parameter manager
            self._param_manager = ParameterManager(self._nodemap)
            self._param_manager.on_param_changed(self._on_param_changed)

            self._set_state(CameraState.CONNECTED)
            _logger.info(f"Connected to {self._device_info.name}")
            return True

        except Exception as e:
            self._error_message = str(e)
            _logger.error(f"Connection failed: {e}")
            self._set_state(CameraState.ERROR)
            return False

    def disconnect(self):
        """Disconnect from the camera"""
        try:
            # Stop acquisition if running
            if self._state == CameraState.CAPTURING:
                self.stop_acquisition()

            # Close stream
            self.close_stream()

            # Disconnect device
            if self._device:
                self._device.disconnect()
                self._device = None

            self._nodemap = None
            self._param_manager = None
            self._set_state(CameraState.DISCONNECTED)
            _logger.info(f"Disconnected from {self._device_info.name}")

        except Exception as e:
            _logger.error(f"Disconnect error: {e}")
            self._error_message = str(e)

    def _set_state(self, new_state: CameraState):
        """Internal: Set camera state and notify listeners"""
        if self._state != new_state:
            _logger.debug(f"Camera state: {self._state.value} -> {new_state.value}")
            self._state = new_state
            for listener in self._state_listeners:
                try:
                    listener(new_state)
                except Exception as e:
                    _logger.error(f"State listener error: {e}")

    def on_state_changed(self, listener: Callable):
        """Register state change listener"""
        self._state_listeners.append(listener)

    # ==================== GigE Specific ====================

    def negotiate_packet_size(self, packet_size: int = 0) -> bool:
        """
        Negotiate packet size for GigE devices

        Args:
            packet_size: 0 for auto-negotiation, or specific size

        Returns:
            True if successful
        """
        if self.device_type != DeviceType.GIGE:
            return True  # USB devices don't need this

        if not self._device:
            return False

        try:
            result = self._device.negotiate_packet_size(packet_size)
            if result:
                _logger.info("Packet size negotiation successful")
            else:
                _logger.warning("Packet size negotiation failed")
            return result
        except Exception as e:
            _logger.error(f"Packet size negotiation error: {e}")
            return False

    def set_stream_destination(self, ip_address: str) -> bool:
        """
        Set stream destination IP for GigE devices

        Args:
            ip_address: Target IP address (e.g., '192.168.12.100')

        Returns:
            True if successful
        """
        if not self._nodemap:
            return False

        try:
            ip_int = self._nodemap.ip_str_to_int(ip_address)
            if ip_int:
                result = self._nodemap.set_stream_destination_ip(ip_int)
                _logger.info(f"Stream destination set to {ip_address}")
                return result
            return False
        except Exception as e:
            _logger.error(f"Set stream destination error: {e}")
            return False

    def get_camera_ip(self) -> Optional[str]:
        """Get camera IP address"""
        if not self._nodemap:
            return None
        try:
            ip_int = self._nodemap.get_camera_ip()
            return self._nodemap.ip_int_to_str(ip_int) if ip_int else None
        except:
            return None

    # ==================== Stream Management ====================

    def create_stream(self) -> Optional[Stream]:
        """
        Create and open a stream for image acquisition

        Returns:
            Stream object if successful, None otherwise
        """
        if not self._device or not self.is_connected:
            _logger.error("Cannot create stream: device not connected")
            return None

        try:
            # Close existing stream if any
            self.close_stream()

            # Negotiate packet size for GigE
            if self.device_type == DeviceType.GIGE:
                self.negotiate_packet_size(0)

            # Create stream
            self._stream = self._device.stream
            if not self._stream:
                raise CameraError("Failed to create stream")

            # Configure stream mode
            self._stream.set_retrieve_mode(self._stream.LATEST_MODE)

            _logger.info(f"Stream created: handle={self._stream.handle}")
            return self._stream

        except Exception as e:
            self._error_message = str(e)
            _logger.error(f"Create stream error: {e}")
            return None

    def close_stream(self):
        """Close the current stream"""
        if self._stream:
            try:
                self._device.close_stream()
                _logger.info("Stream closed")
            except Exception as e:
                _logger.error(f"Close stream error: {e}")
            finally:
                self._stream = None

    # ==================== Acquisition Control ====================

    def start_acquisition(self) -> bool:
        """
        Start image acquisition

        Returns:
            True if successful
        """
        if not self._nodemap:
            _logger.error("Cannot start: nodemap not available")
            return False

        if self._state == CameraState.CAPTURING:
            _logger.warning("Already capturing")
            return True

        try:
            self._set_state(CameraState.CONFIGURING)

            # Execute AcquisitionStart command
            success = self._nodemap.start_acquisition()

            if success:
                self._set_state(CameraState.CAPTURING)
                _logger.info("Acquisition started")
            else:
                self._set_state(CameraState.CONNECTED)
                _logger.error("Failed to start acquisition")

            return success

        except Exception as e:
            self._error_message = str(e)
            _logger.error(f"Start acquisition error: {e}")
            self._set_state(CameraState.ERROR)
            return False

    def stop_acquisition(self) -> bool:
        """
        Stop image acquisition

        Returns:
            True if successful
        """
        if not self._nodemap:
            return False

        try:
            success = self._nodemap.stop_acquisition()
            if success:
                _logger.info("Acquisition stopped")
            else:
                _logger.warning("Stop acquisition returned False")

            if self._state == CameraState.CAPTURING:
                self._set_state(CameraState.CONNECTED)

            return success

        except Exception as e:
            self._error_message = str(e)
            _logger.error(f"Stop acquisition error: {e}")
            return False

    # ==================== Parameter Access ====================

    def _on_param_changed(self, param: str, new_value, old_value=None):
        """Internal: Handle parameter changes for dependency updates"""
        _logger.debug(f"Parameter changed: {param} = {new_value} (was {old_value})")

        # If pixel format changed, notify listeners
        if param == 'PixelFormat':
            for listener in self._state_listeners:
                try:
                    listener(CameraState.PARAM_CHANGED)
                except:
                    pass

    def get_param(self, name: str):
        """Get a parameter value"""
        if not self._nodemap:
            return None
        try:
            return self._nodemap.get_enum(name) or self._nodemap.get_float(name) or self._nodemap.get_int(name)
        except:
            return None

    def set_param(self, name: str, value) -> bool:
        """Set a parameter value"""
        if not self._nodemap:
            return False
        try:
            if isinstance(value, str):
                return self._nodemap.set_enum(name, value)
            elif isinstance(value, float):
                return self._nodemap.set_float(name, value)
            elif isinstance(value, int):
                return self._nodemap.set_int(name, value)
            return False
        except Exception as e:
            _logger.error(f"Set param {name}={value} error: {e}")
            return False

    # Convenience parameter methods

    def get_pixel_format(self) -> str:
        """Get current pixel format"""
        return self._nodemap.pixel_format if self._nodemap else 'Mono14'

    def set_pixel_format(self, fmt: str) -> bool:
        """
        Set pixel format (Mono12 or Mono14)

        Note: This should be called when not capturing
        """
        if not self._nodemap:
            return False

        if fmt not in ['Mono12', 'Mono14']:
            _logger.error(f"Invalid pixel format: {fmt}")
            return False

        return self._nodemap.set_enum('PixelFormat', fmt)

    def get_exposure_time(self) -> float:
        """Get exposure time in ms"""
        return self._nodemap.exposure_time if self._nodemap else 0.0

    def set_exposure_time(self, time_ms: float) -> bool:
        """Set exposure time in ms"""
        if not self._nodemap:
            return False
        return self._nodemap.set_float('ExposureTime_ms', time_ms)

    def get_exposure_time_range(self) -> tuple:
        """Get exposure time range (min, max) in ms"""
        if not self._nodemap:
            return (0.001, 10000.0)
        try:
            return self._nodemap.exposure_time_range
        except:
            return (0.001, 10000.0)

    def get_conversion_gain(self) -> str:
        """Get conversion gain (LCG or HCG)"""
        try:
            return self._nodemap.conversion_gain
        except:
            return 'LCG'

    def set_conversion_gain(self, gain: str) -> bool:
        """Set conversion gain (LCG or HCG)"""
        if not self._nodemap:
            return False
        return self._nodemap.set_enum('ConversionGain', gain)

    def get_analog_gain(self) -> str:
        """Get analog gain (GainX1-GainX8)"""
        try:
            return self._nodemap.analog_gain
        except:
            return 'GainX1'

    def set_analog_gain(self, gain: str) -> bool:
        """Set analog gain (GainX1-GainX8)"""
        if not self._nodemap:
            return False
        return self._nodemap.set_enum('AnalogGain', gain)

    def get_frame_rate(self) -> float:
        """Get frame rate in fps"""
        try:
            return self._nodemap.frame_rate
        except:
            return 0.0

    def set_frame_rate(self, fps: float) -> bool:
        """Set frame rate in fps"""
        if not self._nodemap:
            return False
        return self._nodemap.set_float('FrameRate_FPS', fps)

    def get_frame_rate_range(self) -> tuple:
        """Get frame rate range (min, max) in fps"""
        if not self._nodemap:
            return (0.1, 1000.0)
        try:
            return self._nodemap.frame_rate_range
        except:
            return (0.1, 1000.0)

    def get_max_frame_rate(self) -> float:
        """Get maximum frame rate based on current exposure time"""
        try:
            return self._nodemap.frame_rate_max
        except:
            exp = self.get_exposure_time()
            if exp > 0:
                return 1000.0 / exp
            return 1000.0

    # ==================== Parameter Availability ====================

    def is_hcg_available(self) -> bool:
        """Check if HCG mode is available"""
        if not self._nodemap:
            return False
        return self._nodemap.is_hcg_available()

    def is_analog_gain_available(self) -> bool:
        """Check if analog gain is available"""
        if not self._nodemap:
            return False
        return self._nodemap.is_analog_gain_available()

    def is_pixel_format_14bit(self) -> bool:
        """Check if current pixel format is 14-bit"""
        return self.get_pixel_format() == 'Mono14'

    # ==================== Status ====================

    def get_stream_stats(self) -> tuple:
        """
        Get stream statistics

        Returns:
            (fps, frame_count, error_count, bandwidth_mbps)
        """
        if not self._stream:
            return (0.0, 0, 0, 0.0)
        try:
            return self._stream.get_stats()
        except:
            return (0.0, 0, 0, 0.0)

    def __repr__(self):
        return f"Camera(name={self.name}, type={self.device_type}, state={self._state.value})"
