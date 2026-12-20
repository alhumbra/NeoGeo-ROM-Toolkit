// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "files.h"
#include "words.h"
#include <QtWidgets>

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
        "Split nibbles|ニブル分離（上位・下位）|拆分半字节|分離半位元組");
  if (id == 34)
    return tr4("Join nibbles|ニブル結合（上位＋下位）|合并半字节|合併半位元組");
  if (id == 35)
    return tr4("Swap nibbles|ニブル交換（上位↔下位）|交换半字节|交換半位元組");
  switch (id) {
  case 2:
    return tr4("Extract S from Decrypted "
               "C|復号済CからS抽出|从已解密C提取S|從已解密C擷取S");
  case 3:
    return tr4("Insert S into Decrypted "
               "C|復号済CにS格納・差し替え|写入或替换已解密C中的S|"
               "寫入或替換已解密C中的S");
  case 4:
    return tr4("FBNeo M1 Compatibility Check|FBNeo M1互換性診断|FBNeo "
               "M1兼容性检查|FBNeo M1相容性診斷");
  case 5:
    return tr4(
        "ACANEOGEO M1 Fix by Shigeshigeru|アケアカネオジオ "
        "M1修正・しげるさん|ACANEOGEO M1修复・しげる|ACANEOGEO M1修復・しげる");
  case 6:
    return tr4("Join KOF2003 P-ROMs|KOF2003 P-ROM結合|合并KOF2003 "
               "P-ROM|合併KOF2003 P-ROM");
  case 7:
    return tr4("Split KOF2003 P-ROM|KOF2003 P-ROM分割|拆分KOF2003 "
               "P-ROM|分割KOF2003 P-ROM");
  case 8:
    return tr4("Byte swap "
               "(16-bit)|バイトスワップ（16bit）|字节交换（16位）|"
               "位元組交換（16位元）");
  case 10:
    return tr4("Join files|ファイル結合|合并文件|合併檔案");
  case 17:
  case 18:
    return tr4("Interleave|インターリーブ（交互結合）|交错合并|交錯合併") +
           QString("  %1bit").arg(id == 17 ? 8 : 16);
  case 19:
  case 20:
    return tr4("Separate|セパレート（交互分離）|交错拆分|交錯分離") +
           QString("  %1bit").arg(id == 19 ? 8 : 16);
  case 21:
    return tr4("Replace at "
               "offset|バイナリ差し替え（位置指定）|指定位置替换|指定位置替換");
  case 28:
    return tr4("Generate BIOS sp-4x.sp1|BIOS生成 sp-4x.sp1|生成BIOS "
               "sp-4x.sp1|產生BIOS sp-4x.sp1");
  case 31:
    return tr4("Pad file|ダミーフィル|填充文件|填充檔案");
  case 32:
    return tr4(
        "Create dummy file|ダミーファイル生成|生成占位文件|建立虛擬檔案");
  default:
    return ops().at(id);
  }
}

