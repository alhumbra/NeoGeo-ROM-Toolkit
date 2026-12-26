// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include <QtWidgets>
#include "core/Conversion.h"
#include "desktop.h"
#include "inspect.h"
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

class Workbench {
public:
  Workbench(QApplication &application, const Recipes &recipes, const QPixmap &icon)
      : app(application), catalog(recipes), cartridge(icon) {
    buildLayout();
    bindEvents();
  }
  int dispatch();

private:
  QApplication &app;
  const Recipes &catalog;
  const QPixmap &cartridge;
  const QJsonObject &db = catalog.db;
  const QJsonArray &records = catalog.records;
  QJsonObject games = catalog.games, routes = catalog.routes;
  bool eligible(const QJsonObject &row) const { return catalog.eligible(row); }
  Window w;
  QSettings cfg{app.applicationDirPath() + "/NRT.ini", QSettings::IniFormat};
  QLabel brand{" NRT "}, title{"NeoGeo ROM Toolkit"}, version{"  0.8.0   ALPHA"};
  QComboBox language;
  QLabel engineCredit{"Neo-CMC v3.3  ·  Original engine by ScrapA"};
  QPushButton settings, about, auditButton;
  void showAudit(const QString &cacheDir = {});
  QTabBar tabs;
  QPushButton add, folder, clear, up{"↑"}, down{"↓"}, hash{"CRC / SHA-1"};
  InputTable table{0, 8};
  QLabel empty;
  QLabel example;
  QLabel summary;
  QFrame card;
  QLabel head, detected, note, sz, off;
  QWidget rom, zip, tools;
  QButtonGroup direction;
  QPushButton dirs[3];
  QCheckBox checks[5];
  QString types = "PCMVS";
  QCheckBox manual;
  QComboBox layoutMode;
  QLabel formatLabel;
  QButtonGroup targets;
  QPushButton dests[2], bios;
  QComboBox zipFormat;
  QLabel biosList;
  QTabBar groups;
  QListWidget actions;
  SwapMenu sw;
  QList<QList<int>> groupIds = {{8, 9, 10, 11, 21, 31, 32},
                                {2, 3, 4, 5, 6, 7, 28},
                                {17, 18, 19, 20, 33, 34, 35},
                                {},
                                {36, 37}};
  QComboBox game, type, variant;
  QComboBox toolGame;
  int toolFilter = -1, lastHint = -1;
  QString lastInput;
  QSpinBox offset, n, threshold;
  QPushButton capacity;
  QMenu capacityMenu;
  QComboBox fillMode;
  QLineEdit dummyName{"dummy.bin"};
  QPushButton run;
  QPushButton browse, reveal, logs;
  QLineEdit path{cfg.value("output").toString()};
  QPushButton saveLog;
  QPlainTextEdit log;
  QString last;
  int style = qBound(0, cfg.value("style", 0).toInt(), 2);
  std::function<void()> redraw;
  Items items;
  QString source;
  int autoId = 0;
  QStringList choices;
  BoardPlan plan;

  void showHash(bool on);
  void showCapacity();
  void buildLayout();
  void theme();
  void translate();
  BoardPlan choosePlan(QString target);
  void identify();
  int tool();
  QList<int> selected();
  Items romInputs(int op);
  void refresh();
  void fillTools(int row);
  void paint(int i);
  void notify(const QString &message, int level);
  void error();
  void load(QStringList paths);
  void removeRows();
  bool exportLog(QString file);
  void pick();
  bool ask(QString msg);
  void bindEvents();
  QList<Task> batch();
  void execute();
  int smoke();
};
