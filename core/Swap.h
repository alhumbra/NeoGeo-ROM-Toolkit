// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "binarytools.h"
struct SwapPreset {
  int width;
  QString kind;
  int lanes;
  QString name() const {
    return "ROM_LOAD" + QString::number(width) + "_" + kind;
  }
  B setting() const {
    QFile file(":/bswap/" + name() + ".txt");
    if (!file.open(QIODevice::ReadOnly))
      return {};
    return file.readAll();
  }
};
inline const QList<SwapPreset> presets = {
    {16, "BYTE", 2},     {16, "WORD", 1}, {16, "WORD_SWAP", 1},
    {32, "BYTE", 4},     {32, "WORD", 2}, {32, "WORD_SWAP", 2},
    {32, "DWORD", 1},    {64, "BYTE", 8}, {64, "WORD", 4},
    {64, "WORD_SWAP", 4}};
inline Parts checkedSwap(Parts input, int index, bool combine, bool reverse,
                         int block) {
  B setting;
  if (index == presets.size()) {
    need(input.size() >= 2);
    setting = input.takeLast();
    reverse = false;
  } else {
    need(index >= 0 && index < presets.size());
    auto p = presets[index];
    setting = p.setting();
    block = 1;
    need(!setting.isEmpty() && input.size() == (combine ? p.lanes : 1));
    for (auto &b : input)
      need(b.size() == input.first().size() &&
           b.size() % (p.width / 8 / (combine ? p.lanes : 1)) == 0);
  }
  auto transform = [&](Parts data, bool merge) {
    if (reverse && merge)
      std::reverse(data.begin(), data.end());
    data << setting;
    auto out = route(data, block, merge);
    if (reverse && !merge)
      std::reverse(out.begin(), out.end());
    return out;
  };
  auto out = transform(input, combine);
  need(transform(out, !combine) == input);
  return out;
}
