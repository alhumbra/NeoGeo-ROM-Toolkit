// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.3 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#include "desktop.h"
#include "inspect.h"
#include "svc.h"
#include "tests.h"
#include "words.h"
#include <QtConcurrent>
#include <QtWidgets>
template <class F> bool background(QWidget *w, F f) {
  QProgressDialog p(tr4("Working…|処理中…|处理中…|處理中…"), {}, 0, 0, w);
  p.setCancelButton(nullptr);
  p.setWindowFlag(Qt::WindowCloseButtonHint, false);
  p.setWindowModality(Qt::ApplicationModal);
  p.setMinimumDuration(0);
  QFutureWatcher<bool> watch;
  QEventLoop loop;
  QObject::connect(&watch, &QFutureWatcher<bool>::finished, &loop,
                   &QEventLoop::quit);
  watch.setFuture(QtConcurrent::run([&] {
    try {
      f();
      return true;
    } catch (...) {
      return false;
    }
  }));
  loop.exec();
  watch.waitForFinished();
  p.close();
  return watch.result();
}
static bool boardVerification(const QString &cmd) {
  return cmd == "--verify-svc" || cmd == "--verify-ms5" ||
         cmd == "--verify-ms5-mvs" || cmd == "--verify-wk";
}

static bool validVerification(const QString &cmd, int count) {
  if (cmd == "--verify-layouts" || cmd == "--verify-svc-tools")
    return count == 3;
  if (cmd == "--verify-roundtrip" || cmd == "--verify-rom")
    return count == 4;
  // Board conversions may include additional BIOS paths.
  return boardVerification(cmd) && count >= 4;
}

static bool matchesSma(const Parts &input, const B &plain) {
  int banks = 0;
  for (const auto &chip : input)
    if (chip.size() == MB / 4) {
      if (++banks != 1 || plain.mid(3 * MB / 4, MB / 4) != chip)
        return false;
    }
  return banks == 1;
}

