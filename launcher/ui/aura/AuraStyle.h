// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace Aura {
/// See AuraColors::expand() for the names
inline constexpr const char* STYLE_SHEET = R"(
#AuraShell { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 $window$, stop:1 $windowEnd$); }
#auraTitle { color: $text$; font-size: 18px; font-weight: 800; }
#auraTabs { background: $strip$; border-radius: 8px; }
#auraTabs QPushButton {
    background: transparent; border: none; border-bottom: 3px solid transparent; border-top: 3px solid transparent;
    color: $faint$; font-size: 14px; font-weight: 800; padding: 0 4px; margin: 0 12px;
}
#auraTabs QPushButton:hover, #auraTabs QPushButton:focus { color: $dim$; }
#auraTabs QPushButton:checked { color: $text$; border-bottom: 3px solid $accent$; }
#auraIconButton, #auraCloseButton, #auraBannerButton { background: $strip$; border: none; border-radius: 5px; }
#auraIconButton:hover, #auraIconButton:focus, #auraIconButton:checked { background: $hover$; }
#auraIconButton::menu-indicator { image: none; }
#auraCloseButton { background: $accentSoft$; }
#auraCloseButton:hover, #auraCloseButton:focus { background: $accentSoftHover$; }
#auraBannerButton { background: rgba(30, 32, 36, 160); }
#auraBannerButton:hover, #auraBannerButton:focus { background: rgba(80, 84, 90, 190); }
#auraVersion { color: #e6e6e6; font-size: 18px; font-weight: 800; }
#auraInstance { color: #b4b8be; font-size: 13px; font-weight: 600; }
#auraChange { background: black; color: white; border: none; border-radius: 8px; font-size: 14px; font-weight: 800; }
#auraChange:hover, #auraChange:focus { background: #1a1a1a; }
#auraLaunch { background: $accent$; color: $onAccent$; border: none; border-radius: 7px; font-size: 15px; font-weight: 800; }
#auraLaunch:hover, #auraLaunch:focus { background: $accentHover$; }
#auraLaunch:pressed { background: $accentPress$; }
#auraLaunch:disabled { background: $accentSoftHover$; color: $dim$; }
#auraCard { background: $card$; border-radius: 8px; }
#auraPanel { background: $window$; }
#auraPanel[centered="true"] { border: 1px solid $hover$; border-radius: 10px; }
#auraLineSeparator { background: $hover$; }
#auraNewsText { background: transparent; color: $text$; border: none; font-size: 15px; }
#auraPanelTitle { color: $text$; font-size: 19px; font-weight: 900; }
#auraPageTitle { color: $text$; font-size: 16px; font-weight: 900; }
#auraHeading { color: $text$; font-size: 13px; font-weight: 900; }
#auraStrong { color: $text$; font-size: 14px; font-weight: 800; }
#auraHint { color: $dim$; font-size: 12px; font-weight: 600; }
#auraMuted { color: $dim$; font-size: 13px; font-weight: 600; }
#auraEmpty { color: $text$; font-size: 14px; font-weight: 800; }
#auraSidebar { background: $raised$; border-radius: 8px; }
#auraSidebar QWidget { background: transparent; }
#auraSidebar QGroupBox { background: transparent; margin-top: 22px; padding: 2px 0; }
#auraSidebar QPushButton { background: $card$; }
#auraSidebar #auraRedButton { background: $accent$; padding: 4px; }
#auraSidebar #auraSmallButton { background: $card$; }
#auraSidebar QCheckBox { color: $dim$; }
#auraSidebar QCheckBox:checked { color: $text$; }
#auraSidebar QCheckBox::indicator { border-radius: 8px; background: $hover$; }
#auraSidebar QCheckBox::indicator:checked { background: $accent$; }
#auraSidebar QComboBox { background: $card$; }
#auraToolStrip { background: $card$; border-radius: 8px; }
#auraRedButton { background: $accent$; color: $onAccent$; border: none; border-radius: 7px; font-size: 13px; font-weight: 800; padding: 8px 15px; }
#auraRedButton:hover, #auraRedButton:focus { background: $accentHover$; }
#auraUpdateButton { background: $accent$; color: $onAccent$; border: none; border-radius: 6px; font-size: 12px; font-weight: 800; padding: 3px 10px; }
#auraUpdateButton:hover, #auraUpdateButton:focus { background: $accentHover$; }
#auraRedButton:disabled { background: $accentSoft$; color: $dim$; }
#auraRedButton:pressed { background: $accentPress$; }
#auraGreenButton { background: $positive$; color: $onAccent$; border: none; border-radius: 7px; font-size: 14px; font-weight: 800; padding: 13px; }
#auraGreenButton:hover, #auraGreenButton:focus { background: $positiveHover$; }
#auraSmallButton { background: $raised$; color: $text$; border: none; border-radius: 6px; font-size: 13px; font-weight: 800; padding: 6px 13px; }
#auraSmallButton:hover, #auraSmallButton:focus { background: $hover$; }
#auraVersionCard { background: $card$; color: $text$; border: 1px solid transparent; border-radius: 7px; }
#auraVersionCard:hover, #auraVersionCard:focus { background: $hover$; }
#auraVersionCard:checked { border: 1px solid $accent$; }
#auraVersionCard #auraVersionName { color: $text$; font-size: 17px; font-weight: 900; }
#auraServer { background: $raised$; border: none; border-radius: 6px; }
#auraServer:hover, #auraServer:focus { background: $hover$; }
#auraServerName { color: $text$; font-size: 14px; font-weight: 800; }
#auraServerMotd { color: $text$; font-size: 11px; font-weight: 700; }
#auraServerCount { color: $text$; font-size: 12px; font-weight: 800; }
#auraFooter, #auraFooterHost QLabel { color: $dim$; font-size: 12px; font-weight: 600; }
#auraAction { background: $raised$; color: $text$; border: none; border-radius: 6px; padding: 7px 10px; font-size: 13px; font-weight: 700; }
#auraAction:hover, #auraAction:focus { background: $hover$; }
#auraAction:disabled { color: $faint$; }
#auraAction::menu-indicator { image: none; }
#auraCards { background: transparent; border: none; }
#auraLine { background: $raised$; color: $text$; border: 1px solid transparent; border-radius: 6px; padding: 0 10px; font-size: 13px; font-weight: 700; }
#auraLine:focus { border: 1px solid $accent$; }
#auraNumber { background: $raised$; color: $text$; border: 1px solid transparent; border-radius: 6px; font-size: 13px; font-weight: 700; }
#auraNumber:focus { border: 1px solid $accent$; }
#auraCombo { background: $raised$; color: $text$; border: 1px solid transparent; border-radius: 6px; padding: 6px 10px; font-size: 13px; font-weight: 700; }
#auraCombo:hover, #auraCombo:focus { border: 1px solid $hover$; }
#auraCombo::drop-down { border: none; width: 26px; }
#auraCombo::down-arrow { image: url(:/aura/chevron.svg); width: 13px; height: 13px; }
#auraCombo QAbstractItemView { background: $raised$; color: $text$; border: 1px solid $hover$; selection-background-color: $accent$; selection-color: $onAccent$; }
#auraSlider::groove:horizontal { background: $hover$; height: 2px; }
#auraSlider::handle:horizontal { background: $accent$; width: 16px; height: 16px; margin: -7px 0; border-radius: 8px; }
#auraSlider::handle:horizontal:hover, #auraSlider::handle:horizontal:focus { background: $accentHover$; }
#auraRadio { color: $dim$; font-size: 13px; font-weight: 700; spacing: 8px; }
#auraRadio:checked { color: $text$; }
#auraRadio::indicator { width: 16px; height: 16px; border-radius: 8px; background: $faint$; image: none; }
#auraRadio::indicator:checked { background: $accent$; image: url(:/aura/check.svg); }
#auraChoice { color: $faint$; border: 1px solid $hover$; border-radius: 6px; padding: 7px 10px; font-size: 13px; font-weight: 700; background: transparent; spacing: 0; }
#auraChoice:hover, #auraChoice:focus { color: $dim$; }
#auraChoice:checked { color: $accent$; border: 1px solid $accent$; }
#auraChoice::indicator { width: 0; height: 0; image: none; border: none; background: transparent; }
#auraCheck { color: $dim$; font-size: 13px; font-weight: 600; }
#auraAccount, #auraAccountRow:checked { background: $positiveSoft$; border: none; border-radius: 8px; }
#auraAccount:hover, #auraAccount:focus { background: $positiveSoftHover$; }
#auraAccountRow { background: $raised$; border: none; border-radius: 8px; }
#auraAccountRow:hover, #auraAccountRow:focus { background: $hover$; }
#auraAccountRow:checked:hover, #auraAccountRow:checked:focus { background: $positiveSoftHover$; }
#auraAccountHint { color: $dim$; font-size: 10px; font-weight: 700; }
#auraAccountName { color: $text$; font-size: 13px; font-weight: 900; }
#auraRowHint { color: $dim$; font-size: 12px; font-weight: 700; }
#auraRowCurrent { font-size: 12px; font-weight: 700; color: $positiveText$; }
#auraRowName { color: $text$; font-size: 19px; font-weight: 800; }
#auraScroll, #auraScroll > QWidget, #auraScrollContents { background: transparent; }
#auraScroll QScrollBar, #auraCards QScrollBar { background: $raised$; border: none; border-radius: 4px; }
#auraScroll QScrollBar:vertical, #auraCards QScrollBar:vertical { width: 7px; }
#auraScroll QScrollBar:horizontal, #auraCards QScrollBar:horizontal { height: 7px; }
#auraScroll QScrollBar::handle, #auraCards QScrollBar::handle { background: $faint$; border-radius: 3px; min-width: 24px; min-height: 24px; }
#auraScroll QScrollBar::add-line, #auraScroll QScrollBar::sub-line, #auraCards QScrollBar::add-line, #auraCards QScrollBar::sub-line { width: 0; height: 0; }
#auraScroll QScrollBar::add-page, #auraScroll QScrollBar::sub-page, #auraCards QScrollBar::add-page, #auraCards QScrollBar::sub-page { background: transparent; }
)";
}  // namespace Aura
