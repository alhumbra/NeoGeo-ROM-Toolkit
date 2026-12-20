// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include <QtCore>
#include "i18n/Messages.h"
inline int lang = 0;
inline QString tr4(const char *s) {
  return QString::fromUtf8(s).split('|').value(lang);
}
inline QStringList ops() {
  QStringList l;
  for (auto s :
       {msg::kEncrypt,
        msg::kDecrypt,
        msg::kExtractSFromPlainC,
        msg::kInsertSIntoPlainC,
        msg::kM1CheckPlain,
        msg::kM1FixShigeshigeru,
        msg::kJoinP1P3,
        msg::kSplitP1P3,
        msg::kSwapBytes16Bit,
        msg::kCutRange,
        msg::kConcatenate,
        msg::kSplitBySize,
        msg::kCMVSSvcpcb,
        msg::kCMVSPCB4,
        msg::kCPCBMVS,
        msg::kCSvcpcbSvcpcba,
        msg::kCSvcpcbaSvcpcb,
        msg::kInterleaveByte,
        msg::kInterleaveWord,
        msg::kSeparateByte,
        msg::kSeparateWord,
        msg::kReplaceAtOffset2})
    l << tr4(s);
  l << tr4(msg::kBSwapSplitTXT)
    << tr4(msg::kBSwapJoinTXT);
  l << "SVC • C + V → svcpcb" << "SVC • C + V → svcpcba";
  l << "SVC → svcpcb.zip" << "SVC → svcpcba.zip";
  l << "BIOS • sp-45 + japan-j3 → sp-4x.sp1";
  l << "Metal Slug 5 → ms5pcb.zip";
  l << "Metal Slug 5 PCB \u2192 mslug5.zip (MVS)";
  return l;
}
