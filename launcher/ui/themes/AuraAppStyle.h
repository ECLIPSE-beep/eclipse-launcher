// SPDX-License-Identifier: GPL-3.0-only
#pragma once

/// For all the regular windows and menus. See AuraColors::expand() for the names.
inline constexpr const char* AURA_APP_STYLE_SHEET = R"(
QLabel, QPushButton, QToolButton, QCheckBox, QRadioButton, QComboBox, QLineEdit, QGroupBox, QTabBar, QMenu, QMenuBar, QHeaderView, QTreeView,
QListView, QTableView, QTextBrowser, QProgressBar, QToolTip, QAbstractSpinBox, QStatusBar { font-family: "Nunito"; }

QToolTip { background: $raised$; color: $text$; border: 1px solid $hover$; padding: 5px 8px; }

QMenu { background: $card$; color: $text$; border: 1px solid $hover$; padding: 6px; }
QMenu::item { padding: 7px 26px 7px 12px; border-radius: 5px; }
QMenu::icon { padding-left: 8px; }
QMenu::item:selected { background: $accent$; color: $onAccent$; }
QMenu::item:disabled { color: $faint$; background: transparent; }
QMenu::separator { height: 1px; background: $hover$; margin: 5px 6px; }
QMenuBar { background: $window$; color: $text$; }
QMenuBar::item { padding: 6px 10px; border-radius: 5px; background: transparent; }
QMenuBar::item:selected { background: $hover$; }

QPushButton { background: $raised$; color: $text$; border: 1px solid transparent; border-radius: 6px; padding: 7px 14px; font-weight: 700; }
QPushButton:hover { background: $hover$; }
QPushButton:focus { border: 1px solid $accent$; }
QPushButton:default { background: $accent$; color: $onAccent$; }
QPushButton:default:hover { background: $accentHover$; }
QPushButton:pressed, QPushButton:checked { background: $accentPress$; color: $onAccent$; }
QPushButton:disabled { background: $card$; color: $faint$; }
QPushButton::menu-indicator { image: url(:/aura/chevron.svg); width: 12px; height: 12px; subcontrol-position: right center; right: 8px; }

QToolButton { background: transparent; color: $text$; border: 1px solid transparent; border-radius: 6px; padding: 5px; }
QToolButton:hover { background: $hover$; }
QToolButton:pressed, QToolButton:checked { background: $accentSoftHover$; }
QToolButton:disabled { color: $faint$; }
QToolButton[popupMode="1"] { padding-right: 20px; }
QToolButton::menu-button { border: none; width: 18px; border-radius: 6px; }
QToolButton::menu-arrow { image: url(:/aura/chevron.svg); width: 11px; height: 11px; }

QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser {
    background: $raised$; color: $text$; border: 1px solid transparent; border-radius: 6px;
    selection-background-color: $accent$; selection-color: $onAccent$;
}
QLineEdit { padding: 6px 9px; }
QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus { border: 1px solid $accent$; }
QLineEdit:disabled, QPlainTextEdit:disabled { color: $faint$; background: $card$; }
QAbstractSpinBox QLineEdit, QComboBox QLineEdit { padding: 0; border: none; background: transparent; }

QComboBox { background: $raised$; color: $text$; border: 1px solid transparent; border-radius: 6px; padding: 6px 10px; }
QComboBox:hover { background: $hover$; }
QComboBox:focus { border: 1px solid $accent$; }
QComboBox:disabled { color: $faint$; background: $card$; }
QComboBox::drop-down { border: none; width: 26px; }
QComboBox::down-arrow { image: url(:/aura/chevron.svg); width: 13px; height: 13px; }
QComboBox QAbstractItemView { background: $raised$; color: $text$; border: 1px solid $hover$; selection-background-color: $accent$; selection-color: $onAccent$; outline: none; }

QCheckBox, QRadioButton { color: $text$; spacing: 8px; }
QCheckBox:disabled, QRadioButton:disabled { color: $faint$; }
QCheckBox::indicator, QRadioButton::indicator, QGroupBox::indicator { width: 16px; height: 16px; background: $hover$; border: 1px solid $faint$; }
QCheckBox::indicator, QGroupBox::indicator { border-radius: 4px; }
QRadioButton::indicator { border-radius: 9px; }
QCheckBox::indicator:checked, QRadioButton::indicator:checked, QGroupBox::indicator:checked { background: $accent$; border: 1px solid $accent$; image: url(:/aura/check.svg); }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { background: $card$; border: 1px solid $hover$; }
QAbstractItemView::indicator { width: 15px; height: 15px; background: $hover$; border: 1px solid $faint$; border-radius: 4px; }
QAbstractItemView::indicator:checked { background: $accent$; border: 1px solid $accent$; image: url(:/aura/check.svg); }

QGroupBox { background: $card$; border: none; border-radius: 8px; margin-top: 24px; padding: 10px 8px 8px 8px; font-weight: 700; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 2px; top: 2px; color: $text$; padding: 0 4px; }

QTabWidget::pane { border: none; background: transparent; }
QTabBar::tab { background: transparent; color: $dim$; padding: 8px 14px; border-bottom: 2px solid transparent; font-weight: 700; }
QTabBar::tab:hover { color: $text$; }
QTabBar::tab:selected { color: $text$; border-bottom: 2px solid $accent$; }

QTreeView, QListView, QTableView { background: $card$; alternate-background-color: $raised$; color: $text$; border: none; border-radius: 8px; outline: none; }
QTreeView::item:selected, QListView::item:selected, QTableView::item:selected { background: $accent$; color: $onAccent$; }
QTreeView::item:hover:!selected, QListView::item:hover:!selected, QTableView::item:hover:!selected { background: $hover$; }
QHeaderView { background: $raised$; border: none; }
QHeaderView::section { background: $raised$; color: $dim$; border: none; padding: 6px 8px; font-weight: 700; }
QHeaderView::down-arrow { image: url(:/aura/chevron.svg); width: 10px; height: 10px; }
QTableCornerButton::section { background: $raised$; border: none; }

QScrollArea { border: none; background: transparent; }
QScrollBar { background: transparent; border: none; margin: 0; }
QScrollBar:vertical { width: 9px; }
QScrollBar:horizontal { height: 9px; }
QScrollBar::handle { background: $faint$; border-radius: 4px; min-width: 26px; min-height: 26px; margin: 1px; }
QScrollBar::handle:hover { background: $accent$; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QProgressBar { background: $raised$; color: $text$; border: none; border-radius: 6px; text-align: center; }
QProgressBar::chunk { background: $accent$; border-radius: 6px; }
QSlider::groove:horizontal { background: $hover$; height: 3px; border-radius: 1px; }
QSlider::handle:horizontal { background: $accent$; width: 16px; height: 16px; margin: -7px 0; border-radius: 8px; }
QSplitter::handle { background: transparent; }
QToolBar { background: $card$; border: none; border-radius: 8px; spacing: 3px; padding: 5px; }
QToolBar::separator { background: $hover$; height: 1px; width: 1px; margin: 5px; }
QStatusBar { background: transparent; color: $dim$; }
QStatusBar::item { border: none; }
)";
