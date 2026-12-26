// NRT ROM audit. See NOTICE.txt.
#pragma once
#include "files.h"
namespace audit {
using Catalog = QMap<QString, QJsonArray>;
enum State {
  Exact,
  CrcOnly,
  Missing,
  Required,
  Optional,
  NoDump,
  Mismatch,
  Ambiguous,
  Extra,
  Shared,
  Unsafe
};
struct Row {
  QString name;
  int input;
  State state;
  QJsonObject spec;
};
Catalog parse(QIODevice &, const QSet<QString> &);
Catalog internal(const QJsonArray &, bool);
bool isCache(const QString &);
bool save(const QString &, const Catalog &);
Catalog load(const QString &);
QList<Row> compare(const QJsonArray &, const Items &);
QString exportZip(QString, QString, const QJsonArray &, const Items &);
QStringList ranked(const Catalog &, const Items &);
} // namespace audit
