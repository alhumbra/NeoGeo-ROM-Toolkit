// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include <QtWidgets>
#include "core/Swap.h"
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
    split.setText(tr4(msg::kSplit));
    join.setText(tr4(msg::kJoin));
    custom.setText(tr4(msg::kExternalTXT));
    reverse.setText(
        tr4(msg::kReverseFileOrder));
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
        tr4(msg::kInput123OutputS)
            .arg(in.size())
            .arg(count)
            .arg(outputs);
    if (p.lanes == 1 && !p.kind.contains("SWAP"))
      info += "\n" + tr4(msg::kUnchangedByteOrder);
    else if (p.kind.contains("SWAP"))
      info += "\n" +
              tr4(msg::kSwapEachBytePair);
    else
      info += "\n" + tr4(msg::kInterleaveUnit1B)
                         .arg(p.width / 8 / p.lanes);
    bool ok = in.size() == count;
    if (ok) {
      for (auto &f : in)
        if (f.data.size() != in[0].data.size() ||
            f.data.size() % (p.width / 8 / count))
          ok = false;
      info += "\n" +
              (ok ? tr4(msg::kEachOutput) +
                        capacityText(int(in[0].data.size() * count / outputs))
                  : tr4(msg::kCheckSizesAndAlignment));
    }
    note.setText(info);
    return ok;
  }
};
