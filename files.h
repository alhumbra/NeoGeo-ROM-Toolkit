// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "convert.h"
#include "core/FileIO.h"
#include <minizip/unzip.h>
inline bool safeLeaf(const QString &name) {
  static const QRegularExpression pattern(
      R"(\A[A-Za-z0-9_-]{1,128}(?:[.][A-Za-z0-9_-]{1,32})?\z)");
  static const QRegularExpression reserved(
      R"(\A(?:CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])(?:[.]|\z))",
      QRegularExpression::CaseInsensitiveOption);
  return pattern.match(name).hasMatch() && !reserved.match(name).hasMatch();
}
inline bool safeArchiveLeaf(const QString& name){
 if(safeLeaf(name))return true;
 if(name.size()>161||!safeLeaf(name.section('.',0,0)))return false;
 static const QRegularExpression multi(R"(\A[A-Za-z0-9_-]{1,128}(?:[.][A-Za-z0-9_-]{1,32}){2,}\z)");
 return multi.match(name).hasMatch();
}
struct Item {
  QString name;
  B data;
  QString crc32, sha1;
  QJsonObject match;
};
using Items = QList<Item>;
inline Items scan(QStringList paths, QJsonArray rows, qint64 left = 512 * MB,
           int remainingFiles = 1024) {
  need(left > 0 && left <= 512 * MB && remainingFiles > 0 && remainingFiles <= 1024 &&
       paths.size() <= remainingFiles);
  Items out;
  int entries = 0;
  auto add = [&](QString name, B bytes) {
    need(!bytes.isEmpty() && bytes.size() <= left && out.size() < remainingFiles);
    left -= bytes.size();
    Item x{name, bytes, crc(bytes), sha(bytes), {}};
    for (auto value : rows) {
      auto r = value.toObject();
      if (r["size"].toInt() == bytes.size() && r["crc"].toString() == x.crc32 &&
          (r["sha"].toString() == x.sha1 ||
           (r["sha"].toString().isEmpty() && r["wk"].toBool()))) {
        if (!r["sha"].toString().isEmpty()) {
          x.match = r;
          break;
        }
        if (x.match.isEmpty())
          x.match = r;
      }
    }
    out << x;
  };
  for (QString path : paths) {
    need(out.size() < remainingFiles && QFileInfo(path).isFile());
    if (path.endsWith(".zip", Qt::CaseInsensitive)) {
      // minizip's Windows API uses narrow paths. Read via Qt callbacks.
      QFile f(path);
      need(f.open(QIODevice::ReadOnly));
      zlib_filefunc64_def io = {};
      io.opaque = &f;
      io.zopen64_file = [](voidpf o, const void *, int) -> voidpf { return o; };
      io.zread_file = [](voidpf o, voidpf, void *p, uLong n) -> uLong {
        return qMax<qint64>(0, static_cast<QFile *>(o)->read((char *)p, n));
      };
      io.ztell64_file = [](voidpf o, voidpf) -> ZPOS64_T {
        return static_cast<QFile *>(o)->pos();
      };
      io.zseek64_file = [](voidpf o, voidpf, ZPOS64_T n, int mode) -> long {
        return seekArchive(*static_cast<QFile *>(o), n, mode) ? 0 : -1;
      };
      io.zclose_file = [](voidpf, voidpf) { return 0; };
      io.zerror_file = [](voidpf o, voidpf) {
        return int(static_cast<QFile *>(o)->error());
      };
      auto z = unzOpen2_64("archive", &io);
      need(z);
      auto done = qScopeGuard([&] { unzClose(z); });
      int state = unzGoToFirstFile(z);
      while (state == UNZ_OK) {
        unz_file_info64 info{};
        char name[4096] = {};
        need(unzGetCurrentFileInfo64(z, &info, name, sizeof name, nullptr, 0,
                                     nullptr, 0) == UNZ_OK &&
             info.size_filename < sizeof name);
        need(++entries <= 4096 && info.size_filename > 0 &&
             !memchr(name, 0, info.size_filename));
        QString entry = QDir::fromNativeSeparators(QString::fromUtf8(name));
        entry.replace(QChar(92), '/');
        need(!entry.startsWith('/') && !entry.contains(':') &&
             !entry.split('/').contains(".."));
        if (info.uncompressed_size) {
          need(out.size() < remainingFiles && !entry.endsWith('/'));
          need(info.uncompressed_size <= 128 * MB &&
               info.uncompressed_size <= quint64(left) &&
               unzOpenCurrentFile(z) == UNZ_OK);
          B bytes(info.uncompressed_size, 0);
          int pos = 0;
          while (pos < bytes.size()) {
            int n =
                unzReadCurrentFile(z, bytes.data() + pos, bytes.size() - pos);
            need(n > 0);
            pos += n;
          }
          need(unzCloseCurrentFile(z) == UNZ_OK);
          add(QFileInfo(entry).fileName(), bytes);
        }
        state = unzGoToNextFile(z);
      }
      need(state == UNZ_END_OF_LIST_OF_FILE);
    } else {
      QFile f(path);
      need(f.open(QIODevice::ReadOnly) && f.size() <= 128 * MB &&
           f.size() <= left);
      auto b = f.read(128 * MB);
      need(b.size() == f.size());
      add(QFileInfo(path).fileName(), b);
    }
  }
  need(!out.empty());
  return out;
}
inline QDir freshDirectory(QString root, QString prefix = "NRT") {
  need(!root.isEmpty() && QDir(root).exists());
  QDir parent(root);
  auto name = prefix + "-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
  need(parent.mkdir(name));
  return QDir(parent.absoluteFilePath(name));
}
inline QString saveParts(QString root, const Parts &parts, QStringList names = {},
                  QString prefix = "NRT") {
  need(!parts.empty());
  need(names.empty() || names.size() == parts.size());
  need(prefix == "NRT" || prefix == "svcpcb" || prefix == "svcpcba" ||
       prefix == "ms5pcb");
  auto d = freshDirectory(root, prefix);
  QStringList created;
  auto cleanup = qScopeGuard([&] {
    for (auto path : created)
      QFile::remove(path);
    QDir().rmdir(d.absolutePath());
  });
  int i = 0;
  for (auto &b : parts) {
    ++i;
    auto name = names.empty() ? QString("part-%1.bin").arg(i, 2, 10, QChar('0'))
                              : names.at(i - 1);
    need(safeLeaf(name));
    const auto path = d.filePath(name);
    need(writeNewFile(path, b));
    created << path;
  }
  cleanup.dismiss();
  return d.path();
}
