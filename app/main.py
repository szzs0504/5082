# main.py
# OCT 相机采集程序 - 入口点

import sys
import os

# 添加当前目录到DLL搜索路径
os.add_dll_directory(os.getcwd())

# 添加父目录到导入路径
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from PyQt5.QtWidgets import QApplication
from ui.main_window import MainWindow


def main():
    """主程序入口"""
    app = QApplication(sys.argv)

    # 设置应用程序信息
    app.setApplicationName("OCT相机采集")
    app.setOrganizationName("OCT")

    # 创建并显示主窗口
    window = MainWindow()
    window.show()

    # 运行程序
    sys.exit(app.exec_())


if __name__ == "__main__":
    main()
