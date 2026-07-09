# stream.py
# Stream and Buffer wrappers for image acquisition

import ctypes
from . import bindings


class Buffer:
    """Wrapper for image buffer from camera"""

    def __init__(self, handle):
        self._handle = handle
        self._width = 0
        self._height = 0
        self._size = 0
        self._data = None
        self._block_id = 0
        self._queued = False  # Track if buffer has been queued to stream

        if handle:
            self._load_buffer_info()

    def _load_buffer_info(self):
        """Load buffer information"""
        self._block_id = bindings.BufferGetBlockID(self._handle)
        self._size = bindings.BufferGetSize(self._handle)
        self._width = bindings.BufferGetWidth(self._handle)
        self._height = bindings.BufferGetHeight(self._handle)

    @property
    def handle(self):
        return self._handle

    @property
    def block_id(self):
        """Get block ID (frame number)"""
        return self._block_id

    @property
    def width(self):
        """Get image width"""
        return self._width

    @property
    def height(self):
        """Get image height"""
        return self._height

    @property
    def size(self):
        """Get buffer size in bytes"""
        return self._size

    @property
    def bits_per_pixel(self):
        """Get bits per pixel from SDK"""
        return self._bits_per_pixel

    def get_data(self):
        """Get raw image data as bytes"""
        if not self._handle:
            return None

        data_ptr = bindings.BufferGetData(self._handle)
        if not data_ptr:
            return None

        # Create a copy of the data since the pointer may become invalid
        size = self._size
        if size <= 0:
            size = bindings.BufferGetSize(self._handle)

        if size > 0:
            return ctypes.string_at(data_ptr, size)
        return None

    def get_data_ptr(self):
        """Get raw pointer and size for direct numpy access (no copy)"""
        if not self._handle:
            return None, 0

        data_ptr = bindings.BufferGetData(self._handle)
        if not data_ptr:
            return None, 0

        size = self._size
        if size <= 0:
            size = bindings.BufferGetSize(self._handle)

        return data_ptr, size

    def get_numpy_array(self, width=None, height=None, pixel_format="Mono12"):
        """Get image data as numpy array

        Args:
            width: image width (optional, uses self._width if not provided)
            height: image height (optional, uses self._height if not provided)
            pixel_format: pixel format string ("Mono12", "Mono14", "Mono16", "Mono8")

        Returns:
            numpy array of shape (height, width)
        """
        import numpy as np
        import ctypes

        # Use provided or stored dimensions
        if width is None:
            width = self._width
        if height is None:
            height = self._height

        # Note: bits_per_pixel would require BufferGetBitsPerPixel from SDK
        # For now, determine format from buffer size
        print(f"[BUFFER] pixel_format={pixel_format}, size={self._size}")

        # Calculate expected sizes
        expected_size_12bit = int(width * height * 1.5)
        expected_size_16bit = width * height * 2

        # Determine format based on buffer size
        if self._size == expected_size_16bit:
            # 16-bit unpacked format (common for this camera)
            is_packed = False
            if pixel_format == "Mono14":
                bit_mask = 0x3FFF
                print(f"[BUFFER] 16-bit buffer, 14-bit data")
            elif pixel_format == "Mono12":
                bit_mask = 0x0FFF
                print(f"[BUFFER] 16-bit buffer, 12-bit data")
            else:
                bit_mask = 0xFFFF
                print(f"[BUFFER] 16-bit buffer, 16-bit data")
        elif self._size == expected_size_12bit:
            # 12-bit packed format
            is_packed = True
            bit_mask = 0x0FFF
            print(f"[BUFFER] 12-bit packed format")
        else:
            # Fallback based on pixel_format string
            is_packed = False
            if pixel_format == "Mono12":
                bit_mask = 0x0FFF
            elif pixel_format == "Mono14":
                bit_mask = 0x3FFF
            elif pixel_format == "Mono16":
                bit_mask = 0xFFFF
            elif pixel_format == "Mono8":
                bit_mask = 0xFF
            else:
                bit_mask = 0x0FFF
            print(f"[BUFFER] Using format spec: is_packed={is_packed}, bit_mask=0x{bit_mask:X}")

        # Get pointer directly (no copy) and create numpy array view
        data_ptr, size = self.get_data_ptr()
        if data_ptr is None or size == 0:
            return None

        if is_packed:
            # Mono12: 3 bytes -> 2 x 12-bit pixels (packed format)
            try:
                c_arr = ctypes.cast(data_ptr, ctypes.POINTER(ctypes.c_uint8 * expected_size_12bit)).contents
                np_arr = np.ctypeslib.as_array(c_arr)
            except Exception as e:
                print(f"[BUFFER] ctypes numpy failed: {e}, falling back to copy")
                packed_data = ctypes.string_at(data_ptr, expected_size_12bit)
                np_arr = np.frombuffer(packed_data, dtype=np.uint8)

            # Reshape to groups of 3 bytes (2 pixels)
            arr = np_arr.astype(np.uint16).reshape(-1, 3)
            # Extract pixel pairs: p0 = (byte0 << 4) | (byte1 >> 4)
            #                     p1 = ((byte1 & 0x0F) << 8) | byte2
            p0 = ((arr[:, 0] << 4) | (arr[:, 1] >> 4)) & bit_mask
            p1 = (((arr[:, 1] & 0x0F) << 8) | arr[:, 2]) & bit_mask
            result = np.empty(width * height, dtype=np.uint16)
            result[0::2] = p0
            result[1::2] = p1
            return result.reshape(height, width)
        else:
            # Mono8/Mono14/Mono16: direct 8/16-bit per pixel (unpacked format)
            try:
                c_arr = ctypes.cast(data_ptr, ctypes.POINTER(ctypes.c_uint16 * (width * height))).contents
                result = np.ctypeslib.as_array(c_arr)
                result = result & bit_mask
                return result.reshape(height, width)
            except Exception as e:
                print(f"[BUFFER] ctypes uint16 failed: {e}, trying uint8 fallback")
                try:
                    c_arr = ctypes.cast(data_ptr, ctypes.POINTER(ctypes.c_uint8 * (width * height * 2))).contents
                    np_arr = np.ctypeslib.as_array(c_arr)
                    result = np_arr.astype(np.uint16) & bit_mask
                    return result.reshape(height, width)
                except Exception as e2:
                    print(f"[BUFFER] All ctypes approaches failed: {e2}")
                    return None

    def __del__(self):
        """Cleanup buffer handle - only if not queued"""
        # Note: After queue_buffer is called, the stream owns the buffer
        # and we should NOT destroy it here. Only destroy if explicitly released.
        if self._handle and self._queued:
            bindings.DestroyBuffer(self._handle)
            self._handle = None

    def mark_queued(self):
        """Mark buffer as queued - prevents destruction in __del__"""
        self._queued = True


