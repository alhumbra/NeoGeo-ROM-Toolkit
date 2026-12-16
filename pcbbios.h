// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "files.h"

// Shigeshigeru (しげる), https://note.com/shigeshigeru/n/ne3dc6926a236
// Use the second 128 KiB bank, not the second half of the 512 KiB image.
constexpr int bankBytes = 0x20000;
inline B sandwich(const B &asia, const B &japan) {
  need(asia.size() == 4 * bankBytes && japan.size() == bankBytes);
  auto pair = japan + asia.mid(bankBytes, bankBytes);
  return pair + pair;
}
struct BoardBios {
  QMap<QString, B> files;
  QList<int> rows;
  QStringList missing;
  bool generated = false;
  int asia = -1, japan = -1;
};
BoardBios identifyBios(const Items &items, bool standalone = false,
                       bool kawaks = false) {
  BoardBios result;
  for (int i = 0; i < items.size(); i++) {
    auto &f = items.at(i);
    if (f.sha1 == "cdf1f49e3ff2bac528c21ed28449cf35b7957dc1" &&
        f.crc32 == "03cc9f6a")
      result.asia = i;
    if (f.sha1 == "e92910e20092577a4523a6b39d578a71d4de7085" &&
        f.crc32 == "dff6d41f")
      result.japan = i;
    if (!standalone && f.data.size() == 0x20000 && f.crc32 == "5a86cff2" &&
        f.sha1 == "5992277debadeb64d1c1c64b0a92d9293eaf7e4a" &&
        !result.files.contains("000-lo.lo")) {
      result.files.insert("000-lo.lo", f.data);
      result.rows << i;
    }
    if (!standalone && f.sha1 == "fd4a618cdcdbf849374f0a50dd8efe9dbab706c3" &&
        f.crc32 == "c2ea0cfd" && !result.files.contains("sfix.sfix")) {
      result.files.insert("sfix.sfix", f.data);
      result.rows << i;
    }
    if (kawaks && f.data.size() == 0x20000 && f.crc32 == "9036d879" &&
        !result.files.contains("sp-s2.sp1")) {
      result.files.insert("sp-s2.sp1", f.data);
      result.rows << i;
    }
    if (!kawaks && !standalone &&
        f.sha1 == "47047ed5b6062babc0a0bebcc30e4b3f021e115a" &&
        f.crc32 == "b4590283" && !result.files.contains("sp-4x.sp1")) {
      result.files.insert("sp-4x.sp1", f.data);
      result.rows << i;
    }
  }
  if (!kawaks && !result.files.contains("sp-4x.sp1") && result.asia >= 0 &&
      result.japan >= 0) {
    auto b = sandwich(items[result.asia].data, items[result.japan].data);
    if (crc(b) == "b4590283" &&
        sha(b) == "47047ed5b6062babc0a0bebcc30e4b3f021e115a") {
      result.generated = true;
      result.files.insert("sp-4x.sp1", b);
      result.rows << result.asia << result.japan;
    }
  }
  for (auto n : QStringList{kawaks ? "sp-s2.sp1" : "sp-4x.sp1", "sfix.sfix",
                            "000-lo.lo"})
    if (!result.files.contains(n))
      result.missing << n;
  return result;
}
QString saveBoardBios(const BoardBios &bios, const QString &root) {
  need(bios.generated);
  const auto b = bios.files.value("sp-4x.sp1");
  auto dest = QDir(root).filePath("sp-4x.sp1");
  if (QFileInfo::exists(dest))
    dest = freshDirectory(root).filePath("sp-4x.sp1");
  QFile f(dest);
  need(f.open(QIODevice::NewOnly | QIODevice::WriteOnly));
  if (f.write(b) != b.size() || !f.flush()) {
    f.remove();
    throw 1;
  }
  f.close();
  return dest;
}

inline QString biosInfo(const Items &items, const BoardBios &check, bool dark,
                        bool kawaks = false) {
  QStringList lines;
  for (QString name : QStringList{kawaks ? "sp-s2.sp1" : "sp-4x.sp1",
                                  "sfix.sfix", "000-lo.lo"}) {
    bool matched = check.files.contains(name),
         built = matched && check.generated && name == "sp-4x.sp1";
    bool named = false;
    for (const auto &f : items)
      if (QFileInfo(f.name).fileName().compare(name, Qt::CaseInsensitive) == 0)
        named = true;
    int state = built ? 0 : matched ? 1 : named ? 2 : 3;
    auto colors = dark
                      ? QStringList{"#82bcff", "#64dfa9", "#ffd274", "#ffa9ac"}
                      : QStringList{"#175bbb", "#00704f", "#905600", "#b22131"};
    QString info =
        QStringList{
            tr4("Auto-generated|自動生成済み|已自动生成|已自動產生"),
            tr4("Verified|照合済み|已验证|已驗證"),
            tr4("Mismatch · excluded|不一致・除外|不匹配・排除|不符・排除"),
            tr4("Missing|不足|缺失|缺少")}
            .at(state);
    if (matched && name == "sp-s2.sp1")
      info = "CRC32 ✓";
    lines << QString("<b>%1</b> &nbsp; <span style='color:%2'>%3</span>")
                 .arg(name, colors[state], info);
  }
  if (!check.missing.isEmpty())
    lines << tr4(
        "Optional for export. Missing files may fail "
        "audit.|"
        "不足していても出力できます。ROM監査ではエラーになる場合があります。|"
        "缺少时可导出，校验可能失败。|缺少時可匯出，校驗可能失敗。");
  return lines.join("<br>");
}
