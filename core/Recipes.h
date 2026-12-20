// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include "files.h"

struct Recipes {
  QJsonObject db, games, routes;
  QJsonArray records;
  QSet<QPair<int, QString>> encryptedTypes;
  int loadRecipes(const QString &path);
  bool eligible(const QJsonObject &row) const;
  B key(int id) const;
};
