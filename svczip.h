// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "files.h"
#include <minizip/zip.h>

// FBNeo NeoLoadCode(HARDWARE_SNK_P32) reconstructs four bytes at a time.
// The PCB set instead loads a flat 32 MiB file. Only the first 8 MiB are
// available from svc. The optional compatibility image is NOT a PCB dump.
// Solve for four bytes in the unused tail, leaving the program unchanged.
inline B svcCompatP(const B &p1, const B &p2) {
  need(p1.size() == 4 * MB && p2.size() == 4 * MB);
  B p = join({p1, p2}, 2);
  p.append(B(24 * MB, 0));
  auto prefix =
      crc32(0, reinterpret_cast<const Bytef *>(p.constData()), p.size() - 4);
  auto checksum = [&](quint32 v) {
    uchar buf[4];
    qToLittleEndian(v, buf);
    return quint32(crc32(prefix, buf, 4));
  };
  quint32 base = checksum(0), delta = 0x432cfdfcu ^ base;
  quint32 basis[32] = {}, mask[32] = {};
  for (int bit = 0; bit < 32; bit++) {
    quint32 m = 1u << bit, v = checksum(m) ^ base;
    for (int j = 31; j >= 0; j--)
      if (v & (1u << j)) {
        if (!basis[j]) {
          basis[j] = v;
          mask[j] = m;
          break;
        }
        v ^= basis[j];
        m ^= mask[j];
      }
  }
  quint32 value = 0;
  for (int j = 31; j >= 0; j--)
    if (delta & (1u << j)) {
      delta ^= basis[j];
      value ^= mask[j];
    }
  need(!delta && checksum(value) == 0x432cfdfcu);
  qToLittleEndian(value, p.data() + p.size() - 4);
  return p;
}
inline QString verifiedZip(const QString &root, const QString &target,
                 const QStringList &names, const Parts &parts) {
  need(safeLeaf(target) && !names.isEmpty() && names.size()==parts.size());
  need(!root.isEmpty() && QDir(root).exists());
  QSet<QString> seen;
  for (const auto &name : names) {
    need(safeArchiveLeaf(name) && !seen.contains(name.toLower()));
    seen.insert(name.toLower());
  }
  QDir dir(root);
  auto dest = dir.absoluteFilePath(target + ".zip");
  if (QFileInfo::exists(dest))
    dest = freshDirectory(root, target).filePath(target + ".zip");
  QTemporaryFile f(dir.absoluteFilePath(".nrt-XXXXXX.zip"));
  need(f.open());
  zlib_filefunc64_def io{};
  io.opaque = &f;
  io.zopen64_file = [](voidpf o, const void *, int) -> voidpf { return o; };
  io.zwrite_file = [](voidpf o, voidpf, const void *p, uLong n) -> uLong {
    return qMax<qint64>(0, static_cast<QFile *>(o)->write((const char *)p, n));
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
  auto z = zipOpen2_64("archive", APPEND_STATUS_CREATE, nullptr, &io);
  need(z);
  auto close = qScopeGuard([&] {
    if (z)
      zipClose(z, nullptr);
  });
  for (int i = 0; i < names.size(); i++) {
    auto name = names[i].toLatin1();
    need(!name.contains('/') && !name.contains('\\') && !name.contains(".."));
    zip_fileinfo info{};
    info.tmz_date.tm_year = 2000;
    info.tmz_date.tm_mday = 1;
    need(zipOpenNewFileInZip(z, name.constData(), &info, nullptr, 0, nullptr, 0,
                             nullptr, Z_DEFLATED, 1) == ZIP_OK);
    need(zipWriteInFileInZip(z, parts[i].constData(), parts[i].size()) ==
         ZIP_OK);
    need(zipCloseFileInZip(z) == ZIP_OK);
  }
  int rc = zipClose(z, nullptr);
  z = nullptr;
  need(rc == ZIP_OK && f.flush());
  f.close();
  const auto readback = scan({f.fileName()}, {});
  need(readback.size() == parts.size());
  for (int i = 0; i < parts.size(); i++)
    need(readback[i].name == names[i] && readback[i].data == parts[i]);
  need(f.rename(dest));
  f.setAutoRemove(false);
  return dest;
}

inline QString boardZip(const QString &root, const QString &target,
                 const QStringList &names, const Parts &parts) {
  need((target == "svcpcb" || target == "svcpcba" || target == "ms5pcb" ||
        target == "mslug5" || target == "svc") &&
       names.size() == parts.size());
  return verifiedZip(root,target,names,parts);
}
