// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"
#include "gui/Background.h"

void Workbench::paint(int i) {
  const auto &x = items[i];
  auto d = describe(x, db);
  int col = 0;
  for (auto v : QStringList{x.name, d.set, d.chip, d.state, capacityText(x.data.size()),
                            d.match, x.crc32, x.sha1}) {
    auto cell = new QTableWidgetItem(v);
    cell->setToolTip(QStringList{v, d.title, d.canonical, d.sources}.join("\n").trimmed());
    if (col == 5 && d.quality) {
      bool dark = w.palette().color(QPalette::Window).lightness() < 128;
      cell->setForeground(QColor(d.quality == 3  ? (dark ? "#6de2bd" : "#006450")
                                 : d.quality < 0 ? (dark ? "#ffad9e" : "#a02d18")
                                                 : (dark ? "#ffda81" : "#8a5900")));
    }
    table.setItem(i, col++, cell);
  }
}

void Workbench::notify(const QString &message, int level) {
  summary.setStyleSheet(QString("font-size:13px;font-weight:600;background:%"
                                "1;color:%2;padding:5px;border-radius:4px")
                            .arg(level == 2 ? "#ffe3df"
                                 : level    ? "#fff0c7"
                                            : "#dbf4ec",
                                 level == 2 ? "#95291b"
                                 : level    ? "#774700"
                                            : "#085a4f"));
  summary.setText(message);
}

void Workbench::error() {
  if (app.arguments().value(1).startsWith("--verify-"))
    throw 1;
  auto failed = tr4(msg::kProcessingFailed);
  notify(failed, 2);
  log.appendPlainText(failed);
  QMessageBox::warning(&w, "NRT", tr4(msg::kCheckTheInputTypeSizeOrderAnd));
}

void Workbench::load(QStringList paths) {
  QStringList list;
  for (auto p : paths) {
    if (QFileInfo(p).isDir()) {
      for (auto f : QDir(p).entryInfoList(QDir::Files | QDir::NoSymLinks, QDir::Name))
        list << f.absoluteFilePath();
    } else
      list << p;
  }
  if (list.isEmpty())
    return;
  Items added;
  qint64 remaining = 512 * MB;
  for (const auto &item : items)
    remaining -= item.data.size();
  const int remainingFiles = 1024 - int(items.size());
  if (!background(&w, [&] { added = scan(list, records, remaining, remainingFiles); }))
    return error();
  qint64 total = 0;
  for (auto &x : items)
    total += x.data.size();
  for (auto &x : added)
    total += x.data.size();
  if (total > 512 * MB)
    return error();
  QSignalBlocker lock(&table);
  int start = items.size();
  items += added;
  table.setRowCount(items.size());
  for (int i = start; i < items.size(); i++)
    paint(i);
  auto before = source;
  identify();
  if (before != source && !choices.isEmpty())
    dests[0].setChecked(true);
  refresh();
  if (tabs.currentIndex() == 2 || manual.isChecked())
    table.selectRow(start);
  refresh();
}

void Workbench::removeRows() {
  auto rows = selected();
  if (rows.isEmpty())
    return;
  QSignalBlocker guard(&table);
  for (auto it = rows.crbegin(); it != rows.crend(); ++it) {
    table.removeRow(*it);
    items.removeAt(*it);
  }
  plan = {};
  identify();
  refresh();
}

bool Workbench::exportLog(QString file) {
  return writeNewFile(file, log.toPlainText().toUtf8());
}

void Workbench::pick() {
  auto p = QFileDialog::getExistingDirectory(&w, browse.text(), path.text());
  if (!p.isEmpty())
    path.setText(p);
}

bool Workbench::ask(QString msg) {
  return QMessageBox::question(&w, "NRT", msg, QMessageBox::Yes | QMessageBox::No,
                               QMessageBox::No) == QMessageBox::Yes;
}
