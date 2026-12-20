// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include "Recipes.h"
#include "svc.h"

struct Task {
  Job job;
  Parts data;
};

QList<Task> planBatch(const Recipes &catalog, const Items &items, const QString &types,
                      const QSet<int> &selected, int direction);
QString convertBatch(const Recipes &catalog, const QList<Task> &jobs, const QString &dest,
                     int mode, QString &report, bool &warn);
bool matchesSma(const Parts &input, const B &plain);
void verifyRoundTrip(const QJsonObject &db, const Items &items, const QList<Task> &tasks,
                     const QString &path);
