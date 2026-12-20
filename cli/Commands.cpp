// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "gui/Workbench.h"
#include "cli/Options.h"

int Workbench::dispatch() {
  auto args = app.arguments();
  try {
    if (args.size() == 3 && args[1] == "--verify-svc-tools") {
      QTemporaryDir tmp(QDir::current().filePath("nrt-svc-tools-XXXXXX"));
      need(tmp.isValid());
      path.setText(tmp.path());
      language.setCurrentIndex(1);
      auto set = planBoard(scan({args[2]}, records), records, true, true);
      need(set.ready() && !set.modified);
      auto chips = set.input.mid(0, 8);
      Job j{269, 1, 524288, 0, 'C', {}, ruleFor(db, 269).key};
      B plain = j.run(chips).first();
      auto put = [&](QString name, B data) {
        QSignalBlocker block(&table);
        items << Item{name, data, crc(data), sha(data), {}};
        table.setRowCount(items.size());
        paint(items.size() - 1);
      };
      auto readResult = [&](QString fileName) {
        QFile f(QDir(last).filePath(fileName));
        need(f.open(QIODevice::ReadOnly));
        return f.readAll();
      };
      tabs.setCurrentIndex(2);
      groups.setCurrentIndex(1);
      actions.setCurrentRow(0);
      put("269-C-1.bin", plain);
      table.selectRow(0);
      refresh();
      need(toolGame.currentData().toInt() == 269 && run.isEnabled());
      run.click();
      auto sf = readResult("269-s1.s1");
      need(sf.size() == 524288 && crc(sf) == "ad184232");
      clear.click();
      actions.setCurrentRow(1);
      put("269-s.bin", sf.left(131072));
      put("269-C-1.bin", plain);
      table.selectAll();
      refresh();
      need(!run.isEnabled());
      items[0].data = sf;
      refresh();
      need(run.isEnabled());
      run.click();
      auto restored = readResult("269-c_with_s.bin");
      need(restored == plain);
      j.op = 0;
      need(split(j.run({restored}).first(), 8 * MB, 1) == chips);
      items[0].data[0] ^= 0x55;
      refresh();
      run.click();
      auto modified = readResult("269-c_with_s.bin");
      need(modified != plain);
      j.op = 2;
      need(j.run({modified}).first() == items[0].data);
      clear.click();
      actions.setCurrentRow(2);
      j.op = 1;
      j.type = 'M';
      put("269-M-1.bin", j.run({set.input[12]}).first());
      table.selectRow(0);
      refresh();
      need(run.isEnabled());
      run.click();
      need(summary.text().count("3A0B2BA9") == 2);
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-bios") {
      language.setCurrentIndex(1);
      tabs.setCurrentIndex(1);
      w.show();
      app.processEvents();
      need(biosList.isVisible() && biosList.text().contains("000-lo.lo"));
      QFile f(args[2]);
      need(f.open(QIODevice::WriteOnly | QIODevice::NewOnly) && w.grab().save(&f, "PNG"));
      return 0;
    }
    if (args.size() == 4 && args[1] == "--preview-ui") {
      language.setCurrentIndex(1);
      load({args[2]});
      w.show();
      for (int i = 0; i < 3; i++) {
        tabs.setCurrentIndex(i);
        app.processEvents();
        auto screenshot = args[3] + QString::number(i) + ".png";
        need(!QFileInfo::exists(screenshot));
        w.grab().save(screenshot);
      }
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-credits") {
      language.setCurrentIndex(1);

      for (int i = 1; i <= 2; i++) {
        style = i;
        theme();
        QTabWidget pages(&w);
        pages.setPalette(w.palette());
        buildCredits(pages);
        pages.resize(620, 530);
        app.processEvents();
        QFile out(args[2] + QString::number(i) + ".png");
        need(out.open(QIODevice::WriteOnly | QIODevice::NewOnly));
        need(pages.grab().save(&out, "PNG"));
      }
      return 0;
    }
    if (args.size() == 3 && args[1] == "--verify-layouts") {
      QTemporaryDir tmp(QDir::current().filePath("layout-XXXXXX"));
      need(tmp.isValid());
      load({args[2]});
      need(run.isEnabled());
      auto jobs = batch();
      need(jobs.size() == 4);
      for (auto &task : jobs) {
        need(task.job.op == 1);
        auto decoded = task.job.run(task.data);
        task.job.op = 0;
        task.data = decoded;
      }
      for (int profile : {1, 2}) {
        bool warn = false;
        QString report;
        auto dir = convertBatch(catalog, jobs, tmp.path(), profile, report, warn);
        need(!warn);
        int count = 0;
        for (const auto &item : items)
          if (!item.match.isEmpty()) {
            QFile out(QDir(dir).filePath(item.match["name"].toString()));
            need(out.open(QIODevice::ReadOnly) && out.readAll() == item.data);
            count++;
          }
        need(count == 13);
      }
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-inspect") {
      language.setCurrentIndex(1);
      tabs.setCurrentIndex(2);
      groups.setCurrentIndex(3);
      w.show();
      auto snap = [&](QWidget *target, QString name) {
        QFile f(args[2] + name + ".png");
        return f.open(QIODevice::NewOnly | QIODevice::WriteOnly) &&
               target->grab().save(&f, "PNG");
      };
      sw.choice.button(0)->click();
      app.processEvents();
      need(snap(&w, "even"));
      groups.setCurrentIndex(4);
      B first = B::fromHex("01020304") + B(256, 0) + B(300, char(255)) + "abc";
      B second = first;
      second[2] = 12;
      second[3] = 13;
      second[400] = 8;
      second.append("xyz");
      items << Item{"sample-a.bin", first, {}, {}, {}}
            << Item{"sample-b.bin", second, {}, {}, {}};
      table.setRowCount(2);
      paint(0);
      paint(1);
      table.selectAll();
      for (int i = 0; i < 2; ++i) {
        actions.setCurrentRow(i);
        if (i)
          table.selectRow(0);
        refresh();
        app.processEvents();
        need(run.isEnabled());
        bool saved = false;
        QTimer timer;
        QObject::connect(&timer, &QTimer::timeout, [&] {
          auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
          if (!dlg || qobject_cast<QProgressDialog *>(dlg))
            return;
          timer.stop();
          auto tree = dlg->findChild<QTreeWidget *>();
          saved = tree && tree->topLevelItemCount() == (i ? 2 : 3) &&
                  snap(dlg, i ? "padding" : "compare");
          dlg->accept();
        });
        timer.start(100);
        run.click();
        need(saved);
      }
      QTabWidget pages;
      buildCredits(pages);
      auto view = static_cast<QTextBrowser *>(pages.widget(0));
      bool shown = false;
      QTimer::singleShot(100, &pages, [&] {
        auto dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (dlg) {
          shown = dlg->windowTitle() == "しげるさん";
          dlg->accept();
        }
      });
      view->anchorClicked(QUrl("nrt:gift"));
      need(shown);
      return 0;
    }
    if (args.size() == 3 && args[1] == "--preview-swap") {
      language.setCurrentIndex(1);
      tabs.setCurrentIndex(2);
      w.show();
      for (int i = 0; i < 4; i++) {
        groups.setCurrentIndex(i);
        if (i == 3)
          sw.choice.button(7)->click();
        else
          actions.setCurrentRow(i == 1 ? 4 : i == 2 ? 0 : 6);
        app.processEvents();
        QFile image(args[2] + QString::number(i) + ".png");
        need(image.open(QIODevice::NewOnly | QIODevice::WriteOnly));
        need(w.grab().save(&image, "PNG"));
      }
      return 0;
    }
    if (args.size() == 4 && args[1] == "--verify-roundtrip") {
      load({args[2]});
      need(run.isEnabled());
      verifyRoundTrip(db, items, batch(), args[3]);
      return 0;
    }
    if (args.contains("--smoke"))
      return smoke();
    if (args.size() == 5 && args[1] == "--make-bios") {
      load({args[2], args[3]});
      saveBoardBios(identifyBios(items, true), args[4]);
      return 0;
    }
    if (args.size() >= 4 && (args[1] == "--verify-rom" || boardVerification(args[1]))) {
      auto inputs = args.mid(4);
      inputs.prepend(args[2]);
      load(inputs);
      if (args[1] == "--verify-rom") {
        need(run.isEnabled());
        QString report;
        bool warn = false;
        convertBatch(catalog, batch(), args[3], 0, report, warn);
        return 0;
      }
      tabs.setCurrentIndex(1);
      need(!choices.isEmpty());
      if (args[1] == "--verify-wk")
        zipFormat.setCurrentIndex(1);
      if (args[1] == "--verify-ms5")
        need(source == "mslug5");
      if (args[1] == "--verify-ms5-mvs")
        need(source == "ms5pcb");
      for (int i = 0; i < choices.size(); i++) {
        dests[i].click();
        refresh();
        need(run.isEnabled() && plan.target == choices[i]);
        auto res = writeBoard(plan, records, args[3]);
        need(res.matched + int(plan.compat()) == res.report.size());
      }
      return 0;
    }
  } catch (...) {
    return ExitCode::Failed;
  }
  w.show();
  int exitCode = app.exec();
  cfg.setValue("style", style);
  cfg.setValue("language", lang);
  cfg.setValue("geometry", w.saveGeometry());
  cfg.setValue("output", path.text());
  return exitCode;
}
