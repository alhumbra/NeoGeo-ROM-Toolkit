// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "binarytools.h"
struct RomRule {
  int id = 0, c = 0, s = 0, m = 0;
  QString cmc;
  B key;
  bool embedded = false, check = false, fix = false;
  bool allows(int op) const {
    if (key.size() != 4 || (cmc != "CMC42" && cmc != "CMC50") ||
        ((key[2] == 0x2b) != (cmc == "CMC50")))
      return false;
    if (op == 2 || op == 3)
      return embedded && (s == 131072 || s == 524288) &&
             (c == 16 * MB || c == 32 * MB || c == 48 * MB || c == 64 * MB);
    if (!check || (m != 131072 && m != 262144 && m != 524288))
      return false;
    return op == 4 || (op == 5 && fix && (id == 251 || id == 254 || id == 255));
  }
  QString details(int op) const {
    if (op >= 4)
      return cmc + "   ·   M1  " + capacityText(m);
    return cmc + "   ·   C  " + capacityText(c) + "   ·   S  " +
           capacityText(s) + "\n" +
           tr4(msg::kSOffset) + "  0x" +
           QString::number(c - s, 16).toUpper();
  }
};
inline RomRule ruleFor(const QJsonObject &db, int id) {
  auto k = QString::number(id);
  auto v = db["romTools"].toObject()[k].toObject();
  return {id,
          v["c_size"].toInt(),
          v["s_size"].toInt(),
          v["m_size"].toInt(),
          v["cmc"].toString(),
          B::fromHex(db["keys"].toObject()[k].toString().toLatin1()),
          v["embedded_s"].toBool(),
          v["m1_check"].toBool(),
          v["m1_fix"].toBool()};
}
inline int hintId(const Item &x) {
  if (!x.match.isEmpty())
    return x.match["id"].toInt();
  return QRegularExpression("^([0-9]{3})[-_.]")
      .match(x.name)
      .captured(1)
      .toInt();
}
inline QString validateRom(const RomRule &r, int op, const Items &in) {
  if (!r.allows(op))
    return tr4(msg::kSelectASupportedTitle);
  if (in.size() != (op == 3 ? 2 : 1)) {
    if (op == 3)
      return tr4(msg::kSelectMergedDecryptedCAndSTogether);
    if (op == 2)
      return tr4(msg::kSelectOneMergedDecryptedCFile);
    return tr4(msg::kSelectOneDecryptedM1);
  }
  for (int i = 0; i < in.size(); i++) {
    auto &x = in[i];
    auto id = hintId(x);
    if (id && id != r.id)
      return tr4(msg::kTitleMismatchCheckTheFileAndGame);
    auto type = QString(op >= 4 ? "M" : i ? "S" : "C");
    auto namedType =
        QRegularExpression("^[0-9]{3}[-_.]([pcvms])",
                           QRegularExpression::CaseInsensitiveOption)
            .match(x.name)
            .captured(1)
            .toUpper();
    if (x.match.isEmpty() && ((!namedType.isEmpty() && namedType != type) ||
                              QStringList{"sfix.sfix", "000-lo.lo", "sp-4x.sp1",
                                          "sp-45.sp1", "japan-j3.bin"}
                                  .contains(x.name, Qt::CaseInsensitive)))
      return tr4(msg::kCheckFileTypeExpected) +
             type;
    if (!x.match.isEmpty()) {
      if (x.match["t"].toString() != type)
        return tr4(msg::kWrongROMTypeExpected) +
               type;
      if (x.match["op"].toInt() == 1)
        return tr4(msg::kEncryptedDecryptInROMConversionFirst);
    }
    int want = op >= 4 ? r.m : i ? r.s : r.c;
    if (x.data.size() != want)
      return type + tr4(msg::kRequired) +
             capacityText(want) +
             tr4(msg::kSelected) +
             capacityText(x.data.size());
  }
  if (op == 5) {
    const auto &b = in[0].data;
    if (m1(b, r.key, false) == r.key)
      return tr4(msg::kKeyAlreadyMatchesNoFixNeeded);
    try {
      m1(b, r.key, true);
    } catch (...) {
      return tr4(
          msg::kNoUsableM1PatchSpaceCheckThe);
    }
  }
  return {};
}
inline QString keyReport(const RomRule &r, const B &actual, bool fixed) {
  return (fixed
              ? tr4(msg::kRecheckedAfterFix)
              : tr4(msg::kFBNeoM1Check)) +
         QString("   %1   %2\n").arg(r.id).arg(r.cmc) +
         tr4(msg::kExpected) +
         QString::fromLatin1(r.key.toHex().toUpper()) +
         tr4(msg::kActual) +
         QString::fromLatin1(actual.toHex().toUpper()) + "\n" +
         (actual == r.key ? tr4(msg::kKeyMatches)
                          : tr4(msg::kMismatchFBNeoGraphicsMayBeCorrupted));
}
