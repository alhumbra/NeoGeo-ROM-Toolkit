// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"

BoardPlan Workbench::choosePlan(QString target) {
  if (source == "svc" || source == "mslug5" || source == "ms5pcb")
    return planBoard(items, records, target == "svcpcba", true, source != "svc",
                     source == "ms5pcb", {}, {}, zipFormat.currentIndex() == 1);
  return planBoard(items, records, false, true, false, false, source, target,
                   zipFormat.currentIndex() == 1);
}

void Workbench::identify() {
  source.clear();
  autoId = 0;
  choices.clear();
  QSet<QString> found;
  for (auto &x : items) {
    const auto r = x.match;
    int id = r["id"].toInt(x.name.left(3).toInt());
    if (!autoId && game.findData(id) >= 0)
      autoId = id;
    for (QJsonValue v : records) {
      auto set = v["set"].toString();
      if (v["t"].toString() == "C" && routes.contains(set) &&
          x.data.size() == v["size"].toInt() &&
          ((x.crc32 == v["crc"].toString() && x.sha1 == v["sha"].toString()) ||
           x.name.compare(v["name"].toString(), Qt::CaseInsensitive) == 0))
        found.insert(set);
    }
  }
  if (found.size() == 1) {
    source = *found.begin();
    for (auto t : routes[source].toArray())
      choices << t.toString();
  }
  if (autoId && !manual.isChecked())
    game.setCurrentIndex(game.findData(autoId));
  if (!items.isEmpty() && !manual.isChecked())
    type.setCurrentText(items.first().match.value("t").toString());
  if (!choices.isEmpty() && targets.checkedId() < 0)
    dests[0].setChecked(true);
}

int Workbench::tool() {
  if (groups.currentIndex() == 3)
    return sw.join.isChecked() ? 23 : 22;
  return groupIds.value(groups.currentIndex()).value(actions.currentRow(), 8);
}

QList<int> Workbench::selected() {
  QList<int> rows;
  for (int i = 0; i < items.size(); i++)
    if (table.item(i, 0)->isSelected())
      rows << i;
  return rows;
}

Items Workbench::romInputs(int op) {
  Items in;
  for (int i : selected())
    in << items[i];
  if (op == 3 && in.size() == 2 && in[0].data.size() < in[1].data.size())
    in.swapItemsAt(0, 1);
  return in;
}

