// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "swapmenu.h"

struct RangeReport {
  struct Span {
    qsizetype start, end;
    int value;
  };
  QList<Span> spans;
  qsizetype total = 0, count = 0;
  void add(qsizetype start, qsizetype end, int v) {
    if (start >= end)
      return;
    ++count;
    total += end - start;
    if (spans.size() < 4096)
      spans.append(Span{start, end, v});
  }
};
inline RangeReport inspectBytes(const B &a, const B &b, int minimum) {
  RangeReport r;
  if (minimum > 0) {
    for (qsizetype i = 0; i < a.size();) {
      int v = uchar(a[i]);
      auto start = i++;
      if (v != 0 && v != 255)
        continue;
      while (i < a.size() && uchar(a[i]) == v)
        ++i;
      if (i - start >= minimum)
        r.add(start, i, v);
    }
  } else {
    auto n = qMin(a.size(), b.size());
    for (qsizetype i = 0; i < n;) {
      if (a[i] == b[i]) {
        ++i;
        continue;
      }
      auto start = i++;
      while (i < n && a[i] != b[i])
        ++i;
      r.add(start, i, -1);
    }
    r.add(n, qMax(a.size(), b.size()), a.size() > n ? -2 : -3);
  }
  return r;
}
inline QString inspectTitle(int op) {
  return op == 36
             ? tr4("Binary comparison|バイナリ比較|二进制比较|二進位比較")
             : tr4("Find padding|ダミー領域検出|填充区域检测|填充區域偵測");
}
inline void showReport(QWidget &w, const Items &files, const RangeReport &r,
                       int minimum) {
  QDialog d(&w);
  d.resize(790, 490);
  d.setWindowTitle(inspectTitle(minimum ? 37 : 36));
  QVBoxLayout layout(&d);
  QStringList info;
  for (int i = 0; i < files.size(); i++)
    info << QString("%1    %2    (%3 B)")
                .arg(i ? "B" : "A", files[i].name)
                .arg(files[i].data.size());
  info << (minimum
               ? tr4("Candidates ≥ %1 B|候補 ≥ %1 B|候选 ≥ %1 B|候選 ≥ %1 B")
                     .arg(minimum)
           : r.count ? tr4("Different|不一致|不同|不同")
                     : tr4("Identical|完全一致|完全一致|完全一致")) +
              tr4("    %1 ranges   /   %2 B|    %1 区間   /   %2 B|    %1 段   "
                  "/   %2 B|    %1 段   /   %2 B")
                  .arg(r.count)
                  .arg(r.total);
  if (r.count > r.spans.size())
    info << tr4("First 4096 ranges "
                "shown|先頭4096区間のみ表示|仅显示前4096段|僅顯示前4096段");
  QLabel summary;
  summary.setTextFormat(Qt::PlainText);
  summary.setText(info.join("\n"));
  summary.setWordWrap(true);
  layout.addWidget(&summary);
  QTreeWidget table;
  table.setRootIsDecorated(false);
  table.setAlternatingRowColors(true);
  table.setHeaderLabels({tr4("Start|開始|开始|開始"),
                         tr4("Last byte|終了（含む）|末字节|末位元組"),
                         tr4("Length (B)|長さ (B)|长度 (B)|長度 (B)"),
                         minimum ? "HEX" : "A  ·  HEX",
                         minimum ? "" : "B  ·  HEX"});
  if (minimum)
    table.hideColumn(4);
  table.setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
  auto hex = [](qsizetype x) {
    return "0x" + QString::number(x, 16).toUpper().rightJustified(8, '0');
  };
  for (auto s : r.spans) {
    auto sample = [&](int i) -> QString {
      auto &v = files[i].data;
      if (s.start >= v.size())
        return "—";
      auto n = s.end - s.start;
      return QString(
                 v.mid(s.start, qMin<qsizetype>(n, 8)).toHex(' ').toUpper()) +
             (n > 8 ? " …" : "");
    };
    new QTreeWidgetItem(
        &table, QStringList{hex(s.start), hex(s.end - 1),
                            QString::number(s.end - s.start),
                            minimum ? (s.value ? "FF" : "00") : sample(0),
                            minimum ? "" : sample(1)});
  }
  for (int i = 0; i < 4; i++)
    table.setColumnWidth(i, i < 3 ? 116 : 205);
  table.setColumnWidth(4, 205);
  layout.addWidget(&table);
  QDialogButtonBox buttons(QDialogButtonBox::Close);
  buttons.button(QDialogButtonBox::Close)
      ->setText(tr4("Close|閉じる|关闭|關閉"));
  auto copy = buttons.addButton(tr4("Copy table|表をコピー|复制表格|複製表格"),
                                QDialogButtonBox::ActionRole);
  QObject::connect(copy, &QPushButton::clicked, [&] {
    QStringList lines = info;
    for (int i = -1; i < table.topLevelItemCount(); i++) {
      auto row = i < 0 ? table.headerItem() : table.topLevelItem(i);
      QStringList cols;
      for (int j = 0; j < (minimum ? 4 : 5); j++)
        cols << row->text(j);
      lines << cols.join("\t");
    }
    QApplication::clipboard()->setText(lines.join("\n"));
  });
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  layout.addWidget(&buttons);
  d.exec();
}

