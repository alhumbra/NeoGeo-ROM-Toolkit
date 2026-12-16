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
struct SwapMenu : QWidget {
  QButtonGroup choice;
  QPushButton split, join;
  QButtonGroup mode;
  QCheckBox reverse;
  QPushButton custom;
  SwapMenu() {
    setObjectName("swapPanel");
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    auto buttons = new QHBoxLayout;
    layout->addLayout(buttons);
    for (auto b : {&split, &join}) {
      b->setCheckable(true);
      mode.addButton(b);
      buttons->addWidget(b);
    }
    split.setChecked(true);
    auto grid = new QGridLayout;
    grid->setSpacing(4);
    layout->addLayout(grid);
    for (int col = 0; col < 3; col++) {
      auto text = new QLabel(QString::number(16 << col) + " bit");
      text->setAlignment(Qt::AlignCenter);
      grid->addWidget(text, 0, col);
      grid->setColumnStretch(col, 1);
    }
    for (int i = 0; i < presets.size(); ++i) {
      auto p = presets[i];
      auto b = new QPushButton(p.kind);
      b->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
      b->setCheckable(true);
      choice.addButton(b, i);
      b->setToolTip(p.name() + (i == 0   ? " / oddeven"
                                : i == 2 ? " / ROM_LOAD16_SWAP"
                                         : ""));
      grid->addWidget(b,
                      p.kind == "BYTE"        ? 1
                      : p.kind == "WORD"      ? 2
                      : p.kind == "WORD_SWAP" ? 3
                                              : 4,
                      p.width == 16   ? 0
                      : p.width == 32 ? 1
                                      : 2);
    }
    choice.button(0)->setText("BYTE\nEVEN / ODD");
    choice.button(0)->setChecked(true);
    custom.setCheckable(true);
    choice.addButton(&custom, presets.size());
    layout->addWidget(&custom);
    layout->addWidget(&reverse);
  }
  void translate() {
    split.setText(tr4("Split|分割|拆分|分割"));
    join.setText(tr4("Join|結合|合并|合併"));
    custom.setText(tr4("External TXT|外部TXTを使用|外部TXT|外部TXT"));
    reverse.setText(
        tr4("Reverse file order|ファイル順を反転|反转文件顺序|反轉檔案順序"));
  }
  bool updateInfo(const Items &in, QLabel &detected, QLabel &note) {
    bool merge = join.isChecked();
    bool ext = custom.isChecked();
    choice.button(0)->setText(reverse.isChecked() ? "BYTE\nODD / EVEN"
                                                  : "BYTE\nEVEN / ODD");
    reverse.setVisible(!ext && presets[choice.checkedId()].lanes > 1);
    if (ext) {
      detected.setText("BSwap  /  TXT");
      note.setText(binaryHelp(merge ? 23 : 22));
      return in.size() >= 2 && (merge || in.size() == 2) &&
             in.last().data.size() <= 65536;
    }
    auto p = presets[choice.checkedId()];
    int count = merge ? p.lanes : 1, outputs = merge ? 1 : p.lanes;
    detected.setText(p.name());
    QString info =
        tr4("Input %1 / %2   →   %3 output(s)|選択 %1 / 必要 %2 本   →   出力 "
            "%3 本|输入 %1 / %2 → 输出 %3|輸入 %1 / %2 → 輸出 %3")
            .arg(in.size())
            .arg(count)
            .arg(outputs);
    if (p.lanes == 1 && !p.kind.contains("SWAP"))
      info += "\n" + tr4("Unchanged byte "
                         "order|並び替えなし（等倍コピー）|原样复制|原樣複製");
    else if (p.kind.contains("SWAP"))
      info += "\n" +
              tr4("Swap each byte "
                  "pair|2バイト単位で順序を交換|按双字节交换|按雙位元組交換");
    else
      info += "\n" + tr4("Interleave unit %1 B|交互配置の単位 %1 "
                         "バイト|交错单位 %1 B|交錯單位 %1 B")
                         .arg(p.width / 8 / p.lanes);
    bool ok = in.size() == count;
    if (ok) {
      for (auto &f : in)
        if (f.data.size() != in[0].data.size() ||
            f.data.size() % (p.width / 8 / count))
          ok = false;
      info += "\n" +
              (ok ? tr4("Each output |出力1本あたり |每个输出 |每個輸出 ") +
                        capacityText(int(in[0].data.size() * count / outputs))
                  : tr4("Check sizes and "
                        "alignment|同じ容量で処理単位の倍数にしてください。|"
                        "请检查大小和对齐|請檢查大小和對齊"));
    }
    note.setText(info);
    return ok;
  }
};
