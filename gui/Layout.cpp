// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"

void Workbench::showHash(bool on) {
  table.setColumnHidden(6, !on);
  table.setColumnHidden(7, !on);
  table.horizontalHeader()->setSectionResizeMode(0, on ? QHeaderView::Interactive
                                                       : QHeaderView::Stretch);
  if (on)
    table.setColumnWidth(0, 184);
}

void Workbench::showCapacity() { capacity.setText(capacityText(n.value()) + "    "); }

void Workbench::buildLayout() {
  w.setAcceptDrops(true);
  w.setWindowTitle("NeoGeo ROM Toolkit   /   0.8.0 Alpha");
  w.resize(1120, 800);
  w.setMinimumSize(960, 720);
  if (!app.arguments().contains("--smoke"))
    w.restoreGeometry(cfg.value("geometry").toByteArray());
  auto root = new QVBoxLayout(&w);
  root->setContentsMargins(22, 16, 22, 18);
  root->setSpacing(12);
  auto top = new QHBoxLayout;
  root->addLayout(top);
  brand.setPixmap(cartridge.scaledToHeight(56, Qt::SmoothTransformation));
  brand.setToolTip("NeoGeo ROM Toolkit");
  title.setObjectName("title");
  version.setObjectName("muted");
  language.addItems({"English", "日本語", "简体中文", "繁體中文"});
  language.setCurrentIndex(qBound(0, cfg.value("language", 0).toInt(), 3));
  top->addWidget(&brand);
  engineCredit.setObjectName("muted");
  auto identity = new QVBoxLayout;
  identity->setSpacing(0);
  identity->addWidget(&title);
  identity->addWidget(&engineCredit);
  top->addLayout(identity);
  top->addWidget(&version);
  top->addStretch();
  top->addWidget(&language);
  top->addWidget(&auditButton);
  QObject::connect(&auditButton,&QPushButton::clicked,[this]{showAudit();});
  top->addWidget(&settings);
  top->addWidget(&about);
  QObject::connect(&about, &QPushButton::clicked, [&] {
#ifdef Q_OS_WIN
    extern void playAboutKnock();
    playAboutKnock();
#endif
    showCredits(&w);
  });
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
  hash.setCheckable(true);
  for (auto b : {&add, &folder, &clear, &up, &down})
    files->addWidget(b);
  files->addStretch();
  files->addWidget(&hash);
  table.setDragDropMode(QAbstractItemView::DragDrop);
  table.setSelectionMode(QAbstractItemView::ExtendedSelection);
  table.horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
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
  showHash(false);
  QObject::connect(&hash, &QPushButton::toggled, [this](bool on) { showHash(on); });
  empty.setAlignment(Qt::AlignCenter);
  empty.setObjectName("empty");
  left->addWidget(&empty, 1);
  left->addWidget(&table, 1);
  example.setTextFormat(Qt::RichText);
  example.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  example.setStyleSheet(
      "padding:8px;border:1px solid #8899aa;border-radius:8px;font-size:12px;");
  example.setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  example.setWordWrap(true);
  left->addWidget(&example);
  summary.setObjectName("muted");
  left->addWidget(&summary);
  card.setObjectName("card");
  card.setFixedWidth(366);
  body->addWidget(&card);
  auto side = new QVBoxLayout(&card);
  side->setContentsMargins(15, 12, 15, 14);
  side->setSpacing(8);
  head.setObjectName("title");
  detected.setObjectName("accent");
  for (auto l : {&detected, &note, &summary}) {
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    l->setTextInteractionFlags(Qt::TextSelectableByMouse);
  }
  side->addWidget(&head);
  side->addWidget(&detected);
  for (auto p : {&rom, &zip, &tools})
    side->addWidget(p);
  auto rl = new QVBoxLayout(&rom);
  rl->setContentsMargins(0, 0, 0, 0);
  auto dirRow = new QHBoxLayout;
  rl->addLayout(dirRow);
  for (int i = 0; i < 3; i++) {
    dirs[i].setCheckable(true);
    direction.addButton(&dirs[i], i);
    dirRow->addWidget(&dirs[i]);
  }
  dirs[0].setChecked(true);
  auto regions = new QHBoxLayout;
  rl->addLayout(regions);
  for (int i = 0; i < 5; i++) {
    checks[i].setText(types.mid(i, 1));
    regions->addWidget(&checks[i]);
    checks[i].setChecked(true);
  }
  rl->addWidget(&manual);
  layoutMode.addItems({"", "MAME / FBNeo", "WinKawaks"});
  rl->addWidget(&formatLabel);
  rl->addWidget(&layoutMode);
  auto zl = new QVBoxLayout(&zip);
  zl->setContentsMargins(0, 0, 0, 0);
  zipFormat.addItems({"FBNeo / MAME", "WinKawaks 1.65"});
  zl->addWidget(&zipFormat);
  for (int i = 0; i < 2; i++) {
    dests[i].setCheckable(true);
    targets.addButton(&dests[i], i);
    zl->addWidget(&dests[i]);
  }
  biosList.setWordWrap(true);
  biosList.setTextFormat(Qt::RichText);
  zl->addWidget(&biosList);
  zl->addWidget(&bios);
  auto tl = new QVBoxLayout(&tools);
  tl->setContentsMargins(0, 0, 0, 0);
  groups.setObjectName("toolGroups");
  groups.setUsesScrollButtons(false);
  for (int i = 0; i < 5; i++)
    groups.addTab("");
  tl->addWidget(&groups);
  actions.setFixedHeight(7 * 30 + 6);
  actions.setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  actions.setUniformItemSizes(true);
  actions.setObjectName("toolList");
  actions.setWordWrap(true);
  actions.setTextElideMode(Qt::ElideNone);
  actions.setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  tl->addWidget(&actions);
  tl->addWidget(&sw);
  game.setEditable(true);
  game.setInsertPolicy(QComboBox::NoInsert);
  for (auto k : games.keys())
    game.addItem(k.rightJustified(3, '0') + "   " + games[k].toString(), k.toInt());
  game.completer()->setFilterMode(Qt::MatchContains);
  variant.addItems({"Standard", "h", "a"});
  type.addItems({"P", "C", "M", "V", "S"});
  side->addWidget(&game);
  toolGame.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
  side->addWidget(&toolGame);
  auto detail = new QHBoxLayout;
  side->addLayout(detail);
  detail->addWidget(&type);
  detail->addWidget(&variant);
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
  capacity.setMenu(&capacityMenu);
  for (int bytes = 65536; bytes <= 128 * MB; bytes *= 2) {
    auto preset = capacityMenu.addAction(capacityText(bytes));
    QObject::connect(preset, &QAction::triggered, [&, bytes] { n.setValue(bytes); });
  }
  showCapacity();
  QObject::connect(&n, &QSpinBox::valueChanged, [this] { showCapacity(); });
  sizes->addWidget(&capacity, 1, 2);
  fillMode.addItems({"00", "FF", "Random"});
  side->addWidget(&fillMode);
  side->addWidget(&dummyName);
  side->addWidget(&note);
  side->addStretch();
  run.setObjectName("primary");
  side->addWidget(&run);
  auto bottom = new QHBoxLayout;
  root->addLayout(bottom);
  path.setReadOnly(true);
  bottom->addWidget(&browse);
  bottom->addWidget(&path, 1);
  bottom->addWidget(&reveal);
  saveLog.setEnabled(false);
  bottom->addWidget(&logs);
  bottom->addWidget(&saveLog);
  log.setReadOnly(true);
  log.setMaximumHeight(90);
  log.hide();
  root->addWidget(&log);
  logs.setCheckable(true);
  QObject::connect(&logs, &QPushButton::toggled, &log, &QWidget::setVisible);
  reveal.setEnabled(false);
}