int main(int argc, char **argv) {
  if (argc > 1 && B(argv[1]).startsWith("--verify")) {
    if (!validVerification(QString::fromUtf8(argv[1]), argc))
      return 4;
    for (int i = 2; i < argc; ++i)
      if (!*argv[i] || B(argv[i]).startsWith("--"))
        return 4;
  }
  if (argc > 1 && B(argv[1]) == "--test") {
    QCoreApplication t(argc, argv);
    return tests();
  }
  QApplication app(argc, argv);

  class Window : public QWidget {
  public:
    std::function<void(QStringList)> receive;
    void dragEnterEvent(QDragEnterEvent *e) override {
      if (e->mimeData()->hasUrls())
        e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e) override {
      QStringList paths;
      for (auto u : e->mimeData()->urls())
        if (u.isLocalFile())
          paths << u.toLocalFile();
      receive(paths);
      e->acceptProposedAction();
    }
  };
  QPixmap cartridge(":/credits/nrt.png");
  if (cartridge.isNull())
    return 6;
  app.setWindowIcon(QIcon(cartridge));
  Window w;
  w.setAcceptDrops(true);
  w.setWindowTitle("NeoGeo ROM Toolkit   /   0.7.4 Alpha");
  w.resize(1120, 800);
  w.setMinimumSize(960, 720);
  QFile file(app.applicationDirPath() + "/recipes.json");
  if (!file.open(QIODevice::ReadOnly))
    return 2;
  constexpr qint64 maxRecipe = 4 * MB;
  QByteArray config = file.read(maxRecipe + 1);
  if (config.size() > maxRecipe || config.size() != file.size())
    return 3;
  auto db = QJsonDocument::fromJson(config).object();
  auto records = db["roms"].toArray();
  auto games = db["games"].toObject();
  auto routes = db["zipRoutes"].toObject();
  if (records.isEmpty() || records.size() > 4096 || games.isEmpty() ||
      games.size() > 256 || routes.isEmpty())
    return 3;
  const QRegularExpression hex8(R"(\A[0-9a-fA-F]{8}\z)");
  const QRegularExpression hex40(R"(\A[0-9a-f]{40}\z)");
  for (auto it = games.constBegin(); it != games.constEnd(); ++it) {
    int id = it.key().toInt();
    if (id < 1 || id > 999 || it.key() != QString::number(id) ||
        !safeLeaf(it.value().toString()))
      return 3;
  }
  const auto keys = db["keys"].toObject();
  for (auto it = keys.constBegin(); it != keys.constEnd(); ++it)
    if (!hex8.match(it.value().toString()).hasMatch())
      return 3;
  for (const auto &v : records) {
    const auto r = v.toObject();
    const auto t = r["t"].toString(), digest = r["sha"].toString();
    if (!games.contains(QString::number(r["id"].toInt())) ||
        !safeLeaf(r["name"].toString()) || !safeLeaf(r["set"].toString()) ||
        (r.contains("wkName") && !safeLeaf(r["wkName"].toString())) ||
        t.size() != 1 || !QString("PCMVS").contains(t) ||
        r["size"].toInt() <= 0 || r["size"].toInt() > 128 * MB ||
        r["op"].toInt(-1) < 0 || r["op"].toInt() > 1 ||
        !hex8.match(r["crc"].toString()).hasMatch() ||
        !(hex40.match(digest).hasMatch() ||
          (r["sha"].isString() && digest.isEmpty() && r["wk"].toBool())))
      return 3;
  }
  const QMap<QString, QStringList> allowedRoutes{
      {"svc", {"svcpcb", "svcpcba"}}, {"svcpcb", {"svc", "svcpcba"}},
      {"svcpcba", {"svc", "svcpcb"}}, {"mslug5", {"ms5pcb"}},
      {"ms5pcb", {"mslug5"}}};
  for (auto it = routes.constBegin(); it != routes.constEnd(); ++it) {
    auto allowed = allowedRoutes.value(it.key());
    auto destinations = it.value().toArray();
    if (destinations.isEmpty() || destinations.size() > 2)
      return 3;
    for (const auto &target : destinations)
      if (!allowed.removeOne(target.toString()))
        return 3;
  }
  QSettings cfg(app.applicationDirPath() + "/NRT.ini", QSettings::IniFormat);
  if (!app.arguments().contains("--smoke"))
    w.restoreGeometry(cfg.value("geometry").toByteArray());
  auto root = new QVBoxLayout(&w);
  root->setContentsMargins(22, 16, 22, 18);
  root->setSpacing(12);
  auto top = new QHBoxLayout;
  root->addLayout(top);
  QLabel brand(" NRT "), title("NeoGeo ROM Toolkit"),
      version("  0.7.4   ALPHA");
  brand.setPixmap(cartridge.scaledToHeight(56, Qt::SmoothTransformation));
  brand.setToolTip("NeoGeo ROM Toolkit");
  title.setObjectName("title");
  version.setObjectName("muted");
  QComboBox language;
  language.addItems({"English", "日本語", "简体中文", "繁體中文"});
  language.setCurrentIndex(qBound(0, cfg.value("language", 0).toInt(), 3));
  top->addWidget(&brand);
  QLabel engineCredit("Neo-CMC v3.3  ·  Original engine by ScrapA");
  engineCredit.setObjectName("muted");
  auto identity = new QVBoxLayout;
  identity->setSpacing(0);
  identity->addWidget(&title);
  identity->addWidget(&engineCredit);
  top->addLayout(identity);
  top->addWidget(&version);
  top->addStretch();
  QPushButton settings, about;
  top->addWidget(&language);
  top->addWidget(&settings);
  top->addWidget(&about);
  QObject::connect(&about, &QPushButton::clicked, [&] { showCredits(&w); });
  QTabBar tabs;
  tabs.setObjectName("sections");
  tabs.setExpanding(false);
  tabs.setDrawBase(false);
  for (int i = 0; i < 3; i++)
    tabs.addTab("");
  root->addWidget(&tabs);
  auto body = new QHBoxLayout;
  root->addLayout(body, 1);
  body->setSpacing(16);
  auto left = new QVBoxLayout;
  body->addLayout(left, 1);
  auto files = new QHBoxLayout;
  left->addLayout(files);
  QPushButton add, folder, clear, up("↑"), down("↓"), hash("CRC / SHA-1");
  hash.setCheckable(true);
  for (auto b : {&add, &folder, &clear, &up, &down})
    files->addWidget(b);
  files->addStretch();
  files->addWidget(&hash);
  InputTable table(0, 8);
  table.setDragDropMode(QAbstractItemView::DragDrop);
  table.setSelectionMode(QAbstractItemView::ExtendedSelection);
  table.horizontalHeader()->setDefaultAlignment(Qt::AlignLeft |
                                                Qt::AlignVCenter);
  table.setShowGrid(false);
  table.verticalHeader()->hide();
  table.verticalHeader()->setDefaultSectionSize(33);
  table.setSelectionBehavior(QAbstractItemView::SelectRows);
  table.setEditTriggers(QAbstractItemView::NoEditTriggers);
  table.horizontalHeader()->setMinimumSectionSize(60);
  table.horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
  table.horizontalHeader()->setMinimumSectionSize(54);
  table.setColumnWidth(1, 99);
  table.setColumnWidth(2, 60);
  table.setColumnWidth(3, 105);
  table.setColumnWidth(4, 90);
  table.setColumnWidth(5, 113);
  table.setColumnWidth(6, 110);
  table.setColumnWidth(7, 380);
  auto showHash = [&](bool on) {
    table.setColumnHidden(6, !on);
    table.setColumnHidden(7, !on);
    table.horizontalHeader()->setSectionResizeMode(
        0, on ? QHeaderView::Interactive : QHeaderView::Stretch);
    if (on)
      table.setColumnWidth(0, 184);
  };
  showHash(false);
  QObject::connect(&hash, &QPushButton::toggled, showHash);
  QLabel empty;
  empty.setAlignment(Qt::AlignCenter);
  empty.setObjectName("empty");
  left->addWidget(&empty, 1);
  left->addWidget(&table, 1);
  QLabel example;
  example.setTextFormat(Qt::RichText);
  example.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  example.setStyleSheet(
      "padding:8px;border:1px solid #8899aa;border-radius:8px;font-size:12px;");
  example.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  example.setWordWrap(true);
  left->addWidget(&example);
  QLabel summary;
  summary.setObjectName("muted");
  left->addWidget(&summary);
  QFrame card;
  card.setObjectName("card");
  card.setFixedWidth(366);
  body->addWidget(&card);
  auto side = new QVBoxLayout(&card);
  side->setContentsMargins(15, 12, 15, 14);
  side->setSpacing(8);
  QLabel head, detected, note, sz, off;
  head.setObjectName("title");
  detected.setObjectName("accent");
  for (auto l : {&detected, &note, &summary}) {
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
  }
  side->addWidget(&head);
  side->addWidget(&detected);
  QWidget rom, zip, tools;
  for (auto p : {&rom, &zip, &tools})
    side->addWidget(p);
  auto rl = new QVBoxLayout(&rom);
  rl->setContentsMargins(0, 0, 0, 0);
  auto dirRow = new QHBoxLayout;
  rl->addLayout(dirRow);
  QButtonGroup direction;
  QPushButton dirs[3];
  for (int i = 0; i < 3; i++) {
    dirs[i].setCheckable(true);
    direction.addButton(&dirs[i], i);
    dirRow->addWidget(&dirs[i]);
  }
  dirs[0].setChecked(true);
  auto regions = new QHBoxLayout;
  rl->addLayout(regions);
  QCheckBox checks[5];
  QString types = "PCMVS";
  // A plain chip is only convertible if this title has an encrypted layout.
  QSet<QPair<int, QString>> encryptedTypes;
  for (const auto &entry : db["roms"].toArray()) {
    auto row = entry.toObject();
    if (row["op"].toInt() == 1 && !row["set"].toString().contains("pcb"))
      encryptedTypes.insert({row["id"].toInt(), row["t"].toString()});
  }
  auto eligible = [&](const QJsonObject &row) {
    return encryptedTypes.contains({row["id"].toInt(), row["t"].toString()});
  };
  for (int i = 0; i < 5; i++) {
    checks[i].setText(types.mid(i, 1));
    regions->addWidget(&checks[i]);
    checks[i].setChecked(true);
  }
  QCheckBox manual;
  rl->addWidget(&manual);
  QComboBox layoutMode;
  layoutMode.addItems({"", "MAME / FBNeo", "WinKawaks"});
  QLabel formatLabel;
  rl->addWidget(&formatLabel);
  rl->addWidget(&layoutMode);
  auto zl = new QVBoxLayout(&zip);
  zl->setContentsMargins(0, 0, 0, 0);
  QButtonGroup targets;
  QPushButton dests[2], bios;
  QComboBox zipFormat;
  zipFormat.addItems({"FBNeo / MAME", "WinKawaks 1.65"});
  zl->addWidget(&zipFormat);
  for (int i = 0; i < 2; i++) {
    dests[i].setCheckable(true);
    targets.addButton(&dests[i], i);
    zl->addWidget(&dests[i]);
  }
  QLabel biosList;
  biosList.setWordWrap(true);
  biosList.setTextFormat(Qt::RichText);
  zl->addWidget(&biosList);
  zl->addWidget(&bios);
  auto tl = new QVBoxLayout(&tools);
  tl->setContentsMargins(0, 0, 0, 0);
  QTabBar groups;
  groups.setObjectName("toolGroups");
  groups.setUsesScrollButtons(false);
  for (int i = 0; i < 5; i++)
    groups.addTab("");
  tl->addWidget(&groups);
  QListWidget actions;
  actions.setFixedHeight(7 * 30 + 6);
  actions.setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  actions.setUniformItemSizes(true);
  actions.setObjectName("toolList");
  actions.setWordWrap(true);
  actions.setTextElideMode(Qt::ElideNone);
  actions.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  tl->addWidget(&actions);
  SwapMenu sw;
  tl->addWidget(&sw);
  QList<QList<int>> groupIds = {{8, 9, 10, 11, 21, 31, 32},
                                {2, 3, 4, 5, 6, 7, 28},
                                {17, 18, 19, 20, 33, 34, 35},
                                {},
                                {36, 37}};
  QComboBox game, type, variant;
  game.setEditable(true);
  game.setInsertPolicy(QComboBox::NoInsert);
  for (auto k : games.keys())
    game.addItem(k.rightJustified(3, '0') + "   " + games[k].toString(),
                 k.toInt());
  game.completer()->setFilterMode(Qt::MatchContains);
  variant.addItems({"Standard", "h", "a"});
  type.addItems({"P", "C", "M", "V", "S"});
  side->addWidget(&game);
  QComboBox toolGame;
  toolGame.setSizeAdjustPolicy(
      QComboBox::AdjustToMinimumContentsLengthWithIcon);
  side->addWidget(&toolGame);
  int toolFilter = -1, lastHint = -1;
  QString lastInput;
  auto detail = new QHBoxLayout;
  side->addLayout(detail);
  detail->addWidget(&type);
  detail->addWidget(&variant);
  QSpinBox offset, n, threshold;
  threshold.setRange(1, 512 * MB);
  threshold.setValue(256);
  threshold.setSuffix(" B");
  side->addWidget(&threshold);
  for (auto x : {&offset, &n}) {
    x->setRange(0, 512 * MB);
    x->setDisplayIntegerBase(16);
    x->setPrefix("0x");
  }
  n.setValue(131072);
  auto sizes = new QGridLayout;
  side->addLayout(sizes);
  sizes->addWidget(&off, 0, 0);
  sizes->addWidget(&offset, 0, 1);
  sizes->addWidget(&sz, 1, 0);
  sizes->addWidget(&n, 1, 1);
  QPushButton capacity;
  QMenu capacityMenu;
  capacity.setMenu(&capacityMenu);
  for (int bytes = 65536; bytes <= 128 * MB; bytes *= 2) {
    auto preset = capacityMenu.addAction(capacityText(bytes));
    QObject::connect(preset, &QAction::triggered,
                     [&, bytes] { n.setValue(bytes); });
  }
  auto showCapacity = [&] {
    capacity.setText(capacityText(n.value()) + "    ");
  };
  showCapacity();
  QObject::connect(&n, &QSpinBox::valueChanged, showCapacity);
  sizes->addWidget(&capacity, 1, 2);
  QComboBox fillMode;
  fillMode.addItems({"00", "FF", "Random"});
  QLineEdit dummyName("dummy.bin");
  side->addWidget(&fillMode);
  side->addWidget(&dummyName);
  side->addWidget(&note);
  side->addStretch();
  QPushButton run;
  run.setObjectName("primary");
  side->addWidget(&run);
  auto bottom = new QHBoxLayout;
  root->addLayout(bottom);
  QPushButton browse, reveal, logs;
  QLineEdit path(cfg.value("output").toString());
  path.setReadOnly(true);
  bottom->addWidget(&browse);
  bottom->addWidget(&path, 1);
  bottom->addWidget(&reveal);
  QPushButton saveLog;
  saveLog.setEnabled(false);
  bottom->addWidget(&logs);
  bottom->addWidget(&saveLog);
  QPlainTextEdit log;
  log.setReadOnly(true);
  log.setMaximumHeight(90);
  log.hide();
  root->addWidget(&log);
  logs.setCheckable(true);
  QObject::connect(&logs, &QPushButton::toggled, &log, &QWidget::setVisible);
  QString last;
  reveal.setEnabled(false);
  int style = qBound(0, cfg.value("style", 0).toInt(), 2);
  std::function<void()> redraw;
  auto theme = [&] {
    bool dark =
        style == 2 ||
        (style == 0 && app.palette().color(QPalette::Window).lightness() < 128);
    QPalette pal = app.palette();
    if (style) {
      for (auto role : {QPalette::Window, QPalette::Base, QPalette::Button,
                        QPalette::AlternateBase})
        pal.setColor(role, dark ? QColor("#202b37") : QColor("#ffffff"));
      for (auto role :
           {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        pal.setColor(role, dark ? QColor("#ebf1f6") : QColor("#172c42"));
    }
    w.setPalette(pal);
    w.setStyleSheet(
        QString(R"(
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
  };
  w.setObjectName("window");
  theme();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
  QObject::connect(app.styleHints(), &QStyleHints::colorSchemeChanged,
                   [&] { QTimer::singleShot(0, &w, theme); });
#endif
  Items items;
  QString source;
  int autoId = 0;
  QStringList choices;
  BoardPlan plan;
  auto choosePlan = [&](QString target) {
    if (source == "svc" || source == "mslug5" || source == "ms5pcb")
      return planBoard(items, records, target == "svcpcba", true,
                       source != "svc", source == "ms5pcb", {}, {},
                       zipFormat.currentIndex() == 1);
    return planBoard(items, records, false, true, false, false, source, target,
                     zipFormat.currentIndex() == 1);
  };
  auto identify = [&] {
    source.clear();
    autoId = 0;
    choices.clear();
    QSet<QString> found;
    for (auto &x : items) {
      const auto r = x.match;
      int id = r["id"].toInt(x.name.left(3).toInt());
      if (!autoId && game.findData(id) >= 0)
        autoId = id;
      for (QJsonValue v : records) {
        auto set = v["set"].toString();
        if (v["t"].toString() == "C" && routes.contains(set) &&
            x.data.size() == v["size"].toInt() &&
            ((x.crc32 == v["crc"].toString() &&
              x.sha1 == v["sha"].toString()) ||
             x.name.compare(v["name"].toString(), Qt::CaseInsensitive) == 0))
          found.insert(set);
      }
    }
    if (found.size() == 1) {
      source = *found.begin();
      for (auto t : routes[source].toArray())
        choices << t.toString();
    }
    if (autoId && !manual.isChecked())
      game.setCurrentIndex(game.findData(autoId));
    if (!items.isEmpty() && !manual.isChecked())
      type.setCurrentText(items.first().match.value("t").toString());
    if (!choices.isEmpty() && targets.checkedId() < 0)
      dests[0].setChecked(true);
  };
  auto tool = [&] {
    if (groups.currentIndex() == 3)
      return sw.join.isChecked() ? 23 : 22;
    return groupIds.value(groups.currentIndex()).value(actions.currentRow(), 8);
  };
  auto selected = [&] {
    QList<int> rows;
    for (int i = 0; i < items.size(); i++)
      if (table.item(i, 0)->isSelected())
        rows << i;
    return rows;
  };
  auto romInputs = [&](int op) {
    Items in;
    for (int i : selected())
      in << items[i];
    if (op == 3 && in.size() == 2 && in[0].data.size() < in[1].data.size())
      in.swapItemsAt(0, 1);
    return in;
  };
  auto refresh = [&] {
    int tab = tabs.currentIndex(), a = tool();
    bool r = tab == 0, z = tab == 1, t = tab == 2, m = r && manual.isChecked();
    rom.setVisible(r);
    zip.setVisible(z);
    tools.setVisible(t);
    sw.setVisible(groups.currentIndex() == 3);
    actions.setVisible(groups.currentIndex() != 3);
    table.setVisible(!items.isEmpty());
    empty.setVisible(items.isEmpty());
    up.setVisible(t || m);
    down.setVisible(t || m);
    folder.setVisible(!z);
    bool encryption = r && direction.checkedId() == 1;
    layoutMode.setVisible(encryption);
    formatLabel.setVisible(encryption);
    game.setVisible(m);
    bool special = t && a >= 2 && a <= 5;
    toolGame.setVisible(special);
    if (special) {
      QSignalBlocker guard(&toolGame);
      auto in = romInputs(a);
      int hint = in.isEmpty() ? 0 : hintId(in.first());
      auto input = in.isEmpty() ? QString() : in.first().sha1;
      toolGame.setPlaceholderText(
          tr4("Select game|タイトルを選択|选择游戏|選擇遊戲"));
      if (toolFilter != a) {
        int old = toolGame.currentData().toInt();
        toolGame.clear();
        for (int i = 0; i < game.count(); i++) {
          int id = game.itemData(i).toInt();
          if (ruleFor(db, id).allows(a))
            toolGame.addItem(game.itemText(i), id);
        }
        toolGame.setCurrentIndex(toolGame.findData(hint ? hint : old));
        toolFilter = a;
      } else if (input != lastInput || hint != lastHint) {
        toolGame.setCurrentIndex(toolGame.findData(hint));
      }
      lastInput = input;
      lastHint = hint;
    }
    type.setVisible(m);
    variant.setVisible(m);
    bool size = t && (a == 9 || a == 11 || a == 19 || a == 20 ||
                      ((a == 22 || a == 23) && sw.custom.isChecked()) ||
                      a == 31 || a == 32),
         pos = t && (a == 9 || a == 21);
    n.setVisible(size);
    sz.setVisible(size);
    capacity.setVisible(size);
    fillMode.setVisible(t && (a == 31 || a == 32));
    dummyName.setVisible(t && a == 32);

    offset.setVisible(pos);
    off.setVisible(pos);
    for (int k = 0; k < 5; k++) {
      bool available = false;
      for (const auto &x : items)
        if (eligible(x.match) && x.match["t"].toString() == types.mid(k, 1))
          available = true;
      checks[k].setVisible(!m);
      checks[k].setEnabled(available);
    }
    dirs[0].setEnabled(!m);
    int idx = targets.checkedId();
    bool ok = !items.isEmpty();
    note.clear();
    detected.setText(autoId ? (autoId == 268 ? QString("268   Metal Slug 5")
                               : autoId == 269
                                   ? QString("269   SVC CHAOS")
                                   : game.itemText(game.findData(autoId)))
                            : QString());
    summary.setStyleSheet("");
    summary.setText(QString::number(items.size()) +
                    tr4(" files| ファイル| 个文件| 個檔案"));
    if (z) {
      detected.setText(source.isEmpty()
                           ? tr4("Load one MS5 or SVC ZIP|MS5 または SVC "
                                 "のZIPを1つ追加|载入一个 MS5 或 SVC "
                                 "ZIP|載入一個 MS5 或 SVC ZIP")
                           : source + ".zip   →");
      for (int i = 0; i < 2; i++) {
        dests[i].setVisible(i < choices.size());
        dests[i].setText(choices.value(i) + ".zip");
      }
      ok = idx >= 0 && idx < choices.size();
      bool showBios =
          !ok || (choices[idx] != "svc" && choices[idx] != "mslug5");
      bios.setVisible(showBios);
      biosList.setVisible(showBios);
      if (showBios)
        biosList.setText(biosInfo(
            items, identifyBios(items, false, zipFormat.currentIndex() == 1),
            w.palette().color(QPalette::Window).lightness() < 128,
            zipFormat.currentIndex() == 1));
      if (ok) {
        plan = choosePlan(choices[idx]);
        ok = plan.ready();
        QStringList lines;
        if (!ok)
          lines << tr4("Missing|不足|缺失|缺少") + QString("  ") +
                       plan.missing.join(", ");
        else
          lines << "✓   P    C    M    V";
        if (plan.compat())
          lines << tr4("Compatible P • SHA-1 differs|互換Pを生成 • "
                       "SHA-1相違|兼容 P • SHA-1 不同|相容 P • SHA-1 不同");
        if (plan.target == "svc" || plan.target == "mslug5")
          lines << tr4("Use neogeo.zip separately|neogeo.zip は別途使用|另需 "
                       "neogeo.zip|另需 neogeo.zip");
        if (plan.modified)
          lines << "⚠   CRC / SHA-1";
        note.setText(lines.join("\n"));
      }
    } else if (r && !m) {
      QSet<int> ids;
      QStringList present;
      QSet<int> modes;
      int count = 0;
      for (auto &x : items) {
        const auto v = x.match;
        if (!eligible(v))
          continue;
        int k = types.indexOf(v["t"].toString());
        if (v.isEmpty() || k < 0 || k >= 5)
          continue;
        if (checks[k].isChecked()) {
          modes.insert(v["op"].toInt());
          ids.insert(v["id"].toInt());
          count++;
          if (!present.contains(types.mid(k, 1)))
            present << types.mid(k, 1);
        }
      }
      ok = count && ids.size() == 1 && !source.contains("pcb");
      note.setText(
          source.contains("pcb")
              ? tr4("Use ZIP conversion for PCB "
                    "sets.|基板版はZIP変換を使用してください。|基板请使用 ZIP "
                    "转换。|基板請使用 ZIP 轉換。")
          : ids.size() > 1 ? tr4("Load one "
                                 "game.|タイトルを1つに絞ってください。|"
                                 "请载入一个游戏|請載入一個遊戲")
          : count ? present.join(" + ") +
                        QString("   ·   %1 / %2").arg(count).arg(items.size()) +
                        tr4(" convertible| 件が変換対象| 项可转换| 項可轉換")
                  : tr4("Unknown ROMs require manual "
                        "settings.|未識別ROMは手動設定で指定できます。|未知 "
                        "ROM 请手动设置|未知 ROM 請手動設定"));
      if (ok) {
        auto label =
            direction.checkedId() ? ops()[direction.checkedId() - 1]
            : modes.size() == 1
                ? ops()[*modes.begin()]
                : tr4("By ROM "
                      "type|種類別に自動判定|按类型自动判断|依類別自動判定");
        note.setText(label + "   /   " + note.text());
      }
    } else {
      ok = !selected().isEmpty();
      note.setText(tr4(
          "Select rows in input "
          "order.|一覧で対象行を順番に選択|按顺序选择输入行|依序選取輸入列"));
      if (t && a == 28) {
        ok = identifyBios(items, true).generated;
        note.setText(QString(ok ? "✓ " : "") +
                     "sp-45.sp1 + japan-j3.bin\n→ sp-4x.sp1   •   しげる");
      }
      if (t && a != 28 && a < 36)
        note.setText(binaryHelp(a));
      if (t && (a == 6 || a == 7))
        detected.setText("271   KOF2003");
      if (t && (a == 31 || a == 32)) {
        auto rows = selected();
        ok = a == 32 ? !dummyName.text().trimmed().isEmpty() && n.value() > 0
                     : rows.size() == 1 &&
                           n.value() >= items[rows.first()].data.size();
        detected.setText(
            a == 32 ? QString()
                    : tr4("Total output "
                          "size|出力後の合計容量|输出总大小|輸出總大小"));
      }
    }
    if (special) {
      auto rule = ruleFor(db, toolGame.currentData().toInt());
      auto in = romInputs(a);
      QString issue = validateRom(rule, a, in);
      ok = issue.isEmpty();
      detected.setText(rule.allows(a) ? rule.details(a) : QString());

      if (!ok)
        note.setText(issue);
      else if (a == 3)
        note.setText(tr4("Replace S in a new copy of "
                         "C.|CのコピーにSを格納します。元のCは変更しません。|"
                         "在C副本中替换S。|在C副本中替換S。"));
    }
    if (t && (a == 6 || a == 7)) {
      auto rows = selected();
      ok = a == 6
               ? rows.size() == 3 && items[rows[0]].data.size() == 4 * MB &&
                     items[rows[1]].data.size() == 4 * MB &&
                     items[rows[2]].data.size() == MB
               : rows.size() == 1 && items[rows.first()].data.size() == 9 * MB;
      if (!ok)
        note.setText(a == 6 ? "P1  4 MiB + P2  4 MiB + P3  1 MiB"
                            : binaryHelp(a));
    }
    if (t && groups.currentIndex() == 3) {
      Items in;
      for (int i : selected())
        in << items[i];
      ok = sw.updateInfo(in, detected, note);
    }
    if (t && a >= 33 && a <= 35) {
      auto rows = selected();
      detected.setText("4 bit  /  8 bit");
      ok = rows.size() == (a == 34 ? 2 : 1);
      if (ok && a == 34 &&
          items[rows[0]].data.size() != items[rows[1]].data.size()) {
        ok = false;
        note.setText(tr4("Select equal "
                         "sizes.|同じ容量の2本を選択してください。|"
                         "请选择等长文件。|請選擇等長檔案。"));
      }
    }
    threshold.setVisible(t && a == 37);
    threshold.setPrefix(
        tr4("Minimum run  |最小連続長  |最小长度  |最小長度  "));
    bool preview = t && groups.currentIndex() == 3 && !sw.custom.isChecked();
    auto sample =
        t && !preview ? layoutExample(a, fillMode.currentIndex()) : QString();
    example.setVisible(preview || !sample.isEmpty());
    if (!sample.isEmpty())
      example.setText(sample);
    if (preview)
      example.setText(byteExample(sw.choice.checkedId(), sw.join.isChecked(),
                                  sw.reverse.isChecked()));
    if (t && a >= 36) {
      actions.setFixedHeight(66);
      detected.setText(inspectTitle(a));
      ok = selected().size() == (a == 36 ? 2 : 1);
      note.setText(
          a == 36 ? tr4("Select two files. Compare offsets including extra "
                        "bytes.|"
                        "2本を選択。末尾の余りも含め、同じ位置のバイトを比較し"
                        "ます。|选择两个文件，比较相同偏移和尾部。|"
                        "選擇兩個檔案，比較相同偏移與尾端。")
                  : tr4("Select one file. Minimum run of 00 or FF (bytes). "
                        "Candidates only.|1本を選択。00 または FF "
                        "の最小連続長をバイトで指定します。検出結果は候補です。"
                        "|选择一个文件，设置连续 00 或 FF "
                        "的最小长度，仅供参考。|選擇一個檔案，設定連續 00 或 "
                        "FF 的最小長度，僅供參考。"));
    } else
      actions.setFixedHeight(216);
    run.setEnabled(ok);
    head.setText(QStringList{tr4("Conversion|変換設定|转换设置|轉換設定"),
                             tr4("Output set|変換先|输出目标|輸出目標"),
                             tr4("Tools|ツール|工具|工具")}[tab]);
    run.setText(z   ? tr4("Create ZIP|ZIPを作成|生成 ZIP|建立 ZIP")
                : t ? tr4("Run tool|実行する|执行|執行")
                    : tr4("Convert ROMs|変換開始|开始转换|開始轉換"));
    if (t && a == 32)
      run.setText(tr4("Generate|生成|生成|產生"));
    table.setDragEnabled(t || m);
    table.setToolTip(
        t || m ? tr4("Drag rows to reorder. Double-click for "
                     "details.|ドラッグで並べ替え、ダブルクリックで詳細表示。|"
                     "拖动排序，双击查看详情。|拖曳排序，雙擊查看詳情。")
               : tr4("Double-click for details. Row selection does not change "
                     "automatic "
                     "conversion.|"
                     "ダブルクリックで詳細表示。選択行は自動変換に影響しません"
                     "。|双击查看详情。行选择不影响自动转换。|"
                     "雙擊查看詳情。選取列不影響自動轉換。"));
  };

  auto fillTools = [&](int row) {
    QSignalBlocker lock(&actions);
    actions.clear();
    for (int id : groupIds[groups.currentIndex()]) {
      auto title = id >= 36 ? inspectTitle(id) : binaryTitle(id);
      actions.addItem(title);
      actions.item(actions.count() - 1)->setToolTip(title);
    }
    if (actions.count())
      actions.setCurrentRow(qBound(0, row, actions.count() - 1));
    refresh();
  };
  auto translate = [&] {
    lang = language.currentIndex();
    engineCredit.setText(
        tr4("Neo-CMC v3.3  ·  Original engine by ScrapA|Neo-CMC v3.3  ·  "
            "原作者 ScrapA|Neo-CMC v3.3  ·  原作者 ScrapA|Neo-CMC v3.3  ·  "
            "原作者 ScrapA"));
    settings.setText(tr4("Settings|設定|设置|設定"));
    about.setText(tr4("About|NRTについて|关于|關於"));
    saveLog.setText(tr4("Save log|ログ保存|保存日志|儲存紀錄"));
    add.setToolTip(
        tr4("Add input files|入力ファイルを追加|添加输入文件|加入輸入檔案") +
        " (Ctrl+O)");
    clear.setToolTip(
        tr4("Clear list only. Files are "
            "preserved.|一覧だけをクリアします。元ファイルは残ります。|"
            "仅清空列表，保留文件。|僅清空清單，保留檔案。"));
    hash.setToolTip(tr4(
        "Show or hide hash "
        "columns|ハッシュ列の表示切り替え|显示或隐藏哈希列|顯示或隱藏雜湊欄"));
    about.setToolTip(tr4("Credits, original README and "
                         "licenses|謝辞・原作者のREADME・ライセンス|"
                         "致谢、原版说明及许可|致謝、原版說明及授權"));
    tabs.setTabText(0, tr4("ROM conversion|ROM変換|ROM 转换|ROM 轉換"));
    tabs.setTabText(1, tr4("ZIP conversion|ZIP変換|ZIP 转换|ZIP 轉換"));
    tabs.setTabText(2,
                    tr4("Binary tools|バイナリツール|二进制工具|二進位工具"));
    groups.setTabText(0, tr4("Basic|基本|基本|基本"));
    groups.setTabText(1, "ROM");
    groups.setTabText(3, "BSwap");
    groups.setTabText(4, tr4("Inspect|解析|分析|分析"));
    sw.translate();
    groups.setTabText(2, tr4("Layout|配列|排列|排列"));
    add.setText(
        tr4("＋ Files / ZIP|＋ ファイル / ZIP|＋ 文件 / ZIP|＋ 檔案 / ZIP"));
    folder.setText(tr4("Folder|フォルダ|文件夹|資料夾"));
    clear.setText(tr4("Clear|クリア|清空|清空"));
    empty.setText(
        tr4("Drop files or a ZIP here|ここにファイルやZIPをドロップ|拖放文件或 "
            "ZIP 到此处|將檔案或 ZIP 拖放至此"));
    table.setHorizontalHeaderLabels(
        {tr4("File|ファイル名|文件名|檔名"), "Set", "ROM",
         tr4("State|状態|状态|狀態"), tr4("Size|容量|大小|大小"),
         tr4("Match|照合|比对|比對"), "CRC32", "SHA-1"});
    formatLabel.setText(
        tr4("Encrypted output|暗号化時の出力形式|加密输出|加密輸出"));
    layoutMode.setItemText(
        0,
        tr4("Single file per region|種類ごとに1ファイル|每类单文件|每類單檔"));
    layoutMode.setToolTip(
        tr4("Unavailable layouts fall back to a single "
            "file.|分割定義がない場合は警告付きで単一出力します。|"
            "无定义时输出单文件并警告。|無定義時輸出單檔並警告。"));
    dirs[0].setText(tr4("Auto|自動|自动|自動"));
    dirs[1].setText(ops()[0]);
    dirs[2].setText(ops()[1]);
    manual.setText(tr4("Manual settings|手動設定|手动设置|手動設定"));
    bios.setText(tr4("＋ BIOS / common ROMs|＋ BIOS・共通ROMを追加|＋ BIOS "
                     "和共用 ROM|＋ BIOS 和共用 ROM"));
    browse.setText(tr4("Output|出力先|输出目录|輸出目錄"));
    path.setPlaceholderText(
        tr4("Choose when running|実行時に選択|运行时选择|執行時選擇"));
    reveal.setText(tr4("Open output|出力先を開く|打开目录|開啟目錄"));
    logs.setText(tr4("Log|ログ|日志|紀錄"));
    sz.setText(tr4("Bytes|容量|大小|大小"));
    off.setText(tr4("Offset|開始位置|偏移|偏移"));
    fillMode.setItemText(2, tr4("Random|ランダム|随机|隨機"));
    capacity.setToolTip(tr4("Size presets|容量プリセット|预设容量|預設容量"));
    dummyName.setPlaceholderText(tr4("File name|ファイル名|文件名|檔名"));
    fillTools(actions.currentRow());
  };
  translate();
  QObject::connect(&toolGame, &QComboBox::currentIndexChanged, refresh);
  QObject::connect(&dummyName, &QLineEdit::textChanged, refresh);
  QObject::connect(&n, &QSpinBox::valueChanged, refresh);
  QObject::connect(&language, &QComboBox::currentIndexChanged, translate);
  QObject::connect(&groups, &QTabBar::currentChanged, [&](int index) {
    if (index == 3) {
      QSignalBlocker guard(&n);
      n.setValue(1);
    }
    fillTools(0);
  });
  QObject::connect(&fillMode, &QComboBox::currentIndexChanged, refresh);
  QObject::connect(&sw.mode, &QButtonGroup::idClicked, refresh);
  QObject::connect(&sw.choice, &QButtonGroup::idClicked, refresh);
  QObject::connect(&sw.reverse, &QCheckBox::toggled, refresh);
  QObject::connect(&actions, &QListWidget::currentRowChanged, [&] {
    n.setValue(tool() == 22 || tool() == 23 ? 1 : 131072);
    refresh();
  });
  QObject::connect(&tabs, &QTabBar::currentChanged, refresh);
  QObject::connect(&direction, &QButtonGroup::idClicked, refresh);
  QObject::connect(&zipFormat, &QComboBox::currentIndexChanged, refresh);
  QObject::connect(&targets, &QButtonGroup::idClicked, refresh);
  QObject::connect(&manual, &QCheckBox::toggled, [&](bool on) {
    if (on && dirs[0].isChecked())
      dirs[2].setChecked(true);
    if (!on)
      dirs[0].setChecked(true);
    refresh();
  });
  for (auto &c : checks)
    QObject::connect(&c, &QCheckBox::toggled, refresh);
  QObject::connect(&table, &QTableWidget::itemSelectionChanged, refresh);
  auto paint = [&](int i) {
    const auto &x = items[i];
    auto d = describe(x, db);
    int col = 0;
    for (auto v :
         QStringList{x.name, d.set, d.chip, d.state,
                     capacityText(x.data.size()), d.match, x.crc32, x.sha1}) {
      auto cell = new QTableWidgetItem(v);
      cell->setToolTip(
          QStringList{v, d.title, d.canonical, d.sources}.join("\n").trimmed());
      if (col == 5 && d.quality) {
        bool dark = w.palette().color(QPalette::Window).lightness() < 128;
        cell->setForeground(
            QColor(d.quality == 3  ? (dark ? "#6de2bd" : "#006450")
                   : d.quality < 0 ? (dark ? "#ffad9e" : "#a02d18")
                                   : (dark ? "#ffda81" : "#8a5900")));
      }
      table.setItem(i, col++, cell);
    }
  };
  redraw = [&] {
    QSignalBlocker guard(&table);
    auto rows = selected();
    for (int i = 0; i < items.size(); i++)
      paint(i);
    for (int i : rows)
      table.setRangeSelected(
          QTableWidgetSelectionRange(i, 0, i, table.columnCount() - 1), true);
  };
  QObject::connect(&language, &QComboBox::currentIndexChanged, redraw);
  auto notify = [&](const QString &message, int level) {
    summary.setStyleSheet(QString("font-size:13px;font-weight:600;background:%"
                                  "1;color:%2;padding:5px;border-radius:4px")
                              .arg(level == 2 ? "#ffe3df"
                                   : level    ? "#fff0c7"
                                              : "#dbf4ec",
                                   level == 2 ? "#95291b"
                                   : level    ? "#774700"
                                              : "#085a4f"));
    summary.setText(message);
  };
  auto error = [&] {
    if (app.arguments().value(1).startsWith("--verify-"))
      throw 1;
    auto failed = tr4("Processing failed|処理に失敗しました|处理失败|處理失敗");
    notify(failed, 2);
    log.appendPlainText(failed);
    QMessageBox::warning(
        &w, "NRT",
        tr4("Check the input type, size, order and output "
            "directory.|ファイル形式・容量・並び順と出力先を確認してください。|"
            "请检查格式、大小、顺序和目录。|請檢查格式、大小、順序與目錄。"));
  };
  auto load = [&](QStringList paths) {
    QStringList list;
    for (auto p : paths) {
      if (QFileInfo(p).isDir()) {
        for (auto f :
             QDir(p).entryInfoList(QDir::Files | QDir::NoSymLinks, QDir::Name))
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
  };
  w.receive = load;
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
  auto removeRows = [&] {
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
  };
  auto del = new QShortcut(QKeySequence::Delete, &table);
  del->setContext(Qt::WidgetWithChildrenShortcut);
  QObject::connect(del, &QShortcut::activated, removeRows);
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
    table.setRangeSelected(QTableWidgetSelectionRange(start, 0,
                                                      start + moved.size() - 1,
                                                      table.columnCount() - 1),
                           true);
    refresh();
  };
  QObject::connect(&table, &QTableWidget::cellDoubleClicked,
                   [&](int row, int) { fileDetails(&w, items.at(row), db); });
  table.setContextMenuPolicy(Qt::CustomContextMenu);
  QObject::connect(
      &table, &QWidget::customContextMenuRequested, [&](QPoint pos) {
        int row = table.rowAt(pos.y());
        if (row < 0)
          return;
        if (!table.item(row, 0)->isSelected())
          table.selectRow(row);
        auto x = items.at(row);
        QMenu menu(&w);
        auto details = menu.addAction(tr4("Details|詳細表示|详情|詳細資料"));
        auto copy = tr4("Copy |コピー  |复制 |複製 ");
        auto c = menu.addAction(copy + "CRC32"),
             s = menu.addAction(copy + "SHA-1"),
             m = menu.addAction(copy + "MD5");
        menu.addSeparator();
        auto all =
            menu.addAction(tr4("Select all|すべて選択|全选|全選") + "\tCtrl+A");
        auto remove = menu.addAction(
            tr4("Remove from list|一覧から除外|从列表移除|從清單移除") +
            "\tDelete");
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
                  : QString::fromLatin1(QCryptographicHash::hash(
                                            x.data, QCryptographicHash::Md5)
                                            .toHex()));
      });
  QObject::connect(&settings, &QPushButton::clicked, [&] {
    QMenu menu(&w);
    QStringList names = {tr4("System theme|OSに合わせる|跟随系统|跟隨系統"),
                         tr4("Light|ライト|浅色|淺色"),
                         tr4("Dark|ダーク|深色|深色")};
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
    auto reset =
        menu.addAction(tr4("Reset preferences|設定を初期化|重置设置|重設設定"));
    if (menu.exec(settings.mapToGlobal(QPoint(0, settings.height()))) ==
            reset &&
        QMessageBox::question(
            &w, "NRT",
            tr4("Reset language, theme, window size and output "
                "path?|言語・テーマ・画面サイズ・出力先を初期化しますか？|"
                "重置语言、主题、窗口大小和输出路径？|"
                "重設語言、主題、視窗大小及輸出路徑？"),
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
  auto exportLog = [&](QString file) {
    QFile f(file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly))
      return false;
    auto bytes = log.toPlainText().toUtf8();
    if (f.write(bytes) != bytes.size() || !f.flush()) {
      f.remove();
      return false;
    }
    return true;
  };
  QObject::connect(&saveLog, &QPushButton::clicked, [&] {
    auto file = QFileDialog::getSaveFileName(
        &w, saveLog.text(),
        "NRT-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss") +
            ".txt",
        "Text (*.txt)", nullptr, QFileDialog::DontConfirmOverwrite);
    if (file.isEmpty())
      return;
    if (!exportLog(file))
      QMessageBox::warning(
          &w, "NRT",
          tr4("Choose a new, writable "
              "filename.|書き込み可能な場所に新しい名前で保存してください。|"
              "请选择可写的新文件名。|請選擇可寫入的新檔名。"));
    else
      notify(file, 0);
  });
  auto pick = [&] {
    auto p = QFileDialog::getExistingDirectory(&w, browse.text(), path.text());
    if (!p.isEmpty())
      path.setText(p);
  };
  QObject::connect(&browse, &QPushButton::clicked, pick);
  QObject::connect(&reveal, &QPushButton::clicked, [&] {
    QDesktopServices::openUrl(QUrl::fromLocalFile(last));
  });
  auto ask = [&](QString msg) {
    return QMessageBox::question(&w, "NRT", msg,
                                 QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
  };
  auto key = [&](int id) {
    return B::fromHex(
        db["keys"].toObject()[QString::number(id)].toString().toLatin1());
  };
  struct Task {
    Job job;
    Parts data;
  };
  auto batch = [&] {
    QList<Task> tasks;
    for (int k = 0; k < 5; k++)
      if (checks[k].isChecked()) {
        QList<int> rows;
        for (int i = 0; i < items.size(); i++)
          if (eligible(items[i].match) &&
              items[i].match.value("t").toString() == types.mid(k, 1))
            rows << i;
        if (rows.isEmpty())
          continue;
        std::sort(rows.begin(), rows.end(), [&](int i, int j) {
          return items[i].match["name"].toString() <
                 items[j].match["name"].toString();
        });
        auto r = items[rows.first()].match;
        int id = r["id"].toInt();
        auto set = r["set"].toString();
        Parts a;
        QSet<QString> names;
        for (int i : rows) {
          auto x = items[i].match;
          need((types[k] != 'P' || x["set"] == r["set"]) &&
               x["id"] == r["id"] && x["op"] == r["op"] &&
               !names.contains(x["name"].toString()));
          names.insert(x["name"].toString());
          a << items[i].data;
        }
        if (types[k] == 'P' && smaProgram(id) && r["op"].toInt() == 1) {
          // Raw program-only input remains possible in manual mode.
          int count = 0;
          for (const auto &chip : a)
            count += chip.size() == MB / 4;
          need(count == 1);
        }
        B sub = (set == "kof2003h" || set == "garouh") ? "h"
                : set == "mslug3a"                     ? "a"
                                                       : "";
        tasks << Task{Job{id,
                          direction.checkedId() ? direction.checkedId() - 1
                                                : r["op"].toInt(),
                          0, 0, types[k].toLatin1(), sub, key(id)},
                      a};
      }
    need(!tasks.isEmpty());
    return tasks;
  };
  auto convert = [&](QList<Task> jobs, QString dest, int mode, QString &report,
                     bool &warn) {
    Parts output;
    QStringList names;
    for (auto &task : jobs) {
      auto parts = task.job.run(task.data);
      need(parts.size() == 1);
      if (!splitChips(task.job, parts.first(), db, mode, output, names)) {
        if (mode && task.job.op == 0) {
          warn = true;
          report += tr4("No layout, saved as one "
                        "file|分割定義なし。単一ファイルで保存|"
                        "无分割定义，已保存单文件|無分割定義，已儲存單檔") +
                    "  " + cryptName(task.job) + "\n";
        }
        names << cryptName(task.job);
        output << parts.first();
      }
    }
    for (int i = 0; i < names.size(); ++i) {
      auto code = crc(output[i]);
      report += names[i] + "   " + code.toUpper();
      if (mode) {
        bool known = false, matched = false;
        for (QJsonValue v : records)
          if ((mode == 2 ? wkFilename(v.toObject()) : v["name"].toString()) == names[i]) {
            known = true;
            if (v["size"].toInt() == output[i].size() &&
                v["crc"].toString() == code &&
                (v["sha"].toString().isEmpty() ||
                 sha(output[i]) == v["sha"].toString()))
              matched = true;
          }
        if (known && !matched) {
          report += "   ⚠";
          warn = true;
        }
      }
      report += "\n";
    }
    return saveParts(dest, output, names);
  };
  QObject::connect(&run, &QPushButton::clicked, [&] {
    int tab = tabs.currentIndex(),
        a = tab == 2 ? tool() : direction.checkedId() - 1;
    bool automatic = tab == 0 && !manual.isChecked();
    if (tab == 2 && a >= 36) {
      Items input;
      for (int i : selected())
        input << items[i];
      if (input.size() != (a == 36 ? 2 : 1))
        return;
      int minRun = a == 37 ? threshold.value() : 0;
      RangeReport report;
      if (background(&w, [&] {
            report = inspectBytes(input[0].data, input.last().data, minRun);
          }))
        showReport(w, input, report, minRun);
      else
        QMessageBox::warning(&w, "NRT",
                             tr4("Analysis failed|解析失敗|分析失败|分析失敗"));
      return;
    }
    if (tab == 1) {
      if (!plan.ready())
        return;
      QStringList warn;
      if (plan.modified)
        warn << "CRC32 / SHA-1 ⚠";
      if (plan.compat())
        warn << tr4("Compatible P with different "
                    "SHA-1|互換PのSHA-1は実基板と異なります|兼容 P 的 SHA-1 "
                    "不同|相容 P 的 SHA-1 不同");
      if (!plan.missingBios.isEmpty())
        warn << tr4("Missing BIOS for audit|ROM監査に必要なBIOSが不足|缺少校验 "
                    "BIOS|缺少驗證 BIOS") +
                    QString("\n") + plan.missingBios.join(", ");
      if (!warn.isEmpty() &&
          !ask(warn.join("\n") + "\n" +
               tr4("Continue?|続行しますか？|继续？|繼續？")))
        return;
    }
    QList<Task> jobs;
    if (automatic) {
      try {
        jobs = batch();
      } catch (...) {
        return error();
      }
      bool warn = false;
      QStringList info;
      for (auto &x : jobs)
        info << QString(QChar(x.job.type)) + "  " + ops()[x.job.op];
      for (auto &x : items) {
        const auto r = x.match;
        int k = types.indexOf(r["t"].toString());
        if (eligible(r) && k >= 0 && k < 5 && checks[k].isChecked())
          warn |=
              r["sha"].toString().isEmpty() || (a >= 0 && a != r["op"].toInt());
      }
      if (warn &&
          !ask(info.join("\n") + "\n" +
               tr4("Check direction or hash. "
                   "Continue?|方向またはハッシュを確認して続行しますか？|"
                   "确认方向或哈希后继续？|確認方向或雜湊後繼續？")))
        return;
    }
    if (!tab && !automatic &&
        !ask(tr4("Apply manual settings to selected "
                 "rows?|選択行に手動設定を適用しますか？|使用手动设置？|"
                 "使用手動設定？")))
      return;
    const bool special = tab == 2 && a >= 2 && a <= 5;
    const auto rule = ruleFor(db, toolGame.currentData().toInt());
    auto inputs = special ? romInputs(a) : Items{};
    if (special) {
      auto issue = validateRom(rule, a, inputs);
      if (!issue.isEmpty()) {
        note.setText(issue);
        return;
      }
      if (a == 5 &&
          !ask(toolGame.currentText() + "\n" +
               tr4("Fix this decrypted ACANEOGEO M1? A new file will be "
                   "created.|"
                   "アケアカネオジオの復号済M1を修正して別ファイルに保存します"
                   "か？|修复已解密ACANEOGEO M1并另存？|修復已解密ACANEOGEO "
                   "M1並另存？")))
        return;
    }
    if (a != 4 || tab != 2) {
      if (path.text().isEmpty() || !QDir(path.text()).exists())
        pick();
      if (path.text().isEmpty() || !QDir(path.text()).exists())
        return;
    }
    auto dest = path.text();
    QString result, report;
    Parts data;
    if (special) {
      for (const auto &x : inputs)
        data << x.data;
    } else
      for (int i : selected())
        data << items[i].data;
    const QString sourceName =
        selected().isEmpty() ? "file.bin" : items[selected().first()].name;
    int mode = tab == 0 && a == 0 ? layoutMode.currentIndex() : 0;
    bool namingWarning = false;
    const auto outputName =
        a == 32 ? dummyName.text().trimmed()
                : QFileInfo(sourceName)
                          .completeBaseName()
                          .left(72)
                          .replace(QRegularExpression("[^A-Za-z0-9_-]+"), "_") +
                      "_padded.bin";
    const int fill = fillMode.currentIndex();
    int preset = sw.choice.checkedId();
    bool reverseOrder = sw.reverse.isChecked() && !sw.reverse.isHidden();
    if (a == 34) {
      for (const auto &b : data)
        if (std::any_of(b.cbegin(), b.cend(),
                        [](char v) { return uchar(v) > 15; })) {
          notify(
              tr4("Nibble input exceeds 0F. No "
                  "output.|入力に0Fを超える値があります。保存を中止しました。|"
                  "输入超出0F，未保存。|輸入超出0F，未儲存。"),
              2);
          return;
        }
    }
    int id = special                            ? rule.id
             : (tab == 2 && (a == 6 || a == 7)) ? 271
                                                : game.currentData().toInt();
    if (!tab && !automatic &&
        game.currentText() != game.itemText(game.currentIndex()))
      return error();
    Job job{id,
            a,
            special ? rule.s : n.value(),
            offset.value(),
            type.currentText()[0].toLatin1(),
            variant.currentIndex() ? variant.currentText().toLatin1() : B(),
            key(id)};
    if (!background(&w, [&] {
          if (tab == 1) {
            auto res = writeBoard(plan, records, dest);
            result = res.path;
            report = res.report.join("\n");
          } else if (automatic)
            result = convert(jobs, dest, mode, report, namingWarning);
          else if (tab == 0)
            result =
                convert({Task{job, data}}, dest, mode, report, namingWarning);
          else if (a == 28)
            result = saveBoardBios(identifyBios(items, true), dest);
          else if (a == 22 || a == 23) {
            auto out = checkedSwap(data, preset, a == 23, reverseOrder, job.n);
            auto label = preset == presets.size() ? QString("custom")
                                                  : presets[preset].name();
            auto names = toolNames(job, sourceName, out.size());
            for (auto &name : names)
              name.replace("_bswap_", "_" + label + "_");
            result = saveParts(dest, out, names);
            report = label + "   " +
                     tr4("Round trip OK|往復照合一致|往返一致|往返一致") +
                     "\n" + names.join("\n");
          } else if (a == 31 || a == 32) {
            need(a == 32 || data.size() == 1);
            result = makeDummy(dest, a == 32 ? B() : data.first(), job.n, fill,
                               outputName);
          } else {
            auto out = job.run(data);
            if (a == 4)
              report = keyReport(rule, out.first(), false);
            else if (a == 5) {
              auto actual = m1(out.first(), rule.key, false);
              need(actual == rule.key);
              report = keyReport(rule, actual, true);
              result = saveParts(
                  dest, out,
                  {QString("%1-m1_fixed.m1").arg(id, 3, 10, QChar('0'))});
            } else if (a == 2 || a == 3) {
              auto label = gameId(id) + (a == 2 ? "-s1.s1" : "-c_with_s.bin");
              if (a == 3) {
                Job verify = job;
                verify.op = 2;
                need(verify.run(out).first() == data[1]);
                need(out.first().left(rule.c - rule.s) ==
                     data[0].left(rule.c - rule.s));
              }
              result = saveParts(dest, out, {label});
              report = label + "   " + capacityText(out.first().size()) +
                       "   CRC32 " + crc(out.first()).toUpper();
            } else
              result =
                  saveParts(dest, out, toolNames(job, sourceName, out.size()));
          }
        }))
      return error();
    if (!result.isEmpty()) {
      last =
          QFileInfo(result).isDir() ? result : QFileInfo(result).absolutePath();
      reveal.setEnabled(true);
      summary.setText(tr4("Saved  |保存完了  |已保存  |已儲存  ") +
                      QDir::toNativeSeparators(result));
    } else
      summary.setText(report);
    bool warning =
        namingWarning || report.contains("≠") || report.contains("COMPAT") ||
        (tab == 1 && (plan.modified || !plan.missingBios.isEmpty())) ||
        (special && a == 4 && m1(data.first(), rule.key, false) != rule.key);
    if (tab == 1 && !plan.missingBios.isEmpty())
      report += "\nBIOS ⚠ " + plan.missingBios.join(", ");
    notify((warning ? tr4("Warning  |警告  |警告  |警告  ") : QString()) +
               summary.text(),
           warning ? 1 : 0);
    log.appendPlainText(QDateTime::currentDateTime().toString(Qt::ISODate) +
                        "  " + run.text() + "\n" + result + "\n" + report);
    if (namingWarning || special || report.contains("≠") ||
        report.contains("COMPAT"))
      logs.setChecked(true);
  });

  auto args = app.arguments();
  if (argc > 1 && args.value(1).startsWith("--verify") &&
      !validVerification(args[1], args.size()))
    return 4;
  try {
    if (args.size() == 3 && args[1] == "--verify-svc-tools") {
      QTemporaryDir tmp(QDir::current().filePath("nrt-svc-tools-XXXXXX"));
      need(tmp.isValid());
      path.setText(tmp.path());
      language.setCurrentIndex(1);
      auto set = planBoard(scan({args[2]}, records), records, true, true);
      need(set.ready() && !set.modified);
      auto chips = set.input.mid(0, 8);
      Job j{269, 1, 524288, 0, 'C', {}, ruleFor(db, 269).key};
      B plain = j.run(chips).first();
      auto put = [&](QString name, B data) {
        QSignalBlocker block(&table);
        items << Item{name, data, crc(data), sha(data), {}};
        table.setRowCount(items.size());
        paint(items.size() - 1);
      };
      auto readResult = [&](QString fileName) {
        QFile f(QDir(last).filePath(fileName));
        need(f.open(QIODevice::ReadOnly));
        return f.readAll();
      };
      tabs.setCurrentIndex(2);
      groups.setCurrentIndex(1);
      actions.setCurrentRow(0);
      put("269-C-1.bin", plain);
      table.selectRow(0);
      refresh();
      need(toolGame.currentData().toInt() == 269 && run.isEnabled());
      run.click();
      auto sf = readResult("269-s1.s1");
      need(sf.size() == 524288 && crc(sf) == "ad184232");
      clear.click();
      actions.setCurrentRow(1);
      put("269-s.bin", sf.left(131072));
      put("269-C-1.bin", plain);
      table.selectAll();
      refresh();
      need(!run.isEnabled());
      items[0].data = sf;
      refresh();
      need(run.isEnabled());
      run.click();
      auto restored = readResult("269-c_with_s.bin");
      need(restored == plain);
      j.op = 0;
      need(split(j.run({restored}).first(), 8 * MB, 1) == chips);
      items[0].data[0] ^= 0x55;
      refresh();
      run.click();
      auto modified = readResult("269-c_with_s.bin");
      need(modified != plain);
      j.op = 2;
      need(j.run({modified}).first() == items[0].data);
      clear.click();
      actions.setCurrentRow(2);
      j.op = 1;
      j.type = 'M';
      put("269-M-1.bin", j.run({set.input[12]}).first());
      table.selectRow(0);
      refresh();
      need(run.isEnabled());
      run.click();
      need(summary.text().count("3A0B2BA9") == 2);
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-bios") {
      language.setCurrentIndex(1);
      tabs.setCurrentIndex(1);
      w.show();
      app.processEvents();
      need(biosList.isVisible() && biosList.text().contains("000-lo.lo"));
      QFile f(args[2]);
      need(f.open(QIODevice::WriteOnly | QIODevice::NewOnly) &&
           w.grab().save(&f, "PNG"));
      return 0;
    }
    if (args.size() == 4 && args[1] == "--preview-ui") {
      language.setCurrentIndex(1);
      load({args[2]});
      w.show();
      for (int i = 0; i < 3; i++) {
        tabs.setCurrentIndex(i);
        app.processEvents();
        auto screenshot = args[3] + QString::number(i) + ".png";
        need(!QFileInfo::exists(screenshot));
        w.grab().save(screenshot);
      }
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-credits") {
      language.setCurrentIndex(1);

      for (int i = 1; i <= 2; i++) {
        style = i;
        theme();
        QTabWidget pages(&w);
        pages.setPalette(w.palette());
        buildCredits(pages);
        pages.resize(620, 530);
        app.processEvents();
        QFile out(args[2] + QString::number(i) + ".png");
        need(out.open(QIODevice::WriteOnly | QIODevice::NewOnly));
        need(pages.grab().save(&out, "PNG"));
      }
      return 0;
    }
    if (args.size() == 3 && args[1] == "--verify-layouts") {
      QTemporaryDir tmp(QDir::current().filePath("layout-XXXXXX"));
      need(tmp.isValid());
      load({args[2]});
      need(run.isEnabled());
      auto jobs = batch();
      need(jobs.size() == 4);
      for (auto &task : jobs) {
        need(task.job.op == 1);
        auto decoded = task.job.run(task.data);
        task.job.op = 0;
        task.data = decoded;
      }
      for (int profile : {1, 2}) {
        bool warn = false;
        QString report;
        auto dir = convert(jobs, tmp.path(), profile, report, warn);
        need(!warn);
        int count = 0;
        for (const auto &item : items)
          if (!item.match.isEmpty()) {
            QFile out(QDir(dir).filePath(item.match["name"].toString()));
            need(out.open(QIODevice::ReadOnly) && out.readAll() == item.data);
            count++;
          }
        need(count == 13);
      }
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-inspect") {
      language.setCurrentIndex(1);
      tabs.setCurrentIndex(2);
      groups.setCurrentIndex(3);
      w.show();
      auto snap = [&](QWidget *target, QString name) {
        QFile f(args[2] + name + ".png");
        return f.open(QIODevice::NewOnly | QIODevice::WriteOnly) &&
               target->grab().save(&f, "PNG");
      };
      sw.choice.button(0)->click();
      app.processEvents();
      need(snap(&w, "even"));
      groups.setCurrentIndex(4);
      B first = B::fromHex("01020304") + B(256, 0) + B(300, char(255)) + "abc";
      B second = first;
      second[2] = 12;
      second[3] = 13;
      second[400] = 8;
      second.append("xyz");
      items << Item{"sample-a.bin", first, {}, {}, {}}
            << Item{"sample-b.bin", second, {}, {}, {}};
      table.setRowCount(2);
      paint(0);
      paint(1);
      table.selectAll();
      for (int i = 0; i < 2; ++i) {
        actions.setCurrentRow(i);
        if (i)
          table.selectRow(0);
        refresh();
        app.processEvents();
        need(run.isEnabled());
        bool saved = false;
        QTimer timer;
        QObject::connect(&timer, &QTimer::timeout, [&] {
          auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
          if (!dlg || qobject_cast<QProgressDialog *>(dlg))
            return;
          timer.stop();
          auto tree = dlg->findChild<QTreeWidget *>();
          saved = tree && tree->topLevelItemCount() == (i ? 2 : 3) &&
                  snap(dlg, i ? "padding" : "compare");
          dlg->accept();
        });
        timer.start(100);
        run.click();
        need(saved);
      }
      QTabWidget pages;
      buildCredits(pages);
      auto view = static_cast<QTextBrowser *>(pages.widget(0));
      bool shown = false;
      QTimer::singleShot(100, &pages, [&] {
        auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (dlg) {
          shown = dlg->windowTitle() == "しげるさん";
          dlg->accept();
        }
      });
      view->anchorClicked(QUrl("nrt:gift"));
      need(shown);
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-swap") {
      language.setCurrentIndex(1);
      tabs.setCurrentIndex(2);
      w.show();
      for (int i = 0; i < 4; i++) {
        groups.setCurrentIndex(i);
        if (i == 3)
          sw.choice.button(7)->click();
        else
          actions.setCurrentRow(i == 1 ? 4 : i == 2 ? 0 : 6);
        app.processEvents();
        QFile image(args[2] + QString::number(i) + ".png");
        need(image.open(QIODevice::NewOnly | QIODevice::WriteOnly));
        need(w.grab().save(&image, "PNG"));
      }
      return 0;
    }
    if (args.size() == 4 && args[1] == "--verify-roundtrip") {
      load({args[2]});
      need(run.isEnabled());
      const auto tasks = batch();
      need(!tasks.isEmpty());
      QByteArray report;
      QTextStream stream(&report, QIODevice::WriteOnly);
      for (const auto &task : tasks) {
        auto job = task.job;
        need(job.op == 1);
        auto plain = job.run(task.data).first();
        stream << job.type << ":1:";
        if (job.type == 'C' && ruleFor(db, job.id).allows(2)) {
          Job tool = job;
          tool.op = 2;
          tool.n = ruleFor(db, job.id).s;
          auto fixed = tool.run({plain}).first();
          tool.op = 3;
          need(tool.run({plain, fixed}).first() == plain);
          stream << "SOK:";
        }
        if (job.type == 'P' && smaProgram(job.id)) {
          need(matchesSma(task.data, plain));
          stream << "SMAOK:";
        }
        job.op = 0;
        Parts chips;
        QStringList names;
        need(splitChips(job, job.run({plain}).first(), db, 1, chips, names));
        need(chips.size() == task.data.size());
        for (int i = 0; i < chips.size(); ++i) {
          bool found = false;
          for (const auto &item : items)
            if (item.match["name"].toString() == names[i] && item.data == chips[i])
              found = true;
          need(found);
        }
        stream << "OK/0" << Qt::endl;
        need(stream.status() == QTextStream::Ok);
      }
      QFile result(args[3]);
      need(result.open(QIODevice::WriteOnly | QIODevice::NewOnly));
      if (result.write(report) != report.size() || !result.flush()) {
        result.remove();
        return 4;
      }
      return 0;
    }
    if (args.contains("--smoke")) {
      need(!validVerification("--verify-roundtrip", 5));
      need(!validVerification("--verify-unknown", 4));
      need(!validVerification("--verify-rom", 3));
      need(validVerification("--verify-svc", 5));
      need(!eligible(QJsonObject{{"id", 256}, {"t", "M"}}));
      need(eligible(QJsonObject{{"id", 265}, {"t", "C"}}));
      for (int id : {251, 253, 256, 257}) {
        Job test{id, 1, 0, 0, 'P', {}, {}};
        Parts input, output;
        QStringList labels;
        int count = id == 253 ? 4 : 2;
        for (int i = 0; i < count; ++i)
          input << B(8 * MB / count, char(i + 1));
        B bank(MB / 4, 42);
        auto decoded = test.run(Parts(input) << bank).first();
        need(matchesSma(Parts(input) << bank, decoded));
        need(!matchesSma(input, decoded));
        need(!matchesSma(Parts(input) << bank << bank, decoded));
        need(!matchesSma(Parts(input) << B(MB / 4, 43), decoded));
        test.op = 0;
        need(splitChips(test, test.run({decoded}).first(), db, 1, output, labels));
        input.prepend(bank);
        need(output == input && labels.first().contains("sma"));
      }
      for (int op : {8, 10, 17, 18, 19, 20, 21, 31, 33, 34, 35})
        for (int mode = 0; mode < 3; ++mode) {
          auto html = layoutExample(op, mode);
          need(html.contains("#135FA9") && html.contains("#AA420A"));
        }
      Items fake{Item{"sfix.sfix", "x", {}, {}, {}}};
      auto state = identifyBios(fake);
      need(state.missing.size() == 3 &&
           biosInfo(fake, state, false).contains("#905600"));
      state.files["sp-4x.sp1"] = "x";
      state.generated = true;
      state.files["000-lo.lo"] = "x";
      need(biosInfo(fake, state, false).contains("#175bbb") &&
           biosInfo(fake, state, false).contains("#00704f"));
      need(!QPixmap(":/about/egg.png").isNull());
      int aliases = 0;
      for (auto v : records)
        if (v.toObject().contains("wkName")) {
          ++aliases;
          need(wkFilename(v.toObject()) != v.toObject()["name"].toString());
        }
      need(aliases == 5);
      auto wk = identifyBios({}, false, true);
      need(wk.missing.contains("sp-s2.sp1") &&
           !wk.missing.contains("sp-4x.sp1"));
      auto diff = inspectBytes("abcde", "abXdYK", 0);
      need(diff.count == 3 && diff.total == 3 && diff.spans.last().start == 5);
      need(!inspectBytes("abc", "abc", 0).count);
      need(inspectBytes("abc", "", 0).total == 3);
      auto many =
          inspectBytes(B("ab").repeated(5000), B("ac").repeated(5000), 0);
      need(many.count == 5000 && many.spans.size() == 4096 &&
           many.total == 5000);
      auto pad = inspectBytes(B(256, 0) + B(256, char(255)) + "x" + B(255, 0),
                              {}, 256);
      need(pad.count == 2 && pad.total == 512 && pad.spans.last().end == 512);
      need(inspectBytes(B(257, 0), {}, 256).total == 257);
      need(byteExample(0, false, true).indexOf("ODD") <
           byteExample(0, false, true).indexOf("EVEN"));
      for (int k = 0; k < presets.size(); ++k) {
        auto p = presets[k];
        for (int size : {8, 256, 65536, 1048576}) {
          B raw(size, 0);
          for (int i = 0; i < size; i++)
            raw[i] = char(i * 13 + i / 257);
          auto lanes = checkedSwap({raw}, k, false, false, 1);
          need(lanes.size() == p.lanes);
          int chunk = p.width / 8 / p.lanes;
          for (int pos = 0; pos < size; ++pos) {
            int group = pos / chunk;
            int within = pos % chunk;
            if (p.kind.contains("SWAP"))
              within ^= 1;
            need(lanes[group % p.lanes].at(group / p.lanes * chunk + within) ==
                 raw.at(pos));
          }
          need(checkedSwap(lanes, k, true, false, 1).first() == raw);
          auto reversed = checkedSwap({raw}, k, false, true, 1);
          std::reverse(lanes.begin(), lanes.end());
          need(reversed == lanes &&
               checkedSwap(reversed, k, true, true, 1).first() == raw);
        }
      }
      for (auto pair :
           QList<QPair<QString, int>>{{"oddeven", 0}, {"ROM_LOAD16_SWAP", 2}}) {
        QFile alias(":/bswap/" + pair.first + ".txt");
        need(alias.open(QIODevice::ReadOnly));
        need(alias.readAll().simplified() ==
             presets[pair.second].setting().simplified());
      }
      need(checkedSwap({"1234", "2 0 0 1 1"}, presets.size(), false, false,
                       1) == Parts({"13", "24"}));
      Job nib{269, 33, 0, 0, 'C', {}, {}};
      B bytes(256, 0);
      for (int i = 0; i < 256; i++)
        bytes[i] = char(i);
      auto halves = nib.run({bytes});
      need(halves[0].at(0xab) == 10 && halves[1].at(0xab) == 11);
      nib.op = 34;
      need(nib.run(halves).first() == bytes);
      bool rejectedNibble = false;
      try {
        nib.run({"X", "Y"});
      } catch (...) {
        rejectedNibble = true;
      }
      need(rejectedNibble);
      nib.op = 35;
      auto flipped = nib.run({bytes});
      need(uchar(flipped.first().at(0xab)) == 0xba &&
           nib.run(flipped).first() == bytes);
      w.show();
      for (int l = 0; l < 4; l++) {
        language.setCurrentIndex(l);
        tabs.setCurrentIndex(2);
        for (int cat = 0; cat < 3; cat++) {
          groups.setCurrentIndex(cat);
          for (int i = 0; i < actions.count(); i++) {
            actions.setCurrentRow(i);
            app.processEvents();
            need(actions.verticalScrollBar()->maximum() == 0);
          }
        }
        groups.setCurrentIndex(3);
        sw.choice.button(7)->click();
        need(!actions.isVisible() && sw.isVisible() && !n.isVisible());
        sw.custom.click();
        need(n.isVisible());
      }
      groups.setCurrentIndex(4);
      need(actions.count() == 2 && tool() == 36);
      actions.setCurrentRow(1);
      need(threshold.isVisible() && tool() == 37);
      groups.setCurrentIndex(0);
      need(!app.windowIcon().isNull());
      Item unknown{"269-c_decrypted.bin", B("abc"), "deadbeef", "", {}};
      need(describe(unknown, db).quality == 1 && unknown.match.isEmpty());
      unknown.name = "269-p1.p1";
      need(describe(unknown, db).quality == -1);
      unknown.name = "unknown.bin";
      need(describe(unknown, db).quality == 0);
      Job nameJob{269, 1, 0, 0, 'C', {}, {}};
      need(cryptName(nameJob) == "269-c_decrypted.bin");
      nameJob.op = 8;
      need(toolNames(nameJob, "original.bin", 1).first() ==
           "original_swap.bin");
      nameJob.op = 0;
      nameJob.id = 271;
      nameJob.type = 'P';
      B joined(9 * MB, 0);
      joined[2] = 13;
      joined[8 * MB] = 91;
      Parts fragments;
      QStringList labels;
      need(splitChips(nameJob, joined, db, 1, fragments, labels) &&
           packP(fragments) == joined && labels.last() == "271-p3c.p3");
      tabs.setCurrentIndex(0);
      dirs[1].click();
      need(!layoutMode.isHidden());
      dirs[0].click();
      need(layoutMode.isHidden());
      QTemporaryDir temp(QDir::current().filePath("nrt-fill-XXXXXX"));
      need(temp.isValid());
      for (int i = 0; i < 4; i++) {
        language.setCurrentIndex(i);
        QTabWidget pages;
        buildCredits(pages);
        need(pages.count() == 4 && creditsHtml().contains("ScrapA") &&
             creditsHtml().contains("Shigeshigeru"));
        for (int k = 1; k < 4; k++)
          need(!static_cast<QPlainTextEdit *>(pages.widget(k))
                    ->toPlainText()
                    .isEmpty());
      }
      for (int i = 2; i >= 0; i--) {
        style = i;
        theme();
      }
      tabs.setCurrentIndex(2);
      for (auto x : QStringList{"a", "b", "c"})
        items << Item{x, x.toLatin1(), {}, {}, {}};
      table.setRowCount(3);
      for (int i = 0; i < 3; i++)
        paint(i);
      table.selectRow(0);
      table.moveRows(3);
      need(items[2].name == "a" && table.item(2, 0)->text() == "a");
      removeRows();
      need(items.size() == 2 && items.first().name == "b");
      table.selectAll();
      removeRows();
      need(items.isEmpty() && table.rowCount() == 0);
      log.appendPlainText("NRT テスト");
      auto txt = temp.filePath("log.txt");
      need(exportLog(txt) && !exportLog(txt));
      QFile logFile(txt);
      need(logFile.open(QIODevice::ReadOnly) &&
           logFile.readAll() == log.toPlainText().toUtf8());
      log.clear();
      for (int id : {251, 254, 255}) {
        auto rule = ruleFor(db, id);
        Item x{"m1.bin", B(rule.m, 0), {}, {}, {}};
        need(validateRom(rule, 5, {x}).isEmpty());
        Job fix{id, 5, 0, 0, 'M', {}, rule.key};
        x.data = fix.run({x.data}).first();
        need(m1(x.data, rule.key, false) == rule.key);
        need(!validateRom(rule, 5, {x}).isEmpty());
      }
      need(!validateRom(ruleFor(db, 269), 4,
                        {Item{"269-s.bin", B(524288, 0), {}, {}, {}}})
                .isEmpty());
      need(!validateRom(ruleFor(db, 269), 2,
                        {Item{"269-c.bin", B(8 * MB, 0), {}, {}, {}}})
                .isEmpty());
      for (int mode = 0; mode < 3; ++mode) {
        for (B prefix : {B(), B::fromHex("ff007e")}) {
          auto out = makeDummy(temp.path(), prefix, 65543, mode, "dummy.bin");
          QFile f(QDir(out).filePath("dummy.bin"));
          need(f.open(QIODevice::ReadOnly));
          auto bytes = f.readAll();
          need(bytes.size() == 65543 && bytes.startsWith(prefix));
          auto suffix = bytes.mid(prefix.size());
          if (mode < 2)
            need(suffix == B(suffix.size(), mode ? char(0xff) : 0));
          else
            need(suffix != B(suffix.size(), 0) &&
                 suffix != B(suffix.size(), char(0xff)));
        }
      }
      bool rejected = false;
      try {
        makeDummy(temp.path(), B("abc"), 2, 0, "small.bin");
      } catch (...) {
        rejected = true;
      }
      need(rejected);
      for (int i = 0; i < 4; i++) {
        language.setCurrentIndex(i);
        for (int j = 0; j < 3; j++) {
          tabs.setCurrentIndex(j);
          groups.setCurrentIndex(j);
          need(actions.count() == groupIds[j].size());
        }
        groups.setCurrentIndex(1);
        for (int row = 0; row < 4; row++) {
          actions.setCurrentRow(row);
          need(!toolGame.isEditable() && toolGame.findData(242) < 0);
          need(toolGame.count() == (row == 3 ? 3 : 22));
          need(n.isHidden() && capacity.isHidden());
          if (row == 3)
            need(toolGame.findData(269) < 0);
        }
        groups.setCurrentIndex(0);
        actions.setCurrentRow(6);
        need(tool() == 32 && run.isEnabled() && !dummyName.isHidden());
        n.setValue(8 * MB);
        need(capacity.text().trimmed() == "8 MiB");
        actions.setCurrentRow(5);
        need(!run.isEnabled() && dummyName.isHidden());
        tabs.setCurrentIndex(0);
        manual.setChecked(true);
        need(!dirs[0].isEnabled());
        manual.setChecked(false);
        need(dirs[0].isChecked());
      }
      w.show();
      app.processEvents();
      return 0;
    }
    if (args.size() == 5 && args[1] == "--make-bios") {
      load({args[2], args[3]});
      saveBoardBios(identifyBios(items, true), args[4]);
      return 0;
    }
    if (args.size() >= 4 &&
        (args[1] == "--verify-rom" || boardVerification(args[1]))) {
      auto inputs = args.mid(4);
      inputs.prepend(args[2]);
      load(inputs);
      if (args[1] == "--verify-rom") {
        need(run.isEnabled());
        QString report;
        bool warn = false;
        convert(batch(), args[3], 0, report, warn);
        return 0;
      }
      tabs.setCurrentIndex(1);
      need(!choices.isEmpty());
      if (args[1] == "--verify-wk")
        zipFormat.setCurrentIndex(1);
      if (args[1] == "--verify-ms5")
        need(source == "mslug5");
      if (args[1] == "--verify-ms5-mvs")
        need(source == "ms5pcb");
      for (int i = 0; i < choices.size(); i++) {
        dests[i].click();
        refresh();
        need(run.isEnabled() && plan.target == choices[i]);
        auto res = writeBoard(plan, records, args[3]);
        need(res.matched + int(plan.compat()) == res.report.size());
      }
      return 0;
    }
  } catch (...) {
    return 4;
  }
  w.show();
  int exitCode = app.exec();
  cfg.setValue("style", style);
  cfg.setValue("language", lang);
  cfg.setValue("geometry", w.saveGeometry());
  cfg.setValue("output", path.text());
  return exitCode;
}
