// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "files.h"
#include "words.h"


// Write only the suffix. The input buffer remains immutable.
inline QString makeDummy(const QString &root, const B &prefix, int total,
                         int mode, const QString &name) {
  need(total > 0 && total <= 512 * MB && total >= prefix.size());
  need(mode >= 0 && mode <= 2 && safeLeaf(name));
  need(QRegularExpression("^[A-Za-z0-9_-]{1,96}[.][A-Za-z0-9]{1,12}$")
           .match(name)
           .hasMatch());
  auto dir = freshDirectory(root);
  QFile f(dir.filePath(name));
  auto cleanup = qScopeGuard([&] {
    f.close();
    if (f.isOpen())
      return;
    QDir().rmdir(dir.absolutePath());
  });
  need(f.open(QIODevice::NewOnly | QIODevice::WriteOnly));
  auto partial = qScopeGuard([&] { f.remove(); });
  need(f.write(prefix) == prefix.size());
  B block(65536, mode == 1 ? char(0xff) : 0);
  QRandomGenerator rng = QRandomGenerator::securelySeeded();
  for (int left = total - int(prefix.size()); left > 0;) {
    int bytes = qMin(left, int(block.size()));
    if (mode == 2) {
      for (int i = 0; i < bytes; i += 4) {
        quint32 v = rng.generate();
        memcpy(block.data() + i, &v, qMin(4, bytes - i));
      }
    }
    need(f.write(block.constData(), bytes) == bytes);
    left -= bytes;
  }
  need(f.flush() && f.size() == total);
  f.close();
  partial.dismiss();
  cleanup.dismiss();
  return dir.absolutePath();
}

inline QString capacityText(int bytes) {
  if (bytes >= MB && bytes % MB == 0)
    return QString::number(bytes / MB) + " MiB";
  if (bytes >= 1024 && bytes % 1024 == 0)
    return QString::number(bytes / 1024) + " KiB";
  return QLocale().toString(bytes) + " B";
}

inline QString binaryTitle(int id) {
  if (id == 33)
    return tr4(
        msg::kSplitNibbles);
  if (id == 34)
    return tr4(msg::kJoinNibbles);
  if (id == 35)
    return tr4(msg::kSwapNibbles);
  switch (id) {
  case 2:
    return tr4(msg::kExtractSFromDecryptedC);
  case 3:
    return tr4(msg::kInsertSIntoDecryptedC);
  case 4:
    return tr4(msg::kFBNeoM1CompatibilityCheck);
  case 5:
    return tr4(
        msg::kACANEOGEOM1FixByShigeshigeru);
  case 6:
    return tr4(msg::kJoinKOF2003PROMs);
  case 7:
    return tr4(msg::kSplitKOF2003PROM);
  case 8:
    return tr4(msg::kByteSwap16Bit);
  case 10:
    return tr4(msg::kJoinFiles);
  case 17:
  case 18:
    return tr4(msg::kInterleave) +
           QString("  %1bit").arg(id == 17 ? 8 : 16);
  case 19:
  case 20:
    return tr4(msg::kSeparate) +
           QString("  %1bit").arg(id == 19 ? 8 : 16);
  case 21:
    return tr4(msg::kReplaceAtOffset);
  case 28:
    return tr4(msg::kGenerateBIOSSp4xSp1);
  case 31:
    return tr4(msg::kPadFile);
  case 32:
    return tr4(
        msg::kCreateDummyFile);
  default:
    return ops().at(id);
  }
}

inline QString binaryHelp(int id) {
  if (id == 33)
    return tr4(msg::kOneFileToHighAndLowFiles) +
           "\nAB CD → 0A 0C + 0B 0D";
  if (id == 34)
    return tr4(msg::kSelectHighThenLowEqualSize00) +
           "\n0A 0C + 0B 0D → AB CD";
  if (id == 35)
    return tr4(msg::kSwap4BitHalvesOfEachByte) +
           "\nAB CD → BA DC";
  switch (id) {
  case 2:
    return tr4(msg::kReadSFromTheEndOfOne);
  case 3:
    return tr4(
        msg::kSelectDecryptedCThenSReplacesThe);
  case 4:
    return tr4(msg::kCompareOneDecryptedM1WithTheTitle);
  case 5:
    return tr4(
        msg::kFixOneDecryptedM1ForIDs251);
  case 6:
    return tr4(msg::kSelectP1P2AndP3InOrder);
  case 7:
    return tr4(msg::kSplitOne9MiBFileIntoP1);
  case 8:
    return tr4(msg::kReverseEachBytePair) +
           "\n12 34 56 78 → 34 12 78 56";
  case 9:
    return tr4(msg::kCopyTheGivenLengthFromTheOffset);
  case 10:
    return tr4(msg::kAppendSelectedFilesInTableOrder);
  case 11:
    return tr4(
        msg::kSplitOneFileIntoEqualParts);
  case 17:
  case 18:
    return tr4(msg::kAlternateTwoFilesIn1ByteUnits)
               .arg(id - 16) +
           (id == 17
                ? "\n01 02 + AA BB → 01 AA 02 BB"
                : "\n01 02 03 04 + AA BB CC DD\n→ 01 02 AA BB 03 04 CC DD");
  case 19:
  case 20:
    return tr4(msg::kSeparateAlternating1ByteUnitsSizePer)
        .arg(id - 18);
  case 21:
    return tr4(
        msg::kReplaceBytesInFile1WithFile);
  case 22:
  case 23:
    return tr4(msg::kPlaceTheTXTLastUse0For);
  case 31:
    return tr4(msg::kSelectOneFileExtendItsEndTo);
  case 32:
    return tr4(msg::kNoInputNeededUseASimpleName);
  default:
    return {};
  }
}
