// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include <QtCore>
inline int lang = 0;
inline QString tr4(const char *s) {
  return QString::fromUtf8(s).split('|').value(lang);
}
inline QStringList ops() {
  QStringList l;
  for (auto s :
       {"Encrypt|暗号化|加密|加密",
        "Decrypt|復号|解密|解密",
        "Extract S from plain C|平文CからS抽出|从明文C提取S|從明文C提取S",
        "Insert S into plain "
        "C|平文CにS格納・差し替え|替换明文C中的S|替換明文C中的S",
        "M1 check (plain)|M1診断（平文）|检查M1（明文）|檢查M1（明文）",
        "M1 fix • Shigeshigeru|M1修正・しげる氏|修复M1・しげる|修復M1・しげる",
        "Join P1–P3|P1–P3 結合|合并P1–P3|合併P1–P3",
        "Split P1–P3|P1–P3 分割|拆分P1–P3|拆分P1–P3",
        "Swap bytes • 16 bit|16bitバイト交換|16位字节交换|16位元組交換",
        "Cut range|指定範囲の切り出し|截取范围|擷取範圍",
        "Concatenate|順次結合|顺序合并|依序合併",
        "Split by size|指定サイズ分割|按大小拆分|按大小拆分",
        "C • MVS → svcpcb|C • MVS → svcpcb|C • MVS → svcpcb|C • MVS → svcpcb",
        "C • MVS → PCB (4)|C • MVS → PCB (4)|C • MVS → PCB (4)|C • MVS → PCB "
        "(4)",
        "C • PCB → MVS|C • PCB → MVS|C • PCB → MVS|C • PCB → MVS",
        "C • svcpcb → svcpcba|C • svcpcb → svcpcba|C • svcpcb → svcpcba|C • "
        "svcpcb → svcpcba",
        "C • svcpcba → svcpcb|C • svcpcba → svcpcb|C • svcpcba → svcpcb|C • "
        "svcpcba → svcpcb",
        "Interleave • byte|交互結合・1バイト|交错合并・1字节|交錯合併・1位元組",
        "Interleave • word|交互結合・2バイト|交错合并・2字节|交錯合併・2位元組",
        "Separate • byte|交互分離・1バイト|交错拆分・1字节|交錯拆分・1位元組",
        "Separate • word|交互分離・2バイト|交错拆分・2字节|交錯拆分・2位元組",
        "Replace at offset|指定位置に差し替え|按偏移替换|依偏移替換"})
    l << tr4(s);
  l << tr4("BSwap split + TXT|BSwap 分割＋設定TXT|BSwap 拆分＋配置TXT|BSwap "
           "拆分＋設定TXT")
    << tr4("BSwap join + TXT|BSwap 結合＋設定TXT|BSwap 合并＋配置TXT|BSwap "
           "合併＋設定TXT");
  l << "SVC • C + V → svcpcb" << "SVC • C + V → svcpcba";
  l << "SVC → svcpcb.zip" << "SVC → svcpcba.zip";
  l << "BIOS • sp-45 + japan-j3 → sp-4x.sp1";
  l << "Metal Slug 5 → ms5pcb.zip";
  l << "Metal Slug 5 PCB \u2192 mslug5.zip (MVS)";
  return l;
}
