// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include <QtCore>
#include <minizip/ioapi.h>

// Create once. Never remove a path that we failed to create.
inline bool writeNewFile(const QString &name, const QByteArray &bytes) {
  QFile f(name);
  if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly))
    return false;
  if (f.write(bytes) == bytes.size() && f.flush())
    return true;
  f.remove();
  return false;
}

inline bool seekArchive(QFile &file, quint64 offset, int mode) {
  const qint64 base = mode == ZLIB_FILEFUNC_SEEK_END   ? file.size()
                      : mode == ZLIB_FILEFUNC_SEEK_CUR ? file.pos()
                                                       : 0;
  if (base < 0 || offset > quint64(std::numeric_limits<qint64>::max() - base))
    return false;
  return file.seek(base + qint64(offset));
}