class Stream:
    """Wrapper for OcStream - image acquisition stream"""

    # Retrieve modes
    SEQUENTIAL_MODE = 0
    LATEST_MODE = 1
    DELETECACHE_MODE = 2

    def __init__(self, device_handle):
        self._device_handle = device_handle
        self._handle = None
        self._last_error = None

        # Create and open stream - DeviceCreateStream returns 0 on success, error code on failure
        result = bindings.DeviceCreateStream(device_handle)
        if result != 0:
            self._last_error = bindings.GetLastErrorString().decode('utf-8') if bindings.GetLastErrorString() else f"Error code: {result}"
            print(f"[STREAM] DeviceCreateStream failed: {self._last_error}")
            return

        self._handle = bindings.DeviceGetStream(device_handle)
        if not self._handle:
            self._last_error = "DeviceGetStream returned NULL"
            print(f"[STREAM] DeviceGetStream returned NULL")

    @property
    def last_error(self):
        """Get last error message"""
        return self._last_error

    @property
    def handle(self):
        return self._handle

    @property
    def is_open(self):
        """Check if stream is open"""
        if not self._handle:
            return False
        try:
            return bindings.StreamIsOpen(self._handle) == 1
        except (OSError, Exception):
            # Stream handle is invalid (e.g., stream was closed)
            return False

    @property
    def channel_id(self):
        """Get stream channel ID"""
        if not self._handle:
            return -1
        return bindings.StreamGetChannelID(self._handle)

    def set_retrieve_mode(self, mode):
        """Set buffer retrieve mode"""
        if not self._handle:
            return False
        return bindings.StreamSetRetrieveMode(self._handle, mode) == 0

    def retrieve_buffer(self, timeout=2000):
        """Retrieve a buffer from stream (blocking)

        Args:
            timeout: timeout in milliseconds

        Returns:
            Buffer object or None on timeout/error
        """
        if not self._handle:
            return None

        buf_handle = ctypes.c_void_p()
        result = bindings.StreamRetrieveBuffer(self._handle, buf_handle, timeout)

        if result == -1:
            # Timeout
            return None
        elif result != 0:
            # Error
            return None

        if not buf_handle.value:
            return None

        return Buffer(buf_handle.value)

    def queue_buffer(self, buffer):
        """Return buffer to stream"""
        if not self._handle or not buffer:
            return False
        result = bindings.StreamQueueBuffer(self._handle, buffer.handle) == 0
        if result:
            buffer.mark_queued()
        return result

    def get_stats(self):
        """Get stream statistics

        Returns:
            tuple: (fps, frame_count, error_frame_count, bandwidth)
        """
        fps = ctypes.c_double()
        frame_count = ctypes.c_uint64()
        error_count = ctypes.c_uint64()
        bandwidth = ctypes.c_double()

        if self._handle:
            bindings.StreamGetStats(self._handle, fps, frame_count, error_count, bandwidth)

        return (fps.value, frame_count.value, error_count.value, bandwidth.value)

    def close(self):
        """Close the stream"""
        if self._device_handle:
            bindings.DeviceCloseStream(self._device_handle)
            self._handle = None

    def __del__(self):
        self.close()
