// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"

void Workbench::bindEvents() {
  w.setObjectName("window");
  theme();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  QObject::connect(app.styleHints(), &QStyleHints::colorSchemeChanged, &w,
                   [&] { QTimer::singleShot(0, &w, [this] { theme(); }); });
#endif
  translate();
  QObject::connect(&toolGame, &QComboBox::currentIndexChanged, [this] { refresh(); });
  QObject::connect(&dummyName, &QLineEdit::textChanged, [this] { refresh(); });
  QObject::connect(&n, &QSpinBox::valueChanged, [this] { refresh(); });
  QObject::connect(&language, &QComboBox::currentIndexChanged, [this] { translate(); });
  QObject::connect(&groups, &QTabBar::currentChanged, [&](int index) {
    if (index == 3) {
      QSignalBlocker guard(&n);
      n.setValue(1);
    }
    fillTools(0);
  });
  QObject::connect(&fillMode, &QComboBox::currentIndexChanged, [this] { refresh(); });
  QObject::connect(&sw.mode, &QButtonGroup::idClicked, [this] { refresh(); });
  QObject::connect(&sw.choice, &QButtonGroup::idClicked, [this] { refresh(); });
  QObject::connect(&sw.reverse, &QCheckBox::toggled, [this] { refresh(); });
  QObject::connect(&actions, &QListWidget::currentRowChanged, [&] {
    n.setValue(tool() == 22 || tool() == 23 ? 1 : 131072);
    refresh();
  });
  QObject::connect(&tabs, &QTabBar::currentChanged, [this] { refresh(); });
  QObject::connect(&direction, &QButtonGroup::idClicked, [this] { refresh(); });
  QObject::connect(&zipFormat, &QComboBox::currentIndexChanged, [this] { refresh(); });
  QObject::connect(&targets, &QButtonGroup::idClicked, [this] { refresh(); });
  QObject::connect(&manual, &QCheckBox::toggled, [&](bool on) {
    if (on && dirs[0].isChecked())
      dirs[2].setChecked(true);
    if (!on)
      dirs[0].setChecked(true);
    refresh();
  });
  for (auto &c : checks)
    QObject::connect(&c, &QCheckBox::toggled, [this] { refresh(); });
  QObject::connect(&table, &QTableWidget::itemSelectionChanged, [this] { refresh(); });
  redraw = [&] {
    QSignalBlocker guard(&table);
    auto rows = selected();
    for (int i = 0; i < items.size(); i++)
      paint(i);
    for (int i : rows)
      table.setRangeSelected(QTableWidgetSelectionRange(i, 0, i, table.columnCount() - 1),
                             true);
  };
  QObject::connect(&language, &QComboBox::currentIndexChanged, redraw);
  w.receive = [this](QStringList paths) { load(paths); };
  for (auto b : {&add, &bios})
    QObject::connect(b, &QPushButton::clicked,
                     [&] { load(QFileDialog::getOpenFileNames(&w)); });
  QObject::connect(&folder, &QPushButton::clicked, [&] {
    auto p = QFileDialog::getExistingDirectory(&w);
    if (!p.isEmpty())
      load({p});
  });
  QObject::connect(&clear, &QPushButton::clicked, [&] {
    QSignalBlocker guard(&table);
    items.clear();
    plan = {};
    table.setRowCount(0);
    identify();
    refresh();
  });
  for (auto b : {&up, &down})
    QObject::connect(b, &QPushButton::clicked, [&, b] {
      int i = table.currentRow(), j = i + (b == &up ? -1 : 1);
      if (i < 0 || j < 0 || j >= items.size())
        return;
      QSignalBlocker guard(&table);
      items.swapItemsAt(i, j);
      paint(i);
      paint(j);
      table.selectRow(j);
      refresh();
    });
  add.setShortcut(QKeySequence::Open);
  auto del = new QShortcut(QKeySequence::Delete, &table);
  del->setContext(Qt::WidgetWithChildrenShortcut);
  QObject::connect(del, &QShortcut::activated, [this] { removeRows(); });
  table.moveRows = [&](int at) {
    auto rows = selected();
    if (rows.isEmpty() || at < 0 || at > items.size())
      return;
    QSignalBlocker guard(&table);
    Items moved;
    for (int i : rows) {
      moved << items[i];
    }
    int start = at;
    for (auto it = rows.crbegin(); it != rows.crend(); ++it) {
      if (*it < at)
        --start;
      items.removeAt(*it);
    }
    table.clearSelection();
    for (int i = 0; i < moved.size(); i++)
      items.insert(start + i, moved[i]);
    for (int i = 0; i < items.size(); i++)
      paint(i);
    table.setCurrentCell(start, 0, QItemSelectionModel::NoUpdate);
    table.setRangeSelected(
        QTableWidgetSelectionRange(start, 0, start + moved.size() - 1, table.columnCount() - 1),
        true);
    refresh();
  };
  QObject::connect(&table, &QTableWidget::cellDoubleClicked,
                   [&](int row, int) { fileDetails(&w, items.at(row), db); });
  table.setContextMenuPolicy(Qt::CustomContextMenu);
  QObject::connect(&table, &QWidget::customContextMenuRequested, [&](QPoint pos) {
    int row = table.rowAt(pos.y());
    if (row < 0)
      return;
    if (!table.item(row, 0)->isSelected())
      table.selectRow(row);
    auto x = items.at(row);
    QMenu menu(&w);
    auto details = menu.addAction(tr4(msg::kDetails));
    auto copy = tr4(msg::kCopy2);
    auto c = menu.addAction(copy + "CRC32"), s = menu.addAction(copy + "SHA-1"),
         m = menu.addAction(copy + "MD5");
    menu.addSeparator();
    auto all = menu.addAction(tr4(msg::kSelectAll) + "\tCtrl+A");
    auto remove = menu.addAction(tr4(msg::kRemoveFromList) + "\tDelete");
    auto choice = menu.exec(table.viewport()->mapToGlobal(pos));
    if (choice == details)
      fileDetails(&w, x, db);
    else if (choice == all)
      table.selectAll();
    else if (choice == remove)
      removeRows();
    else if (choice == c || choice == s || choice == m)
      app.clipboard()->setText(
          choice == c ? x.crc32
          : choice == s
              ? x.sha1
              : QString::fromLatin1(
                    QCryptographicHash::hash(x.data, QCryptographicHash::Md5).toHex()));
  });
  QObject::connect(&settings, &QPushButton::clicked, [&] {
    QMenu menu(&w);
    QStringList names = {tr4(msg::kSystemTheme), tr4(msg::kLight), tr4(msg::kDark)};
    for (int i = 0; i < 3; i++) {
      auto option = menu.addAction(names[i]);
      option->setCheckable(true);
      option->setChecked(i == style);
      QObject::connect(option, &QAction::triggered, [&, i] {
        style = i;
        theme();
      });
    }
    menu.addSeparator();
    auto reset = menu.addAction(tr4(msg::kResetPreferences));
    if (menu.exec(settings.mapToGlobal(QPoint(0, settings.height()))) == reset &&
        QMessageBox::question(&w, "NRT", tr4(msg::kResetLanguageThemeWindowSizeAndOutput),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) == QMessageBox::Yes) {
      style = 0;
      theme();
      language.setCurrentIndex(0);
      path.clear();
      w.showNormal();
      w.resize(1120, 800);
    }
  });
  QObject::connect(&log, &QPlainTextEdit::textChanged,
                   [&] { saveLog.setEnabled(!log.toPlainText().isEmpty()); });
  QObject::connect(&saveLog, &QPushButton::clicked, [&] {
    auto file = QFileDialog::getSaveFileName(
        &w, saveLog.text(),
        "NRT-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") + ".txt",
        "Text (*.txt)", nullptr, QFileDialog::DontConfirmOverwrite);
    if (file.isEmpty())
      return;
    if (!exportLog(file))
      QMessageBox::warning(&w, "NRT", tr4(msg::kChooseANewWritableFilename));
    else
      notify(file, 0);
  });
  QObject::connect(&browse, &QPushButton::clicked, [this] { pick(); });
  QObject::connect(&reveal, &QPushButton::clicked,
                   [&] { QDesktopServices::openUrl(QUrl::fromLocalFile(last)); });
  QObject::connect(&run, &QPushButton::clicked, [this] { execute(); });
}
