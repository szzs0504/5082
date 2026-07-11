# control_panel.py
# 控制面板 - 设备连接、参数调节、采集控制

from PyQt5.QtWidgets import (QWidget, QVBoxLayout, QHBoxLayout, QPushButton,
                              QListWidget, QLabel, QSpinBox, QDoubleSpinBox,
                              QComboBox, QRadioButton, QButtonGroup, QLineEdit,
                              QGroupBox, QFormLayout, QFileDialog, QProgressBar)
from PyQt5.QtCore import pyqtSignal, Qt


class ControlPanel(QWidget):
    """控制面板：设备连接、参数调节、采集控制"""

    # 信号
    refresh_clicked = pyqtSignal()
    connect_clicked = pyqtSignal()
    disconnect_clicked = pyqtSignal()
    realtime_clicked = pyqtSignal()  # 实时采集
    save_n_clicked = pyqtSignal()  # 保存N帧
    stop_clicked = pyqtSignal()
    device_selected = pyqtSignal(int)  # 设备索引

    # 参数变化信号
    exposure_changed = pyqtSignal(float)  # 曝光时间
    gain_mode_changed = pyqtSignal(str)  # LCG 或 HCG
    gain_level_changed = pyqtSignal(str)  # GainX1-GainX8
    pixel_format_changed = pyqtSignal(str)  # Mono12 或 Mono14
    frame_rate_changed = pyqtSignal(float)  # 帧率

    def __init__(self, parent=None):
        super().__init__(parent)

        self._device_list = []
        self._connected = False
        self._capturing = False
        self._capturing_n = False  # 保存N帧状态
        self._realtime_mode = False  # 实时采集模式状态

        self._init_ui()

    def _init_ui(self):
        """初始化UI组件"""
        layout = QVBoxLayout(self)

        # ========== 设备区域 ==========
        device_group = QGroupBox("设备")
        device_layout = QVBoxLayout()
        device_layout.setSpacing(2)
        device_layout.setContentsMargins(5, 3, 5, 3)

        # 刷新按钮
        self.btn_refresh = QPushButton("刷新设备")
        self.btn_refresh.clicked.connect(self.refresh_clicked.emit)
        device_layout.addWidget(self.btn_refresh)

        # 设备列表
        device_layout.addWidget(QLabel("设备列表:"))
        self.list_devices = QListWidget()
        self.list_devices.itemClicked.connect(self._on_device_selected)
        self.list_devices.setFixedHeight(34)  # 固定设备列表高度为15%
        device_layout.addWidget(self.list_devices)

        # 连接/断开按钮
        btn_connect_layout = QHBoxLayout()
        self.btn_connect = QPushButton("连接")
        self.btn_connect.clicked.connect(self.connect_clicked.emit)
        self.btn_disconnect = QPushButton("断开")
        self.btn_disconnect.clicked.connect(self.disconnect_clicked.emit)
        self.btn_disconnect.setEnabled(False)
        btn_connect_layout.addWidget(self.btn_connect)
        btn_connect_layout.addWidget(self.btn_disconnect)
        device_layout.addLayout(btn_connect_layout)

        device_group.setLayout(device_layout)
        device_group.setFixedHeight(110)  # 固定设备区域高度为15%
        layout.addWidget(device_group)

        # ========== 参数区域 ==========
        param_group = QGroupBox("参数设置")
        param_layout = QFormLayout()

        # 曝光时间
        self.spin_exposure = QDoubleSpinBox()
        self.spin_exposure.setRange(0.001, 10000)
        self.spin_exposure.setValue(10.0)
        self.spin_exposure.setSuffix(" ms")
        self.spin_exposure.valueChanged.connect(self._on_exposure_changed)
        self.spin_exposure.setEnabled(False)
        param_layout.addRow("曝光时间:", self.spin_exposure)

        # 增益模式 (LCG/HCG)
        gain_mode_layout = QHBoxLayout()
        self.gain_group = QButtonGroup()
        self.radio_lcg = QRadioButton("LCG (低增益)")
        self.radio_hcg = QRadioButton("HCG (高增益)")
        self.gain_group.addButton(self.radio_lcg, 0)
        self.gain_group.addButton(self.radio_hcg, 1)
        self.radio_lcg.setChecked(True)
        self.radio_hcg.setEnabled(False)
        self.radio_lcg.setEnabled(False)
        self.gain_group.buttonClicked[int].connect(self._on_gain_mode_changed)
        gain_mode_layout.addWidget(self.radio_lcg)
        gain_mode_layout.addWidget(self.radio_hcg)
        gain_mode_layout.addStretch()
        param_layout.addRow("增益模式:", gain_mode_layout)

        # 增益档位
        self.combo_gain_level = QComboBox()
        self.combo_gain_level.addItems(["GainX1", "GainX2", "GainX3", "GainX4",
                                         "GainX5", "GainX6", "GainX7", "GainX8"])
        self.combo_gain_level.setEnabled(False)
        self.combo_gain_level.currentTextChanged.connect(self._on_gain_level_changed)
        param_layout.addRow("增益档位:", self.combo_gain_level)

        # 像素格式
        self.combo_pixel_format = QComboBox()
        self.combo_pixel_format.addItems(["Mono12", "Mono14"])
        self.combo_pixel_format.setEnabled(False)
        self.combo_pixel_format.currentTextChanged.connect(self._on_pixel_format_changed)
        param_layout.addRow("像素格式:", self.combo_pixel_format)

        # 帧率（实时采集模式）
        self.spin_frame_rate = QDoubleSpinBox()
        self.spin_frame_rate.setRange(1.0, 1000.0)
        self.spin_frame_rate.setValue(30.0)
        self.spin_frame_rate.setSuffix(" Hz")
        self.spin_frame_rate.setEnabled(False)
        self.spin_frame_rate.valueChanged.connect(self._on_frame_rate_changed)
        param_layout.addRow("帧率:", self.spin_frame_rate)

        # 帧率上限提示
        self.label_fps_limit = QLabel("最大帧率取决于曝光时间")
        self.label_fps_limit.setStyleSheet("color: gray; font-size: 10px;")
        param_layout.addRow("", self.label_fps_limit)

        param_group.setLayout(param_layout)
        layout.addWidget(param_group)

        # ========== 采集区域 ==========
        acq_group = QGroupBox("图像采集")
        acq_layout = QVBoxLayout()

        # 3个采集按钮（实时采集、保存N帧、停止）
        btn_layout = QHBoxLayout()
        self.btn_realtime = QPushButton("实时采集")
        self.btn_save_n = QPushButton("保存N帧")
        self.btn_stop = QPushButton("停止")
        self.btn_realtime.clicked.connect(self.realtime_clicked.emit)
        self.btn_save_n.clicked.connect(self.save_n_clicked.emit)
        self.btn_stop.clicked.connect(self.stop_clicked.emit)
        self.btn_stop.setEnabled(False)
        self.btn_realtime.setEnabled(False)
        self.btn_save_n.setEnabled(False)
        btn_layout.addWidget(self.btn_realtime)
        btn_layout.addWidget(self.btn_save_n)
        btn_layout.addWidget(self.btn_stop)
        acq_layout.addLayout(btn_layout)

        # 采集数量（N帧采集时使用）
        count_layout = QHBoxLayout()
        count_layout.addWidget(QLabel("采集数量:"))
        self.spin_capture_count = QSpinBox()
        self.spin_capture_count.setRange(1, 10000)
        self.spin_capture_count.setValue(10)
        count_layout.addWidget(self.spin_capture_count)
        count_layout.addStretch()
        acq_layout.addLayout(count_layout)

        # 采集进度条（采集N帧时使用）
        progress_layout = QVBoxLayout()
        self.progress_bar = QProgressBar()
        self.progress_bar.setRange(0, 100)
        self.progress_bar.setValue(0)
        self.progress_bar.setTextVisible(True)
        self.progress_bar.setFormat("%v/%m")  # %v=当前值, %m=最大值
        self.progress_bar.setStyleSheet("""
            QProgressBar {
                border: 1px solid #999;
                border-radius: 3px;
                text-align: center;
                height: 20px;
            }
            QProgressBar::chunk {
                background-color: #4CAF50;
            }
        """)
        self.progress_bar.setVisible(False)  # 默认隐藏
        progress_layout.addWidget(self.progress_bar)
        acq_layout.addLayout(progress_layout)

        # 保存路径
        path_layout = QHBoxLayout()
        path_layout.addWidget(QLabel("保存路径:"))
        self.edit_save_path = QLineEdit()
        self.edit_save_path.setText("./capture")
        path_layout.addWidget(self.edit_save_path)
        self.btn_browse = QPushButton("浏览...")
        self.btn_browse.clicked.connect(self._on_browse)
        path_layout.addWidget(self.btn_browse)
        acq_layout.addLayout(path_layout)

        acq_group.setLayout(acq_layout)
        layout.addWidget(acq_group)

        layout.addStretch()

    def _on_device_selected(self, item):
        """处理设备选择"""
        index = self.list_devices.row(item)
        self.device_selected.emit(index)

    def _on_exposure_changed(self, value):
        """处理曝光时间变化"""
        self.exposure_changed.emit(value)

    def _on_gain_mode_changed(self, id):
        """处理增益模式变化"""
        mode = "LCG" if id == 0 else "HCG"
        self.gain_mode_changed.emit(mode)

    def _on_gain_level_changed(self, text):
        """处理增益档位变化"""
        self.gain_level_changed.emit(text)

    def _on_pixel_format_changed(self, text):
        """处理像素格式变化"""
        print(f"[CONTROL] _on_pixel_format_changed: {text}")
        self.pixel_format_changed.emit(text)

    def _on_frame_rate_changed(self, value):
        """处理帧率变化"""
        self.frame_rate_changed.emit(value)

    def _on_browse(self):
        """浏览保存目录"""
        path = QFileDialog.getExistingDirectory(self, "选择保存目录")
        if path:
            self.edit_save_path.setText(path)

    # 更新UI状态的方法

    def set_devices(self, devices):
        """更新设备列表"""
        self.list_devices.clear()
        self._device_list = devices
        for name in devices:
            self.list_devices.addItem(name)

    def set_connected(self, connected):
        """设置连接状态"""
        self._connected = connected
        self.btn_connect.setEnabled(not connected)
        self.btn_disconnect.setEnabled(connected)

        # 启用/禁用采集按钮
        self.btn_realtime.setEnabled(connected)
        # 保存N帧按钮由set_realtime_mode控制

        # 启用/禁用参数控制
        self.spin_exposure.setEnabled(connected)
        self.radio_lcg.setEnabled(connected)
        self.radio_hcg.setEnabled(False)  # 由像素格式控制，不由连接状态控制
        self.combo_gain_level.setEnabled(False)  # 由像素格式控制，不由连接状态控制
        self.combo_pixel_format.setEnabled(connected)
        self.spin_frame_rate.setEnabled(connected)

    def set_pixel_format_enabled(self, enabled):
        """设置像素格式下拉框启用状态"""
        self.combo_pixel_format.setEnabled(enabled and self._connected)

    def set_capturing(self, capturing):
        """设置采集状态"""
        self._capturing = capturing
        # 采集时禁用所有采集按钮，只启用停止
        self.btn_realtime.setEnabled(not capturing and self._connected)
        self.btn_stop.setEnabled(capturing)
        self.list_devices.setEnabled(not capturing)
        self.btn_refresh.setEnabled(not capturing)
        # 采集时禁用像素格式切换
        self.combo_pixel_format.setEnabled(not capturing and self._connected)
        # 采集时禁用增益模式切换（LCG/HCG必须在停止采集时切换）
        self.radio_lcg.setEnabled(not capturing and self._connected)
        # HCG还需要检查HCG模式是否可用（由像素格式决定）
        if self.radio_hcg.isEnabled():
            self.radio_hcg.setEnabled(not capturing)
        # 采集时可切换增益档位（GainX1-GainX8可在采集过程中切换）
        # 保持增益档位在采集前的启用状态不变（由set_gain_level_enabled控制）
        # 注意：combo_gain_level的状态由set_gain_level_enabled单独管理，不在这里改变

    def set_realtime_mode(self, enabled):
        """设置实时采集模式状态 - 保存N帧按钮只在实时采集中启用

        Args:
            enabled: True=实时采集中, False=未在实时采集
        """
        self._realtime_mode = enabled
        # 保存N帧按钮: 实时采集中启用，非实时采集时禁用
        # 保存N帧进行中(_capturing_n)时也要禁用
        self.btn_save_n.setEnabled(enabled and self._connected and not self._capturing_n)

    def set_capturing_n(self, capturing):
        """设置保存N帧状态 - 保存过程中禁用保存N帧按钮"""
        self._capturing_n = capturing
        # 保存N帧进行中时禁用按钮
        self.btn_save_n.setEnabled(self._realtime_mode and self._connected and not capturing)

    def show_progress(self, total):
        """显示进度条并设置总数

        Args:
            total: 总帧数
        """
        self.progress_bar.setVisible(True)
        self.progress_bar.setRange(0, total)
        self.progress_bar.setValue(0)
        # format "%v/%m" 会自动显示 "当前值/总值"

    def update_progress(self, current):
        """更新进度条当前值

        Args:
            current: 当前已采集帧数
        """
        total = self.progress_bar.maximum()
        self.progress_bar.setValue(current)
        self.progress_bar.setFormat(f"{current}/{total}")

    def hide_progress(self):
        """隐藏进度条"""
        self.progress_bar.setVisible(False)

    def set_exposure_range(self, min_val, max_val):
        """设置曝光时间范围"""
        self.spin_exposure.setRange(min_val, max_val)

    def set_exposure_value(self, value):
        """设置曝光时间值"""
        self.spin_exposure.setValue(value)

    def set_gain_mode(self, mode):
        """设置增益模式"""
        if mode == "LCG":
            self.radio_lcg.setChecked(True)
        else:
            self.radio_hcg.setChecked(True)

    def set_hcg_enabled(self, enabled):
        """设置HCG模式是否可用 - 需考虑采集状态（采集时禁用）"""
        # 采集时强制禁用，即使 available=True
        self.radio_hcg.setEnabled(enabled and not self._capturing)
        if not enabled:
            # 如果HCG不可用，自动切换到LCG
            if self.radio_hcg.isChecked():
                self.radio_lcg.setChecked(True)

    def set_gain_level(self, level):
        """设置增益档位"""
        if level in ["GainX1", "GainX2", "GainX3", "GainX4",
                     "GainX5", "GainX6", "GainX7", "GainX8"]:
            self.combo_gain_level.setCurrentText(level)

    def set_gain_level_enabled(self, enabled):
        """设置增益档位是否可用"""
        self.combo_gain_level.setEnabled(enabled)
        if not enabled:
            # 禁用时重置为 GainX1
            self.combo_gain_level.setCurrentText("GainX1")

    def set_pixel_format(self, fmt):
        """设置像素格式"""
        if fmt in ["Mono12", "Mono14"]:
            self.combo_pixel_format.setCurrentText(fmt)

    def set_frame_rate_range(self, min_val, max_val):
        """设置帧率范围"""
        self.spin_frame_rate.setRange(min_val, max_val)

    def set_frame_rate_value(self, value):
        """设置帧率值"""
        self.spin_frame_rate.setValue(value)

    def set_max_frame_rate(self, max_fps):
        """设置最大帧率提示（根据曝光时间计算）"""
        self.label_fps_limit.setText(f"当前曝光下最大帧率: {max_fps:.1f} Hz")

    def get_frame_rate(self):
        """获取帧率值"""
        return self.spin_frame_rate.value()

    def get_save_path(self):
        """获取保存目录"""
        return self.edit_save_path.text()

    def get_capture_count(self):
        """获取采集数量"""
        return self.spin_capture_count.value()
