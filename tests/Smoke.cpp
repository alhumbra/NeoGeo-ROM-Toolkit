// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "cli/Options.h"
#include "core/Audit.h"
#include "gui/Workbench.h"

int Workbench::smoke() {
  need(!validVerification("--verify-roundtrip", 5));
  need(!validVerification("--verify-unknown", 4));
  need(!validVerification("--verify-rom", 3));
  need(validVerification("--verify-svc", 5));
  need(!eligible(QJsonObject{{"id", 256}, {"t", "M"}}));
  need(eligible(QJsonObject{{"id", 265}, {"t", "C"}}));
  for (int id : {251, 253, 256, 257}) {
    Job test{id, 1, 0, 0, 'P', {}, {}};
    Parts input, output;
    QStringList labels;
    int count = id == 253 ? 4 : 2;
    for (int i = 0; i < count; ++i)
      input << B(8 * MB / count, char(i + 1));
    B bank(MB / 4, 42);
    auto decoded = test.run(Parts(input) << bank).first();
    need(matchesSma(Parts(input) << bank, decoded));
    need(!matchesSma(input, decoded));
    need(!matchesSma(Parts(input) << bank << bank, decoded));
    need(!matchesSma(Parts(input) << B(MB / 4, 43), decoded));
    test.op = 0;
    need(splitChips(test, test.run({decoded}).first(), db, 1, output, labels));
    input.prepend(bank);
    need(output == input && labels.first().contains("sma"));
  }
  for (int op : {8, 10, 17, 18, 19, 20, 21, 31, 33, 34, 35})
    for (int mode = 0; mode < 3; ++mode) {
      auto html = layoutExample(op, mode);
      need(html.contains("#135FA9") && html.contains("#AA420A"));
    }
  Items fake{Item{"sfix.sfix", "x", {}, {}, {}}};
  auto state = identifyBios(fake);
  need(state.missing.size() == 3 &&
       biosInfo(fake, state, false).contains("#905600"));
  state.files["sp-4x.sp1"] = "x";
  state.generated = true;
  state.files["000-lo.lo"] = "x";
  need(biosInfo(fake, state, false).contains("#175bbb") &&
       biosInfo(fake, state, false).contains("#00704f"));
  need(!QPixmap(":/about/egg.png").isNull());
  int aliases = 0;
  for (auto v : records)
    if (v.toObject().contains("wkName")) {
      ++aliases;
      need(wkFilename(v.toObject()) != v.toObject()["name"].toString());
    }
  need(aliases == 5);
  auto wk = identifyBios({}, false, true);
  need(wk.missing.contains("sp-s2.sp1") && !wk.missing.contains("sp-4x.sp1"));
  auto diff = inspectBytes("abcde", "abXdYK", 0);
  need(diff.count == 3 && diff.total == 3 && diff.spans.last().start == 5);
  need(!inspectBytes("abc", "abc", 0).count);
  need(inspectBytes("abc", "", 0).total == 3);
  auto many = inspectBytes(B("ab").repeated(5000), B("ac").repeated(5000), 0);
  need(many.count == 5000 && many.spans.size() == 4096 && many.total == 5000);
  auto pad =
      inspectBytes(B(256, 0) + B(256, char(255)) + "x" + B(255, 0), {}, 256);
  need(pad.count == 2 && pad.total == 512 && pad.spans.last().end == 512);
  need(inspectBytes(B(257, 0), {}, 256).total == 257);
  need(byteExample(0, false, true).indexOf("ODD") <
       byteExample(0, false, true).indexOf("EVEN"));
  for (int k = 0; k < presets.size(); ++k) {
    auto p = presets[k];
    for (int size : {8, 256, 65536, 1048576}) {
      B raw(size, 0);
      for (int i = 0; i < size; i++)
        raw[i] = char(i * 13 + i / 257);
      auto lanes = checkedSwap({raw}, k, false, false, 1);
      need(lanes.size() == p.lanes);
      int chunk = p.width / 8 / p.lanes;
      for (int pos = 0; pos < size; ++pos) {
        int group = pos / chunk;
        int within = pos % chunk;
        if (p.kind.contains("SWAP"))
          within ^= 1;
        need(lanes[group % p.lanes].at(group / p.lanes * chunk + within) ==
             raw.at(pos));
      }
      need(checkedSwap(lanes, k, true, false, 1).first() == raw);
      auto reversed = checkedSwap({raw}, k, false, true, 1);
      std::reverse(lanes.begin(), lanes.end());
      need(reversed == lanes &&
           checkedSwap(reversed, k, true, true, 1).first() == raw);
    }
  }
  for (auto pair :
       QList<QPair<QString, int>>{{"oddeven", 0}, {"ROM_LOAD16_SWAP", 2}}) {
    QFile alias(":/bswap/" + pair.first + ".txt");
    need(alias.open(QIODevice::ReadOnly));
    need(alias.readAll().simplified() ==
         presets[pair.second].setting().simplified());
  }
  need(checkedSwap({"1234", "2 0 0 1 1"}, presets.size(), false, false, 1) ==
       Parts({"13", "24"}));
  Job nib{269, 33, 0, 0, 'C', {}, {}};
  B bytes(256, 0);
  for (int i = 0; i < 256; i++)
    bytes[i] = char(i);
  auto halves = nib.run({bytes});
  need(halves[0].at(0xab) == 10 && halves[1].at(0xab) == 11);
  nib.op = 34;
  need(nib.run(halves).first() == bytes);
  bool rejectedNibble = false;
  try {
    nib.run({"X", "Y"});
  } catch (...) {
    rejectedNibble = true;
  }
  need(rejectedNibble);
  nib.op = 35;
  auto flipped = nib.run({bytes});
  need(uchar(flipped.first().at(0xab)) == 0xba &&
       nib.run(flipped).first() == bytes);
  w.show();
  for (int l = 0; l < 4; l++) {
    language.setCurrentIndex(l);
    tabs.setCurrentIndex(2);
    for (int cat = 0; cat < 3; cat++) {
      groups.setCurrentIndex(cat);
      for (int i = 0; i < actions.count(); i++) {
        actions.setCurrentRow(i);
        app.processEvents();
        need(actions.verticalScrollBar()->maximum() == 0);
      }
    }
    groups.setCurrentIndex(3);
    sw.choice.button(7)->click();
    need(!actions.isVisible() && sw.isVisible() && !n.isVisible());
    sw.custom.click();
    need(n.isVisible());
  }
  groups.setCurrentIndex(4);
  need(actions.count() == 2 && tool() == 36);
  actions.setCurrentRow(1);
  need(threshold.isVisible() && tool() == 37);
  groups.setCurrentIndex(0);
  need(!app.windowIcon().isNull());
  Item unknown{"269-c_decrypted.bin", B("abc"), "deadbeef", "", {}};
  need(describe(unknown, db).quality == 1 && unknown.match.isEmpty());
  unknown.name = "269-p1.p1";
  need(describe(unknown, db).quality == -1);
  unknown.name = "unknown.bin";
  need(describe(unknown, db).quality == 0);
  Job nameJob{269, 1, 0, 0, 'C', {}, {}};
  need(cryptName(nameJob) == "269-c_decrypted.bin");
  nameJob.op = 8;
  need(toolNames(nameJob, "original.bin", 1).first() == "original_swap.bin");
  nameJob.op = 0;
  nameJob.id = 271;
  nameJob.type = 'P';
  B joined(9 * MB, 0);
  joined[2] = 13;
  joined[8 * MB] = 91;
  Parts fragments;
  QStringList labels;
  need(splitChips(nameJob, joined, db, 1, fragments, labels) &&
       packP(fragments) == joined && labels.last() == "271-p3c.p3");
  tabs.setCurrentIndex(0);
  dirs[1].click();
  need(!layoutMode.isHidden());
  dirs[0].click();
  need(layoutMode.isHidden());
  QTemporaryDir temp(QDir::current().filePath("nrt-fill-XXXXXX"));
  need(temp.isValid());
  for (int i = 0; i < 4; i++) {
    language.setCurrentIndex(i);
    QTabWidget pages;
    buildCredits(pages);
    need(pages.count() == 4 && creditsHtml().contains("ScrapA") &&
         creditsHtml().contains("Shigeshigeru"));
    for (int k = 1; k < 4; k++)
      need(!static_cast<QPlainTextEdit *>(pages.widget(k))
                ->toPlainText()
                .isEmpty());
  }
  for (int i = 2; i >= 0; i--) {
    style = i;
    theme();
  }
  tabs.setCurrentIndex(2);
  for (auto x : QStringList{"a", "b", "c"})
    items << Item{x, x.toLatin1(), {}, {}, {}};
  table.setRowCount(3);
  for (int i = 0; i < 3; i++)
    paint(i);
  table.selectRow(0);
  table.moveRows(3);
  need(items[2].name == "a" && table.item(2, 0)->text() == "a");
  removeRows();
  need(items.size() == 2 && items.first().name == "b");
  table.selectAll();
  removeRows();
  need(items.isEmpty() && table.rowCount() == 0);
  log.appendPlainText("NRT テスト");
  auto txt = temp.filePath("log.txt");
  need(exportLog(txt) && !exportLog(txt));
  QFile logFile(txt);
  need(logFile.open(QIODevice::ReadOnly) &&
       logFile.readAll() == log.toPlainText().toUtf8());
  log.clear();
  for (int id : {251, 254, 255}) {
    auto rule = ruleFor(db, id);
    Item x{"m1.bin", B(rule.m, 0), {}, {}, {}};
    need(validateRom(rule, 5, {x}).isEmpty());
    Job fix{id, 5, 0, 0, 'M', {}, rule.key};
    x.data = fix.run({x.data}).first();
    need(m1(x.data, rule.key, false) == rule.key);
    need(!validateRom(rule, 5, {x}).isEmpty());
  }
  need(!validateRom(ruleFor(db, 269), 4,
                    {Item{"269-s.bin", B(524288, 0), {}, {}, {}}})
            .isEmpty());
  need(!validateRom(ruleFor(db, 269), 2,
                    {Item{"269-c.bin", B(8 * MB, 0), {}, {}, {}}})
            .isEmpty());
  for (int mode = 0; mode < 3; ++mode) {
    for (B prefix : {B(), B::fromHex("ff007e")}) {
      auto out = makeDummy(temp.path(), prefix, 65543, mode, "dummy.bin");
      QFile f(QDir(out).filePath("dummy.bin"));
      need(f.open(QIODevice::ReadOnly));
      auto bytes = f.readAll();
      need(bytes.size() == 65543 && bytes.startsWith(prefix));
      auto suffix = bytes.mid(prefix.size());
      if (mode < 2)
        need(suffix == B(suffix.size(), mode ? char(0xff) : 0));
      else
        need(suffix != B(suffix.size(), 0) &&
             suffix != B(suffix.size(), char(0xff)));
    }
  }
  bool rejected = false;
  try {
    makeDummy(temp.path(), B("abc"), 2, 0, "small.bin");
  } catch (...) {
    rejected = true;
  }
  need(rejected);
  for (int i = 0; i < 4; i++) {
    language.setCurrentIndex(i);
    for (int j = 0; j < 3; j++) {
      tabs.setCurrentIndex(j);
      groups.setCurrentIndex(j);
      need(actions.count() == groupIds[j].size());
    }
    groups.setCurrentIndex(1);
    for (int row = 0; row < 4; row++) {
      actions.setCurrentRow(row);
      need(!toolGame.isEditable() && toolGame.findData(242) < 0);
      need(toolGame.count() == (row == 3 ? 3 : 22));
      need(n.isHidden() && capacity.isHidden());
      if (row == 3)
        need(toolGame.findData(269) < 0);
    }
    groups.setCurrentIndex(0);
    actions.setCurrentRow(6);
    need(tool() == 32 && run.isEnabled() && !dummyName.isHidden());
    n.setValue(8 * MB);
    need(capacity.text().trimmed() == "8 MiB");
    actions.setCurrentRow(5);
    need(!run.isEnabled() && dummyName.isHidden());
    tabs.setCurrentIndex(0);
    manual.setChecked(true);
    need(!dirs[0].isEnabled());
    manual.setChecked(false);
    need(dirs[0].isChecked());
  }
  w.show();
  app.processEvents();
  QTemporaryDir auditDir;
  need(auditDir.isValid());
  QByteArray dat = R"(<datafile>
<machine name="audit-fixture" romof="neogeo">
<rom name="game.bin" size="3" crc="352441c2"/>
</machine>
<machine name="neogeo">
<rom name="bios.bin" size="4" crc="12345678"/>
</machine>
</datafile>)";
  QBuffer datInput(&dat);
  need(datInput.open(QIODevice::ReadOnly));
  need(audit::save(auditDir.filePath("nrt-audit-2.cache"),
                   audit::parse(datInput, {})));
  bool auditShown = false;
  QTimer::singleShot(0, &w, [&] {
    if (auto dialog = qobject_cast<QDialog *>(app.activeModalWidget())) {
      auto table = dialog->findChild<QTableWidget *>();
      auto src = dialog->findChild<QComboBox *>("auditSource");
      auto setBox = dialog->findChild<QComboBox *>("auditSet");
      auto expand = dialog->findChild<QCheckBox *>();
      if (table && src && setBox && expand && src->count() == 3) {
        src->setCurrentIndex(src->findData(3));
        const bool unregistered = setBox->count() == 0 && table->rowCount() == 0;
        src->setCurrentIndex(src->findData(2));
        setBox->setCurrentText("audit-fixture");
        const auto rows = table->rowCount();
        const bool fixtureShown =
            setBox->currentText() == "audit-fixture" && !expand->isHidden();
        expand->setChecked(true);
        const bool biosShown = table->rowCount() == rows + 1;
        expand->setChecked(false);
        setBox->setCurrentText("neogeo");
        auditShown = unregistered && fixtureShown && biosShown && expand->isHidden();
      }
      dialog->reject();
    }
  });
  showAudit(auditDir.path());
  need(auditShown);
  return 0;
}