void Workbench::refresh() {
  int tab = tabs.currentIndex(), a = tool();
  bool r = tab == 0, z = tab == 1, t = tab == 2, m = r && manual.isChecked();
  rom.setVisible(r);
  zip.setVisible(z);
  tools.setVisible(t);
  sw.setVisible(groups.currentIndex() == 3);
  actions.setVisible(groups.currentIndex() != 3);
  table.setVisible(!items.isEmpty());
  empty.setVisible(items.isEmpty());
  up.setVisible(t || m);
  down.setVisible(t || m);
  folder.setVisible(!z);
  bool encryption = r && direction.checkedId() == 1;
  layoutMode.setVisible(encryption);
  formatLabel.setVisible(encryption);
  game.setVisible(m);
  bool special = t && a >= 2 && a <= 5;
  toolGame.setVisible(special);
  if (special) {
    QSignalBlocker guard(&toolGame);
    auto in = romInputs(a);
    int hint = in.isEmpty() ? 0 : hintId(in.first());
    auto input = in.isEmpty() ? QString() : in.first().sha1;
    toolGame.setPlaceholderText(tr4(msg::kSelectGame));
    if (toolFilter != a) {
      int old = toolGame.currentData().toInt();
      toolGame.clear();
      for (int i = 0; i < game.count(); i++) {
        int id = game.itemData(i).toInt();
        if (ruleFor(db, id).allows(a))
          toolGame.addItem(game.itemText(i), id);
      }
      toolGame.setCurrentIndex(toolGame.findData(hint ? hint : old));
      toolFilter = a;
    } else if (input != lastInput || hint != lastHint) {
      toolGame.setCurrentIndex(toolGame.findData(hint));
    }
    lastInput = input;
    lastHint = hint;
  }
  type.setVisible(m);
  variant.setVisible(m);
  bool size = t && (a == 9 || a == 11 || a == 19 || a == 20 ||
                    ((a == 22 || a == 23) && sw.custom.isChecked()) || a == 31 || a == 32),
       pos = t && (a == 9 || a == 21);
  n.setVisible(size);
  sz.setVisible(size);
  capacity.setVisible(size);
  fillMode.setVisible(t && (a == 31 || a == 32));
  dummyName.setVisible(t && a == 32);

  offset.setVisible(pos);
  off.setVisible(pos);
  for (int k = 0; k < 5; k++) {
    bool available = false;
    for (const auto &x : items)
      if (eligible(x.match) && x.match["t"].toString() == types.mid(k, 1))
        available = true;
    checks[k].setVisible(!m);
    checks[k].setEnabled(available);
  }
  dirs[0].setEnabled(!m);
  int idx = targets.checkedId();
  bool ok = !items.isEmpty();
  note.clear();
  detected.setText(autoId ? (autoId == 268   ? QString("268   Metal Slug 5")
                             : autoId == 269 ? QString("269   SVC CHAOS")
                                             : game.itemText(game.findData(autoId)))
                          : QString());
  summary.setStyleSheet("");
  summary.setText(QString::number(items.size()) + tr4(msg::kFiles));
  if (z) {
    detected.setText(source.isEmpty() ? tr4(msg::kLoadOneMS5OrSVCZIP) : source + ".zip   →");
    for (int i = 0; i < 2; i++) {
      dests[i].setVisible(i < choices.size());
      dests[i].setText(choices.value(i) + ".zip");
    }
    ok = idx >= 0 && idx < choices.size();
    bool showBios = !ok || (choices[idx] != "svc" && choices[idx] != "mslug5");
    bios.setVisible(showBios);
    biosList.setVisible(showBios);
    if (showBios)
      biosList.setText(biosInfo(items,
                                identifyBios(items, false, zipFormat.currentIndex() == 1),
                                w.palette().color(QPalette::Window).lightness() < 128,
                                zipFormat.currentIndex() == 1));
    if (ok) {
      plan = choosePlan(choices[idx]);
      ok = plan.ready();
      QStringList lines;
      if (!ok)
        lines << tr4(msg::kMissing) + QString("  ") + plan.missing.join(", ");
      else
        lines << "✓   P    C    M    V";
      if (plan.compat())
        lines << tr4(msg::kCompatiblePSHA1Differs);
      if (plan.target == "svc" || plan.target == "mslug5")
        lines << tr4(msg::kUseNeogeoZipSeparately);
      if (plan.modified)
        lines << "⚠   CRC / SHA-1";
      note.setText(lines.join("\n"));
    }
  } else if (r && !m) {
    QSet<int> ids;
    QStringList present;
    QSet<int> modes;
    int count = 0;
    for (auto &x : items) {
      const auto v = x.match;
      if (!eligible(v))
        continue;
      int k = types.indexOf(v["t"].toString());
      if (v.isEmpty() || k < 0 || k >= 5)
        continue;
      if (checks[k].isChecked()) {
        modes.insert(v["op"].toInt());
        ids.insert(v["id"].toInt());
        count++;
        if (!present.contains(types.mid(k, 1)))
          present << types.mid(k, 1);
      }
    }
    ok = count && ids.size() == 1 && !source.contains("pcb");
    note.setText(source.contains("pcb") ? tr4(msg::kUseZIPConversionForPCBSets)
                 : ids.size() > 1       ? tr4(msg::kLoadOneGame)
                 : count ? present.join(" + ") +
                               QString("   ·   %1 / %2").arg(count).arg(items.size()) +
                               tr4(msg::kConvertible)
                         : tr4(msg::kUnknownROMsRequireManualSettings));
    if (ok) {
      auto label = direction.checkedId() ? ops()[direction.checkedId() - 1]
                   : modes.size() == 1   ? ops()[*modes.begin()]
                                         : tr4(msg::kByROMType);
      note.setText(label + "   /   " + note.text());
    }
  } else {
    ok = !selected().isEmpty();
    note.setText(tr4(msg::kSelectRowsInInputOrder));
    if (t && a == 28) {
      ok = identifyBios(items, true).generated;
      note.setText(QString(ok ? "✓ " : "") +
                   "sp-45.sp1 + japan-j3.bin\n→ sp-4x.sp1   •   しげる");
    }
    if (t && a != 28 && a < 36)
      note.setText(binaryHelp(a));
    if (t && (a == 6 || a == 7))
      detected.setText("271   KOF2003");
    if (t && (a == 31 || a == 32)) {
      auto rows = selected();
      ok = a == 32 ? !dummyName.text().trimmed().isEmpty() && n.value() > 0
                   : rows.size() == 1 && n.value() >= items[rows.first()].data.size();
      detected.setText(a == 32 ? QString() : tr4(msg::kTotalOutputSize));
    }
  }
  if (special) {
    auto rule = ruleFor(db, toolGame.currentData().toInt());
    auto in = romInputs(a);
    QString issue = validateRom(rule, a, in);
    ok = issue.isEmpty();
    detected.setText(rule.allows(a) ? rule.details(a) : QString());

    if (!ok)
      note.setText(issue);
    else if (a == 3)
      note.setText(tr4(msg::kReplaceSInANewCopyOf));
  }
  if (t && (a == 6 || a == 7)) {
    auto rows = selected();
    ok = a == 6 ? rows.size() == 3 && items[rows[0]].data.size() == 4 * MB &&
                      items[rows[1]].data.size() == 4 * MB && items[rows[2]].data.size() == MB
                : rows.size() == 1 && items[rows.first()].data.size() == 9 * MB;
    if (!ok)
      note.setText(a == 6 ? "P1  4 MiB + P2  4 MiB + P3  1 MiB" : binaryHelp(a));
  }
  if (t && groups.currentIndex() == 3) {
    Items in;
    for (int i : selected())
      in << items[i];
    ok = sw.updateInfo(in, detected, note);
  }
  if (t && a >= 33 && a <= 35) {
    auto rows = selected();
    detected.setText("4 bit  /  8 bit");
    ok = rows.size() == (a == 34 ? 2 : 1);
    if (ok && a == 34 && items[rows[0]].data.size() != items[rows[1]].data.size()) {
      ok = false;
      note.setText(tr4(msg::kSelectEqualSizes));
    }
  }
  threshold.setVisible(t && a == 37);
  threshold.setPrefix(tr4(msg::kMinimumRun));
  bool preview = t && groups.currentIndex() == 3 && !sw.custom.isChecked();
  auto sample = t && !preview ? layoutExample(a, fillMode.currentIndex()) : QString();
  example.setVisible(preview || !sample.isEmpty());
  if (!sample.isEmpty())
    example.setText(sample);
  if (preview)
    example.setText(
        byteExample(sw.choice.checkedId(), sw.join.isChecked(), sw.reverse.isChecked()));
  if (t && a >= 36) {
    actions.setFixedHeight(66);
    detected.setText(inspectTitle(a));
    ok = selected().size() == (a == 36 ? 2 : 1);
    note.setText(a == 36 ? tr4(msg::kSelectTwoFilesCompareOffsetsIncludingExtra)
                         : tr4(msg::kSelectOneFileMinimumRunOf00));
  } else
    actions.setFixedHeight(216);
  run.setEnabled(ok);
  head.setText(QStringList{tr4(msg::kConversion), tr4(msg::kOutputSet), tr4(msg::kTools)}[tab]);
  run.setText(z ? tr4(msg::kCreateZIP) : t ? tr4(msg::kRunTool) : tr4(msg::kConvertROMs));
  if (t && a == 32)
    run.setText(tr4(msg::kGenerate));
  table.setDragEnabled(t || m);
  table.setToolTip(t || m ? tr4(msg::kDragRowsToReorderDoubleClickFor)
                          : tr4(msg::kDoubleClickForDetailsRowSelectionDoes));
}

void Workbench::fillTools(int row) {
  QSignalBlocker lock(&actions);
  actions.clear();
  for (int id : groupIds[groups.currentIndex()]) {
    auto title = id >= 36 ? inspectTitle(id) : binaryTitle(id);
    actions.addItem(title);
    actions.item(actions.count() - 1)->setToolTip(title);
  }
  if (actions.count())
    actions.setCurrentRow(qBound(0, row, actions.count() - 1));
  refresh();
}
