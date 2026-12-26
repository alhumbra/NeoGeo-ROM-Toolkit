// NRT audit window. See NOTICE.txt.
#include "core/Audit.h"
#include "gui/Background.h"
#include "gui/Workbench.h"

void Workbench::showAudit(const QString &cacheDir) {
  using namespace audit;
  QDialog d(&w);
  d.setWindowTitle(auditButton.text());
  d.resize(960, 580);
  QVBoxLayout layout(&d);
  QHBoxLayout bar, foot;
  QComboBox source, game;
  source.setObjectName("auditSource");
  game.setObjectName("auditSet");
  source.addItem("FBNeo DAT", 2);
  source.addItem("MAME DAT", 3);
  source.addItem("WinKawaks DAT", 4);
  auto slotId = [&] { return source.currentData().toInt(); };
  QCheckBox expand;

  expand.setChecked(false);
  QPushButton import(tr4("Import DAT|DAT読込|导入 DAT|匯入 DAT")),
      remove(tr4("Unregister|登録解除|移除|移除")),
      saveZip(tr4("Rename → ZIP|リネーム → ZIP|重命名 → ZIP|重新命名 → ZIP")),
      close(tr4("Close|閉じる|关闭|關閉"));
  bar.addWidget(&source);
  bar.addWidget(&import);
  bar.addWidget(&remove);
  bar.addSpacing(12);
  bar.addWidget(&game, 1);
  layout.addLayout(&bar);
  layout.addWidget(&expand);
  QLabel info, hint;
  info.setWordWrap(true);
  hint.setWordWrap(true);
  layout.addWidget(&info);
  QTableWidget grid(0, 5);
  grid.setEditTriggers(QAbstractItemView::NoEditTriggers);
  grid.setSelectionBehavior(QAbstractItemView::SelectRows);
  grid.setHorizontalHeaderLabels(
      {tr4("Input|入力|输入|輸入"), tr4("Target|出力候補|目标|目標"),
       tr4("Status|判定|状态|狀態"), "CRC32", "SHA-1"});
  grid.horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  grid.verticalHeader()->hide();
  grid.setAlternatingRowColors(true);
  layout.addWidget(&grid);
  hint.setText(
      tr4("Only matches are copied. Missing DAT entries may be optional. Check "
          "BIOS separately. Input is "
          "unchanged.|"
          "一致分のみコピーします。DAT記載だけでは必須と断定できません。BIOSは"
          "別途確認してください。入力は変更しません。|仅复制匹配项。DAT "
          "缺项可能是可选项。请另查 BIOS。不会修改输入。|僅複製符合項。DAT "
          "缺項可能為選用。請另查 BIOS。輸入不變。"));
  layout.addWidget(&hint);
  foot.addStretch();
  foot.addWidget(&saveZip);
  foot.addWidget(&close);
  layout.addLayout(&foot);
  const char *labels[] = {
      "SHA-1 OK|SHA-1 一致|SHA-1 匹配|SHA-1 符合",
      "CRC + size|CRC・容量一致|CRC 与大小匹配|CRC 與大小符合",
      "Missing • unknown|不足・必須不明|缺少・要求未知|缺少・需求未知",
      "Required missing|必須ROM不足|缺少必需项|缺少必要項",
      "Optional|任意・未収録|可选|選用",
      "NODUMP|NODUMP|NODUMP|NODUMP",
      "Mismatch|内容不一致|不匹配|不符合",
      "Ambiguous|重複・要確認|重复|重複",
      "Not exported|出力対象外|不导出|不匯出",
      "Shared / BIOS|親セット・BIOS等|共享 / BIOS|共用 / BIOS",
      "Unsupported name|名前非対応|名称不支持|名稱不支援"};
  Catalog db;
  int count = 0, crcCount = 0;
  auto cache = [&] {
    return QDir(cacheDir.isEmpty() ? app.applicationDirPath() : cacheDir)
        .filePath("nrt-audit-" + QString::number(slotId()) + ".cache");
  };
  auto paint = [&] {
    const auto selected = game.currentText();
    auto rows = compare(db.value(selected), items);
    bool showBios = db.contains("neogeo") && !selected.isEmpty() &&
                    selected != "neogeo" && selected != "svcpcb" &&
                    selected != "svcpcba" && selected != "ms5pcb";
    expand.setVisible(showBios);
    const auto mainCount = [&]() -> int {
      if (!showBios)
        return int(rows.size());
      auto bios = compare(db.value("neogeo"), items);
      QSet<int> used;
      for (auto &b : bios)
        if (b.state == Exact || b.state == CrcOnly)
          used.insert(b.input);
      rows.removeIf([&](const Row &r) {
        return r.state == Extra && used.contains(r.input);
      });
      int mainRows = rows.size();
      expand.setText(tr4("Shared BIOS • %1 entries • excluded from "
                         "ZIP|共有BIOS・%1件（ゲームZIP対象外）|共享 BIOS・%1 "
                         "项（不导出）|共用 BIOS・%1 項（不匯出）")
                         .arg(db.value("neogeo").size()));
      if (expand.isChecked())
        for (auto b : bios)
          if (b.state != Extra) {
            b.name = "BIOS / " + b.name;
            rows.append(b);
          }
      return mainRows;
    }();
    grid.setRowCount(0);
    grid.setRowCount(rows.size());
    count = crcCount = 0;
    int i = 0;
    for (auto &r : rows) {
      bool ok = i < mainCount && (r.state == Exact || r.state == CrcOnly);
      count += ok;
      crcCount += i < mainCount && r.state == CrcOnly;
      QStringList cols = {
          r.input < 0 ? QString() : items[r.input].name, r.name,
          tr4(labels[r.state]),
          r.input < 0 ? r.spec["crc"].toString() : items[r.input].crc32,
          r.input < 0 ? r.spec["sha"].toString() : items[r.input].sha1};
      for (int j = 0; j < cols.size(); j++) {
        auto cell = new QTableWidgetItem(cols[j]);
        cell->setToolTip(Qt::convertFromPlainText(
            cols[j] + "\nDAT  " + r.spec["crc"].toString() + "  " +
            r.spec["sha"].toString() + "  " +
            QString::number(r.spec["size"].toInt())));
        if (j == 2)
          cell->setForeground(
              QColor(ok                                           ? "#178668"
                     : r.state == Required || r.state == Mismatch ? "#df5252"
                                                                  : "#bd8626"));
        grid.setItem(i, j, cell);
      }
      i++;
    }
    saveZip.setEnabled(count > 0);
    info.setText(
        db.isEmpty() ? tr4("No valid cache. Select a DAT slot and "
                           "import.|"
                           "未登録またはキャッシュ異常。DATを選んで読み込んでく"
                           "ださい。|请导入 DAT|請匯入 DAT")
        : items.isEmpty()
            ? tr4("Load files in the main window "
                  "first.|先にメイン画面でROMを読み込んでください。|"
                  "请先在主窗口加载 ROM|請先在主視窗載入 ROM")
            : tr4("%1 sets • %2 matches (%3 CRC only) • %4 rows "
                  "excluded|%1セット登録・一致 %2件（CRCのみ %3件）・除外 "
                  "%4行|%1 套・匹配 %2（仅 CRC %3）・排除 %4 行|%1 套・符合 "
                  "%2（僅 CRC %3）・排除 %4 行")
                  .arg(db.size())
                  .arg(count)
                  .arg(crcCount)
                  .arg(mainCount - count));
  };
  QObject::connect(&expand, &QCheckBox::toggled, &d, paint);
  auto refresh = [&] {
    remove.setEnabled(audit::isCache(cache()));
    db = audit::load(cache());
    QSignalBlocker block(game);
    game.clear();
    game.addItems(ranked(db, items));
    paint();
  };
  QObject::connect(&game, &QComboBox::currentIndexChanged, &d, paint);
  QObject::connect(&source, &QComboBox::currentIndexChanged, &d, refresh);
  QObject::connect(&close, &QPushButton::clicked, &d, &QDialog::reject);
  QObject::connect(&import, &QPushButton::clicked, &d, [&] {
    auto file = QFileDialog::getOpenFileName(&d, import.text(), {},
                                             "DAT (*.dat *.xml);;*");
    if (file.isEmpty())
      return;
    auto target = cache();
    QSet<QString> known;
    for (auto v : records)
      known.insert(v.toObject()["set"].toString());
    if (!background(&d, [&] {
          QFile f(file);
          need(f.open(QIODevice::ReadOnly));
          auto result = parse(f, known);
          need(audit::save(target, result));
        }))
      QMessageBox::warning(
          &d, import.text(),
          tr4("Check DAT format, encoding (XML: UTF-8 or US-ASCII), "
              "NeoGeo entries and write access. Previous data retained.|"
              "DAT形式・文字コード（XMLはUTF-8またはUS-ASCII）・NEOGEO登録・"
              "書込権限を確認してください。以前の登録は維持しました。|"
              "请检查格式、编码（XML：UTF-8或US-ASCII）、NEOGEO条目和写入权限。"
              "保留原数据。|請檢查格式、編碼（XML：UTF-8或US-ASCII）、NEOGEO條目和"
              "寫入權限。保留原資料。"));
    refresh();
  });
  QObject::connect(&remove, &QPushButton::clicked, &d, [&] {
    if (QMessageBox::question(&d, remove.text(), source.currentText() + " ?",
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) == QMessageBox::Yes) {
      if (!audit::isCache(cache()) || !QFile::remove(cache()))
        QMessageBox::warning(&d, remove.text(),
                             tr4("Failed|解除失敗|失败|失敗"));
      refresh();
    }
  });
  QObject::connect(&saveZip, &QPushButton::clicked, &d, [&] {
    auto set = game.currentText();
    auto specs = db.value(set);
    if (QMessageBox::question(&d, saveZip.text(),
                              set + ".zip\n" + info.text() + "\n" + hint.text(),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes)
      return;
    auto folder =
        QFileDialog::getExistingDirectory(&d, saveZip.text(), path.text());
    if (folder.isEmpty())
      return;
    QString result;
    if (background(&d, [&] { result = exportZip(folder, set, specs, items); }))
      QMessageBox::information(&d, saveZip.text(),
                               Qt::convertFromPlainText(result));
    else
      QMessageBox::warning(&d, saveZip.text(),
                           tr4("ZIP failed|ZIP作成失敗|ZIP 失败|ZIP 失敗"));
  });
  {
    QSignalBlocker block(source);
    source.setCurrentIndex(
        qMax(0, source.findData(cfg.value("auditSlot", 2).toInt())));
  }
  refresh();
  d.exec();
  if (!app.arguments().contains("--smoke"))
    cfg.setValue("auditSlot", slotId());
}
