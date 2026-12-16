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
           tr4("S offset|格納開始位置|起始偏移|起始位置") + "  0x" +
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
    return tr4("Select a supported "
               "title.|対応タイトルを選択してください。|请选择支持的游戏。|"
               "請選擇支援的遊戲。");
  if (in.size() != (op == 3 ? 2 : 1)) {
    if (op == 3)
      return tr4("Select merged decrypted C and S together "
                 "(Ctrl).|結合済みの復号CとSをCtrlで同時選択してください。|"
                 "按Ctrl选择合并解密C和S。|按Ctrl選取合併解密C及S。");
    if (op == 2)
      return tr4("Select one merged decrypted C "
                 "file.|結合済みの復号Cを1本選択してください。|"
                 "选择一个合并解密C文件。|選取一個合併解密C檔案。");
    return tr4("Select one decrypted "
               "M1.|復号済M1を1本選択してください。|选择一个已解密M1。|"
               "選取一個已解密M1。");
  }
  for (int i = 0; i < in.size(); i++) {
    auto &x = in[i];
    auto id = hintId(x);
    if (id && id != r.id)
      return tr4("Title mismatch. Check the file and "
                 "game.|"
                 "タイトルが一致しません。選択ファイルとタイトルを確認してくだ"
                 "さい。|游戏不匹配，请检查选择。|遊戲不符，請確認選取內容。");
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
      return tr4("Check file type. Expected "
                 "|ファイルの種類を確認してください。必要な種類  "
                 "|请检查文件类型，需要 |請檢查檔案類型，需要 ") +
             type;
    if (!x.match.isEmpty()) {
      if (x.match["t"].toString() != type)
        return tr4("Wrong ROM type. Expected "
                   "|ROMの種類が異なります。必要な種類  |需要的类型 "
                   "|需要的類型 ") +
               type;
      if (x.match["op"].toInt() == 1)
        return tr4("Encrypted. Decrypt in ROM conversion "
                   "first.|暗号化済みです。先にROM変換で復号してください。|"
                   "请先在ROM转换中解密。|請先在ROM轉換中解密。");
    }
    int want = op >= 4 ? r.m : i ? r.s : r.c;
    if (x.data.size() != want)
      return type + tr4(" required | 必要容量 | 需要 | 需要 ") +
             capacityText(want) +
             tr4(" / selected | ／ 選択中 | / 已选 | / 已選 ") +
             capacityText(x.data.size());
  }
  if (op == 5) {
    const auto &b = in[0].data;
    if (m1(b, r.key, false) == r.key)
      return tr4("Key already matches. No fix "
                 "needed.|キーは一致しています。修正不要です。|"
                 "密钥已匹配，无需修复。|金鑰已符合，無需修復。");
    try {
      m1(b, r.key, true);
    } catch (...) {
      return tr4(
          "No usable M1 patch space. Check the "
          "input.|修正領域が使用中です。元の復号済M1を確認してください。|"
          "修复区域已占用。|修復區域已使用。");
    }
  }
  return {};
}
inline QString keyReport(const RomRule &r, const B &actual, bool fixed) {
  return (fixed
              ? tr4("Rechecked after fix|修正後の再診断|修复后复查|修復後複查")
              : tr4("FBNeo M1 check|FBNeo M1互換性診断|FBNeo M1检查|FBNeo "
                    "M1診斷")) +
         QString("   %1   %2\n").arg(r.id).arg(r.cmc) +
         tr4("Expected |期待キー  |预期密钥 |預期金鑰 ") +
         QString::fromLatin1(r.key.toHex().toUpper()) +
         tr4("   Actual |   算出キー  |   实际密钥 |   實際金鑰 ") +
         QString::fromLatin1(actual.toHex().toUpper()) + "\n" +
         (actual == r.key ? tr4("Key "
                                "matches.|正常。キーが一致しています。|"
                                "密钥一致。|金鑰相符。")
                          : tr4("Mismatch. FBNeo graphics may be "
                                "corrupted.|"
                                "キー不一致。FBNeoで画面が化ける可能性がありま"
                                "す。|密钥不符，FBNeo可能显示异常。|"
                                "金鑰不符，FBNeo可能顯示異常。"));
}
