// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include <QtCore>
inline bool boardVerification(const QString &cmd) {
  return cmd == "--verify-svc" || cmd == "--verify-ms5" || cmd == "--verify-ms5-mvs" ||
         cmd == "--verify-wk";
}

inline bool validVerification(const QString &cmd, int count) {
  if (cmd == "--verify-layouts" || cmd == "--verify-svc-tools")
    return count == 3;
  if (cmd == "--verify-roundtrip" || cmd == "--verify-rom")
    return count == 4;
  // Board conversions may include additional BIOS paths.
  return boardVerification(cmd) && count >= 4;
}
