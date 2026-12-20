// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include <QtCore>
#define need(yes) requireInput((yes), __FILE__, __LINE__)
inline void requireInput(bool yes, const char *file, int line) {
  if (!yes)
    throw QString("%1:%2").arg(file).arg(line);
}

namespace ExitCode {
inline constexpr int MissingRecipes = 2;
inline constexpr int InvalidRecipes = 3;
inline constexpr int Failed = 4;
inline constexpr int MissingIcon = 6;
} // namespace ExitCode
template <class F> bool tryOperation(F operation) {
  try {
    operation();
    return true;
  } catch (...) {
    return false;
  }
}
