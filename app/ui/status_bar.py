# status_bar.py
# 状态栏组件

from PyQt5.QtWidgets import QStatusBar, QLabel
from PyQt5.QtCore import Qt


class StatusBar(QStatusBar):
    """自定义状态栏，分段显示状态信息"""

    def __init__(self, parent=None):
        super().__init__(parent)

        # 连接状态
        self.label_connection = QLabel("未连接")
        self.label_connection.setStyleSheet("color: #888;")
        self.addPermanentWidget(self.label_connection)

        # 帧计数
        self.label_frame = QLabel("帧: 0")
        self.addPermanentWidget(self.label_frame)

        # 保存计数
        self.label_saved = QLabel("已保存: 0")
        self.addPermanentWidget(self.label_saved)

        # SDK版本
        self.label_version = QLabel("SDK: --")
        self.addPermanentWidget(self.label_version)

        # 帧率
        self.label_fps = QLabel("FPS: 0.0 Hz")
        self.addPermanentWidget(self.label_fps)

        # 默认消息
        self.showMessage("就绪")

    def set_connection_status(self, connected, device_name=None):
        """更新连接状态"""
        if connected:
            if device_name:
                self.label_connection.setText(f"已连接: {device_name}")
            else:
                self.label_connection.setText("已连接")
            self.label_connection.setStyleSheet("color: #0a0;")
        else:
            self.label_connection.setText("未连接")
            self.label_connection.setStyleSheet("color: #888;")

    def set_frame_count(self, count):
        """更新帧计数"""
        self.label_frame.setText(f"帧: {count}")

    def set_saved_count(self, count):
        """更新已保存帧计数"""
        self.label_saved.setText(f"已保存: {count}")

    def set_sdk_version(self, version):
        """设置SDK版本"""
        self.label_version.setText(f"SDK: {version}")

    def set_fps(self, fps):
        """设置帧率显示"""
        self.label_fps.setText(f"FPS: {fps:.1f} Hz")

    def show_error(self, message):
        """显示错误消息"""
        self.showMessage(f"错误: {message}", 5000)
