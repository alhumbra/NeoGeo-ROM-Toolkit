// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"

void Workbench::theme() {
  bool dark =
      style == 2 || (style == 0 && app.palette().color(QPalette::Window).lightness() < 128);
  QPalette pal = app.palette();
  if (style) {
    for (auto role :
         {QPalette::Window, QPalette::Base, QPalette::Button, QPalette::AlternateBase})
      pal.setColor(role, dark ? QColor("#202b37") : QColor("#ffffff"));
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
      pal.setColor(role, dark ? QColor("#ebf1f6") : QColor("#172c42"));
  }
  w.setPalette(pal);
  w.setStyleSheet(QString(R"(
QWidget{font-size:14px;color:%1}
QWidget#window,QDialog{background:%2}
QTextBrowser,QMenu,QComboBox QAbstractItemView{background:%3;color:%1}
QMenu::item:selected{background:%7;color:%6}
QWidget#window{background:%2}
QFrame#card,QTableWidget,QListWidget,QPlainTextEdit,QLabel#empty{background:%3;border:1px solid %4;border-radius:10px}
QLabel#empty{border:2px dashed %4;font-size:16px;color:%5}

QLabel#brand{background:#116b61;color:white;border-radius:7px;font-weight:800;font-size:19px;padding:6px}
QLabel#title{font-size:17px;font-weight:700}
QLabel#muted{color:%5;font-size:12px}
QLabel#accent{color:%6;font-weight:600}
QPushButton,QComboBox,QSpinBox,QLineEdit{border:1px solid %4;background:%3;border-radius:6px;padding:6px 9px;min-height:18px}
QComboBox QLineEdit{padding:0;border:none}
QPushButton:hover,QPushButton:focus,QLineEdit:focus{border-color:%6}
QPushButton:checked,QListWidget::item:selected,QTableWidget::item:selected{background:%7;color:%6}
QPushButton:checked{border-color:%6;font-weight:600}
QPushButton#primary{background:#107567;color:white;font-weight:700;padding:11px}
QPushButton#primary:hover{background:#095c51}
QPushButton:disabled,QPushButton#primary:disabled{background:%4;color:%5}
QTabWidget::pane,QTabWidget QTabBar,QTabWidget QTabBar::tab{background:%3;border:none}
QTabBar::tab{padding:9px 13px;color:%5;font-weight:600;border-bottom:3px solid transparent}
QTabBar::tab:selected{color:%6;border-color:%6;background:%7}
QTabBar#toolGroups::tab{padding:7px 6px}
QTabBar#toolGroups::tab:selected,QListWidget#toolList::item:selected,QWidget#swapPanel QPushButton:checked{color:white;background:#7045ad;border-color:#7045ad}
QWidget#swapPanel QPushButton{padding:5px 1px;font-size:12px}
QListWidget#toolList::item{padding:0 6px;height:30px;border-radius:4px}
QListWidget#toolList::item:selected:hover{background:#644099}
QTabBar#sections::tab{border-radius:7px;margin-right:5px;padding:9px 19px;border:1px solid %4;background:%3}
QTabBar#sections::tab:hover{border-color:%6}
QTabBar#sections::tab:selected{color:white;background:#1760ad;border-color:#1760ad}
QTabBar#sections::tab:middle:selected{background:#087467;border-color:#087467}
QTabBar#sections::tab:last:selected{background:#7045ad;border-color:#7045ad}
QHeaderView::section{background:%7;color:%1;border:none;padding:8px;font-size:12px}
QTableWidget::item,QListWidget::item{padding:5px}
QListWidget::item:hover{background:%7}
)")
                      .arg(dark ? "#ebf1f6" : "#172c42", dark ? "#151d26" : "#f3f6fa",
                           dark ? "#202b37" : "#ffffff", dark ? "#394858" : "#d8e1e9",
                           dark ? "#afbdce" : "#586b80", dark ? "#68e0c6" : "#086759",
                           dark ? "#233f42" : "#e1f4ef"));
  if (redraw)
    redraw();
}

void Workbench::translate() {
  lang = language.currentIndex();
  engineCredit.setText(tr4(msg::kNeoCMCV33OriginalEngineBy));
  settings.setText(tr4(msg::kSettings));
  auditButton.setText(tr4("ROM audit|ROM監査|ROM审核|ROM檢查"));
  about.setText(tr4(msg::kAbout));
  saveLog.setText(tr4(msg::kSaveLog));
  add.setToolTip(tr4(msg::kAddInputFiles) + " (Ctrl+O)");
  clear.setToolTip(tr4(msg::kClearListOnlyFilesArePreserved));
  hash.setToolTip(tr4(msg::kShowOrHideHashColumns));
  about.setToolTip(tr4(msg::kCreditsOriginalREADMEAndLicenses));
  tabs.setTabText(0, tr4(msg::kROMConversion));
  tabs.setTabText(1, tr4(msg::kZIPConversion));
  tabs.setTabText(2, tr4(msg::kBinaryTools));
  groups.setTabText(0, tr4(msg::kBasic));
  groups.setTabText(1, "ROM");
  groups.setTabText(3, "BSwap");
  groups.setTabText(4, tr4(msg::kInspect));
  sw.translate();
  groups.setTabText(2, tr4(msg::kLayout));
  add.setText(tr4(msg::kFilesZIP));
  folder.setText(tr4(msg::kFolder));
  clear.setText(tr4(msg::kClear));
  empty.setText(tr4(msg::kDropFilesOrAZIPHere));
  table.setHorizontalHeaderLabels({tr4(msg::kFile2), "Set", "ROM", tr4(msg::kState),
                                   tr4(msg::kSize), tr4(msg::kMatch), "CRC32", "SHA-1"});
  formatLabel.setText(tr4(msg::kEncryptedOutput));
  layoutMode.setItemText(0, tr4(msg::kSingleFilePerRegion));
  layoutMode.setToolTip(tr4(msg::kUnavailableLayoutsFallBackToASingle));
  dirs[0].setText(tr4(msg::kAuto));
  dirs[1].setText(ops()[0]);
  dirs[2].setText(ops()[1]);
  manual.setText(tr4(msg::kManualSettings));
  bios.setText(tr4(msg::kBIOSCommonROMs));
  browse.setText(tr4(msg::kOutput));
  path.setPlaceholderText(tr4(msg::kChooseWhenRunning));
  reveal.setText(tr4(msg::kOpenOutput));
  logs.setText(tr4(msg::kLog));
  sz.setText(tr4(msg::kBytes));
  off.setText(tr4(msg::kOffset));
  fillMode.setItemText(2, tr4(msg::kRandom));
  capacity.setToolTip(tr4(msg::kSizePresets));
  dummyName.setPlaceholderText(tr4(msg::kFileName));
  fillTools(actions.currentRow());
}
