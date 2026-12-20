// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include "identity.h"

struct ToolRequest {
  Job job;
  Parts data;
  QString sourceName, outputName;
  int fill, preset;
  bool reverseOrder;
  RomRule rule;
};

QString runTool(const ToolRequest &request, const QString &dest, QString &report);
