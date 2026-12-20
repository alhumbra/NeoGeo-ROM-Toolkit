// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"
#include "gui/Background.h"
#include "core/Tools.h"

QList<Task> Workbench::batch() {
  QSet<int> enabled;
  for (int i = 0; i < types.size(); ++i)
    if (checks[i].isChecked())
      enabled.insert(i);
  return planBatch(catalog, items, types, enabled, direction.checkedId());
}

void Workbench::execute() {
  int tab = tabs.currentIndex(), a = tab == 2 ? tool() : direction.checkedId() - 1;
  bool automatic = tab == 0 && !manual.isChecked();
  if (tab == 2 && a >= 36) {
    Items input;
    for (int i : selected())
      input << items[i];
    if (input.size() != (a == 36 ? 2 : 1))
      return;
    int minRun = a == 37 ? threshold.value() : 0;
    RangeReport report;
    if (background(&w,
                   [&] { report = inspectBytes(input[0].data, input.last().data, minRun); }))
      showReport(w, input, report, minRun);
    else
      QMessageBox::warning(&w, "NRT", tr4(msg::kAnalysisFailed));
    return;
  }
  if (tab == 1) {
    if (!plan.ready())
      return;
    QStringList warn;
    if (plan.modified)
      warn << "CRC32 / SHA-1 ⚠";
    if (plan.compat())
      warn << tr4(msg::kCompatiblePWithDifferentSHA1);
    if (!plan.missingBios.isEmpty())
      warn << tr4(msg::kMissingBIOSForAudit) + QString("\n") + plan.missingBios.join(", ");
    if (!warn.isEmpty() && !ask(warn.join("\n") + "\n" + tr4(msg::kContinue)))
      return;
  }
  QList<Task> jobs;
  if (automatic) {
    try {
      jobs = batch();
    } catch (...) {
      return error();
    }
    bool warn = false;
    QStringList info;
    for (auto &x : jobs)
      info << QString(QChar(x.job.type)) + "  " + ops()[x.job.op];
    for (auto &x : items) {
      const auto r = x.match;
      int k = types.indexOf(r["t"].toString());
      if (eligible(r) && k >= 0 && k < 5 && checks[k].isChecked())
        warn |= r["sha"].toString().isEmpty() || (a >= 0 && a != r["op"].toInt());
    }
    if (warn && !ask(info.join("\n") + "\n" + tr4(msg::kCheckDirectionOrHashContinue)))
      return;
  }
  if (!tab && !automatic && !ask(tr4(msg::kApplyManualSettingsToSelectedRows)))
    return;
  const bool special = tab == 2 && a >= 2 && a <= 5;
  const auto rule = ruleFor(db, toolGame.currentData().toInt());
  auto inputs = special ? romInputs(a) : Items{};
  if (special) {
    auto issue = validateRom(rule, a, inputs);
    if (!issue.isEmpty()) {
      note.setText(issue);
      return;
    }
    if (a == 5 &&
        !ask(toolGame.currentText() + "\n" + tr4(msg::kFixThisDecryptedACANEOGEOM1ANew)))
      return;
  }
  if (a != 4 || tab != 2) {
    if (path.text().isEmpty() || !QDir(path.text()).exists())
      pick();
    if (path.text().isEmpty() || !QDir(path.text()).exists())
      return;
  }
  auto dest = path.text();
  QString result, report;
  Parts data;
  if (special) {
    for (const auto &x : inputs)
      data << x.data;
  } else
    for (int i : selected())
      data << items[i].data;
  const QString sourceName = selected().isEmpty() ? "file.bin" : items[selected().first()].name;
  int mode = tab == 0 && a == 0 ? layoutMode.currentIndex() : 0;
  bool namingWarning = false;
  const auto outputName = a == 32
                              ? dummyName.text().trimmed()
                              : QFileInfo(sourceName)
                                        .completeBaseName()
                                        .left(72)
                                        .replace(QRegularExpression("[^A-Za-z0-9_-]+"), "_") +
                                    "_padded.bin";
  const int fill = fillMode.currentIndex();
  int preset = sw.choice.checkedId();
  bool reverseOrder = sw.reverse.isChecked() && !sw.reverse.isHidden();
  if (a == 34) {
    for (const auto &b : data)
      if (std::any_of(b.cbegin(), b.cend(), [](char v) { return uchar(v) > 15; })) {
        notify(tr4(msg::kNibbleInputExceeds0FNoOutput), 2);
        return;
      }
  }
  int id = special                            ? rule.id
           : (tab == 2 && (a == 6 || a == 7)) ? 271
                                              : game.currentData().toInt();
  if (!tab && !automatic && game.currentText() != game.itemText(game.currentIndex()))
    return error();
  Job job{id,
          a,
          special ? rule.s : n.value(),
          offset.value(),
          type.currentText()[0].toLatin1(),
          variant.currentIndex() ? variant.currentText().toLatin1() : B(),
          catalog.key(id)};
  ToolRequest request{job, data, sourceName, outputName, fill, preset, reverseOrder, rule};
  if (!background(&w, [&] {
        if (tab == 1) {
          auto res = writeBoard(plan, records, dest);
          result = res.path;
          report = res.report.join("\n");
        } else if (tab == 0) {
          if (!automatic)
            jobs = {Task{job, data}};
          result = convertBatch(catalog, jobs, dest, mode, report, namingWarning);
        } else if (a == 28) {
          result = saveBoardBios(identifyBios(items, true), dest);
        } else {
          result = runTool(request, dest, report);
        }
      }))
    return error();
  if (!result.isEmpty()) {
    last = QFileInfo(result).isDir() ? result : QFileInfo(result).absolutePath();
    reveal.setEnabled(true);
    summary.setText(tr4(msg::kSaved) + QDir::toNativeSeparators(result));
  } else
    summary.setText(report);
  bool warning = namingWarning || report.contains("≠") || report.contains("COMPAT") ||
                 (tab == 1 && (plan.modified || !plan.missingBios.isEmpty())) ||
                 (special && a == 4 && m1(data.first(), rule.key, false) != rule.key);
  if (tab == 1 && !plan.missingBios.isEmpty())
    report += "\nBIOS ⚠ " + plan.missingBios.join(", ");
  notify((warning ? tr4(msg::kWarning) : QString()) + summary.text(), warning ? 1 : 0);
  log.appendPlainText(QDateTime::currentDateTime().toString(Qt::ISODate) + "  " + run.text() +
                      "\n" + result + "\n" + report);
  if (namingWarning || special || report.contains("≠") || report.contains("COMPAT"))
    logs.setChecked(true);
}
