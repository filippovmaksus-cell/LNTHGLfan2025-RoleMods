#ifndef STYLEHELPER_H
#define STYLEHELPER_H

#include <QString>

namespace StyleHelper {
    inline QString getStyleSheet() {
        return R"(
            /* Global Application Styles */
            QWidget {
                background-color: #1a1a1a;
                color: #ffffff;
                font-family: 'Segoe UI', Arial, sans-serif;
                font-size: 13px;
            }

            /* Main Window Headers */
            QHeaderView::section {
                background-color: #222222;
                color: #ffffff;
                padding: 4px;
                border: 1px solid #111111;
            }

            /* Custom Header Top Bar */
            #HeaderFrame {
                background-color: #111111;
                border-bottom: 1px solid #2d2d2d;
            }

            /* Tab Bar Styling (Pizza Oven Style - Sleek flat tabs) */
            QTabBar::tab {
                background-color: #111111;
                color: #aaaaaa;
                padding: 10px 18px;
                margin-right: 2px;
                font-weight: bold;
                border-top-left-radius: 4px;
                border-top-right-radius: 4px;
            }
            QTabBar::tab:hover {
                background-color: #222222;
                color: #ffffff;
            }
            QTabBar::tab:selected {
                background-color: #2a2a2a;
                color: #ffffff;
                border-bottom: 2px solid #ff4500; /* Pizza Oven orange-red accent */
            }

            /* Top control buttons & Pagination buttons */
            QPushButton {
                background-color: #2e2e2e;
                color: #ffffff;
                border: 1px solid #404040;
                border-radius: 4px;
                padding: 8px 16px;
                font-weight: 600;
            }
            QPushButton:hover {
                background-color: #3e3e3e;
                border: 1px solid #555555;
            }
            QPushButton:pressed {
                background-color: #242424;
            }
            QPushButton:disabled {
                background-color: #1c1c1c;
                color: #666666;
                border: 1px solid #2c2c2c;
            }

            /* Inputs and ComboBoxes */
            QLineEdit {
                background-color: #151515;
                color: #ffffff;
                border: 1px solid #333333;
                border-radius: 4px;
                padding: 6px 10px;
            }
            QLineEdit:focus {
                border: 1px solid #ff4500;
            }

            QComboBox {
                background-color: #2a2a2a;
                color: #ffffff;
                border: 1px solid #404040;
                border-radius: 4px;
                padding: 5px 20px 5px 10px;
            }
            QComboBox:hover {
                background-color: #353535;
            }
            QComboBox::drop-down {
                subcontrol-origin: padding;
                subcontrol-position: top right;
                width: 15px;
                border-left-width: 0px;
            }

            /* Custom Panels */
            QFrame#DropZone {
                background-color: #0c0c0c;
                border: 2px dashed #444444;
                border-radius: 8px;
            }
            QFrame#DropZone[dragActive="true"] {
                border: 2px dashed #ff4500;
                background-color: #15100d;
            }

            /* Logs console at bottom */
            QTextEdit#LogConsole {
                background-color: #0c0c0c;
                color: #2cc030; /* Matrix Terminal Green */
                font-family: 'Consolas', 'Courier New', monospace;
                font-size: 12px;
                border: 1px solid #2d2d2d;
                border-radius: 4px;
            }

            /* Sidebar panels */
            QFrame#SidebarPanel {
                background-color: #222222;
                border: 1px solid #2d2d2d;
                border-radius: 6px;
            }

            /* Scroll Area */
            QScrollArea {
                border: none;
                background-color: transparent;
            }
            QScrollBar:vertical {
                border: none;
                background-color: #151515;
                width: 12px;
                margin: 0px;
            }
            QScrollBar::handle:vertical {
                background-color: #333333;
                min-height: 20px;
                border-radius: 6px;
                margin: 2px;
            }
            QScrollBar::handle:vertical:hover {
                background-color: #444444;
            }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
                height: 0px;
            }

            /* Card Styling */
            #ModCardFrame {
                background-color: #222222;
                border: 1px solid #333333;
                border-radius: 6px;
            }
            #ModCardFrame:hover {
                border: 1px solid #555555;
            }
            #ModCardFrame[selected="true"] {
                border: 2px solid #007acc;
                background-color: #1a2636;
            }
        )";
    }
}

#endif // STYLEHELPER_H