inline QString binaryHelp(int id) {
  if (id == 33)
    return tr4("One file to high and low files, each the same "
               "size.|1本を上位・下位の2本に分離。各出力は元と同容量です。|"
               "拆分高低位，各与原文件等长。|拆分高低位，各與原檔等長。") +
           "\nAB CD → 0A 0C + 0B 0D";
  if (id == 34)
    return tr4("Select high then low, equal size, 00–0F "
               "only.|上位、下位の順に同容量の2本を選択。各バイトは00～0F。|"
               "先高后低，等长，仅00–0F。|先高後低，等長，僅00–0F。") +
           "\n0A 0C + 0B 0D → AB CD";
  if (id == 35)
    return tr4("Swap 4-bit halves of each "
               "byte.|1本の各バイトで上下4ビットを交換します。|"
               "交换每字节高低4位。|交換每個位元組的高低4位。") +
           "\nAB CD → BA DC";
  switch (id) {
  case 2:
    return tr4("Read S from the end of one decrypted "
               "C.|復号済Cの末尾から指定容量のSを抽出します。|"
               "从已解密C末尾提取指定大小的S。|從已解密C尾端擷取指定大小的S。");
  case 3:
    return tr4(
        "Select decrypted C, then S. Replaces the "
        "tail.|復号済C、Sの順に並べて選択。Cの末尾を更新します。|"
        "依次选择已解密C和S，替换C末尾。|依序選擇已解密C和S，替換C尾端。");
  case 4:
    return tr4("Compare one decrypted M1 with the title "
               "key.|復号済M1と選択タイトルのキーを比較します。|"
               "比较解密M1与游戏密钥。|比較解密M1與遊戲金鑰。");
  case 5:
    return tr4(
        "Fix one decrypted M1 for IDs 251, 254 or "
        "255.|復号済M1の互換性を修正します。対象は251・254・255。|"
        "修复解密M1，支持251、254、255。|修復解密M1，支援251、254、255。");
  case 6:
    return tr4("Select P1, P2 and P3 in "
               "order.|P1、P2、P3の順に並べて結合します。|"
               "按P1、P2、P3顺序合并。|依P1、P2、P3順序合併。");
  case 7:
    return tr4("Split one 9 MiB file into P1–P3.|9 "
               "MiBのファイルをP1～P3に分割します。|将9 "
               "MiB文件拆为P1至P3。|將9 MiB檔案分為P1至P3。");
  case 8:
    return tr4("Reverse each byte "
               "pair.|2バイトごとに順序を入れ替えます。|每两个字节交换。|"
               "每兩個位元組交換。") +
           "\n12 34 56 78 → 34 12 78 56";
  case 9:
    return tr4("Copy the given length from the "
               "offset.|開始位置から指定バイト数を切り出します。|"
               "从偏移处截取指定长度。|從偏移處擷取指定長度。");
  case 10:
    return tr4("Append selected files in table "
               "order.|表の上から順にそのまま連結します。|按表格顺序直接合并。|"
               "依表格順序直接合併。");
  case 11:
    return tr4(
        "Split one file into equal "
        "parts.|指定容量で均等に分割します。割り切れる容量を指定してください。|"
        "按指定大小均分，必须整除。|按指定大小均分，必須整除。");
  case 17:
  case 18:
    return tr4("Alternate two files in %1-byte "
               "units.|2ファイルを%1バイトずつ交互に結合します。|每%"
               "1字节交错合并两个文件。|每%1位元組交錯合併兩個檔案。")
               .arg(id - 16) +
           (id == 17
                ? "\n01 02 + AA BB → 01 AA 02 BB"
                : "\n01 02 03 04 + AA BB CC DD\n→ 01 02 AA BB 03 04 CC DD");
  case 19:
  case 20:
    return tr4("Separate alternating %1-byte units. Size per "
               "output.|%1バイトずつ交互に分離。容量は出力1本分です。|每%"
               "1字节交错拆分，指定单个输出大小。|每%"
               "1位元組交錯拆分，指定單個輸出大小。")
        .arg(id - 18);
  case 21:
    return tr4(
        "Replace bytes in file 1 with file 2 at the offset. Size stays "
        "fixed.|"
        "1本目の指定位置から2本目の内容に差し替えます。全体の容量は変わりません"
        "。|在指定位置用第二个文件覆盖第一个文件中的数据，大小不变。|"
        "在指定位置用第二個檔案覆蓋第一個檔案中的資料，大小不變。");
  case 22:
  case 23:
    return tr4("Place the TXT last. Use 0 for bit "
               "units.|設定TXTを最後に配置。容量0でビット単位に切り替えます。|"
               "配置TXT放最后，0为位单位。|設定TXT放最後，0為位元單位。");
  case 31:
    return tr4("Select one file. Extend its end to the total "
               "size.|1本選択。指定した合計容量まで末尾を埋めます。|"
               "选择一个文件，填充末尾至指定总大小。|"
               "選擇一個檔案，填充末端至指定總大小。");
  case 32:
    return tr4("No input needed. Use a simple name like "
               "dummy.bin.|入力不要。英数字のファイル名と拡張子を指定します。|"
               "无需输入文件。请指定英文文件名和扩展名。|"
               "無需輸入檔案。請指定英文檔名與副檔名。");
  default:
    return {};
  }
}