inline QString byteExample(int k, bool merge, bool rev) {
  auto p = presets.at(k);
  B bytes;
  for (int i = 0; i < 16; i++)
    bytes.append(char(i));
  auto lanes = checkedSwap({bytes}, k, false, rev, 1);
  QStringList colors = {"#135FA9", "#AA420A", "#007460", "#803DA7",
                        "#AB2451", "#426B11", "#4652AF", "#735023"};
  QStringList tags;
  tags.resize(16);
  QStringList lines;
  auto io = tr4("Input|入力|输入|輸入"), out = tr4("Output|出力|输出|輸出");
  for (int i = 0; i < lanes.size(); i++) {
    QString line = (merge ? io : out) + " " + QString::number(i + 1);
    if (k == 0)
      line += uchar(lanes[i][0]) ? " · ODD" : " · EVEN";
    line += " &nbsp; ";
    for (auto c : lanes[i]) {
      int id = lanes.size() == 1 ? c % 2 : i;
      tags[c] =
          QString(
              "<span "
              "style='background-color:%1;color:white'>&nbsp;%2&nbsp;</span>")
              .arg(colors[id],
                   QString::number(c, 16).rightJustified(2, '0').toUpper());
      line += tags[c];
    }
    lines << line;
  }
  QString main = (merge ? out : io) + " &nbsp; " + tags.join(" ");
  QString body;
  for (int i = 0; i < lines.size(); i++) {
    if (i)
      body += lines.size() > 2 && i % 2 ? " &nbsp; &nbsp; " : "<br>";
    body += lines[i];
  }
  return "<b>" + p.name() + "</b> &nbsp; " +
         tr4("Example · HEX|配置例 · HEX|示例 · HEX|範例 · HEX") + "<br>" +
         (merge ? body + "<br>↓<br>" + main : main + "<br>↓<br>" + body);
}

inline QString layoutExample(int op, int mode) {
  auto chip = [](QString s, int i) {
    return QString(
               "<span "
               "style='background-color:%1;color:white'>&nbsp;%2&nbsp;</span>")
        .arg(i ? "#AA420A" : "#135FA9", s);
  };
  auto input = tr4("Input|入力|输入|輸入"),
       output = tr4("Output|出力|输出|輸出");
  auto line = [](QString name, QString data) {
    return name + " &nbsp; " + data;
  };
  QString a, b, c, d;
  if (op >= 17 && op <= 20) {
    int unit = (op == 17 || op == 19) ? 1 : 2;
    B sample;
    for (int i = 0; i < 16; i++)
      sample.append(char(i));
    auto lanes = split(sample, 8, unit);
    for (int i = 0; i < 16; i++)
      a += chip(sample.mid(i, 1).toHex().toUpper(), (i / unit) % 2);
    for (int i = 0; i < 2; i++)
      for (char v : lanes[i])
        (i ? c : b) += chip(B(1, v).toHex().toUpper(), i);
    if (op <= 18) {
      d = a;
      a = b;
      b = c;
      c = d;
      d.clear();
    } else {
      d = c;
      c = b;
      b.clear();
    }
  } else if (op >= 33 && op <= 35) {
    for (auto pair :
         {QString("AB"), QString("3C"), QString("D2"), QString("4F")}) {
      auto hi = chip(pair.left(1), 0), lo = chip(pair.right(1), 1);
      a += hi + lo + " &nbsp; ";
      if (op == 35)
        c += lo + hi + " &nbsp; ";
      else {
        c += chip("0" + pair.left(1), 0) + " &nbsp; ";
        d += chip("0" + pair.right(1), 1) + " &nbsp; ";
      }
    }
    if (op == 34) {
      b = d;
      d.clear();
      a.swap(c);
    }
  } else if (op == 8 || op == 10 || op == 21 || op == 31) {
    for (int i = 0; i < 8; i++) {
      auto val = chip("0" + QString::number(i), op == 8 ? i % 2 : 0);
      auto extra = chip("A" + QString::number(i), 1);
      a += val;
      if (op == 8)
        c += chip("0" + QString::number(i ^ 1), (i ^ 1) % 2);
      if (op == 10)
        b += extra;
      if (op == 21) {
        if (i < 3)
          b += extra;
        c += i >= 2 && i < 5 ? chip("A" + QString::number(i - 2), 1) : val;
      }
      if (op == 31)
        c += chip(mode == 0 ? "00" : mode == 1 ? "FF" : "??", 1);
    }
    if (op == 10)
      c = a + b;
    if (op == 31)
      c = a + c;
  } else
    return {};
  auto rows = [&](QString name, QString x, QString y) {
    if (y.isEmpty())
      return line(name, x);
    return line(name + (op == 33 || op == 34 ? " 1 · HIGH" : " 1"), x) +
           "<br>" + line(name + (op == 33 || op == 34 ? " 2 · LOW" : " 2"), y);
  };
  return "<b>" + binaryTitle(op).toHtmlEscaped() + "</b> &nbsp; " +
         tr4("Example · HEX|配置例 · HEX|示例 · HEX|範例 · HEX") +
         (op == 21 ? " · +0x02" : "") + "<br>" + rows(input, a, b) +
         "<br>↓<br>" + rows(output, c, d);
}
