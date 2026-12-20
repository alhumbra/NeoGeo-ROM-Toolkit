// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "Conversion.h"

QList<Task> planBatch(const Recipes &catalog, const Items &items, const QString &types,
                      const QSet<int> &selected, int direction) {
  QList<Task> tasks;
  for (int k = 0; k < types.size(); k++)
    if (selected.contains(k)) {
      QList<int> rows;
      for (int i = 0; i < items.size(); i++)
        if (catalog.eligible(items[i].match) &&
            items[i].match.value("t").toString() == types.mid(k, 1))
          rows << i;
      if (rows.isEmpty())
        continue;
      std::sort(rows.begin(), rows.end(), [&](int i, int j) {
        return items[i].match["name"].toString() < items[j].match["name"].toString();
      });
      auto r = items[rows.first()].match;
      int id = r["id"].toInt();
      auto set = r["set"].toString();
      Parts a;
      QSet<QString> names;
      for (int i : rows) {
        auto x = items[i].match;
        need((types[k] != 'P' || x["set"] == r["set"]) && x["id"] == r["id"] &&
             x["op"] == r["op"] && !names.contains(x["name"].toString()));
        names.insert(x["name"].toString());
        a << items[i].data;
      }
      if (types[k] == 'P' && smaProgram(id) && r["op"].toInt() == 1) {
        // Raw program-only input remains possible in manual mode.
        int count = 0;
        for (const auto &chip : a)
          count += chip.size() == MB / 4;
        need(count == 1);
      }
      B sub = (set == "kof2003h" || set == "garouh") ? "h" : set == "mslug3a" ? "a" : "";
      tasks << Task{Job{id, direction ? direction - 1 : r["op"].toInt(), 0, 0,
                        types[k].toLatin1(), sub, catalog.key(id)},
                    a};
    }
  need(!tasks.isEmpty());
  return tasks;
}

QString convertBatch(const Recipes &catalog, const QList<Task> &jobs, const QString &dest,
                     int mode, QString &report, bool &warn) {
  const auto &db = catalog.db;
  const auto &records = catalog.records;
  Parts output;
  QStringList names;
  for (auto &task : jobs) {
    auto parts = task.job.run(task.data);
    need(parts.size() == 1);
    if (!splitChips(task.job, parts.first(), db, mode, output, names)) {
      if (mode && task.job.op == 0) {
        warn = true;
        report += tr4(msg::kNoLayoutSavedAsOneFile) + "  " + cryptName(task.job) + "\n";
      }
      names << cryptName(task.job);
      output << parts.first();
    }
  }
  for (int i = 0; i < names.size(); ++i) {
    auto code = crc(output[i]);
    report += names[i] + "   " + code.toUpper();
    if (mode) {
      bool known = false, matched = false;
      for (QJsonValue v : records)
        if ((mode == 2 ? wkFilename(v.toObject()) : v["name"].toString()) == names[i]) {
          known = true;
          if (v["size"].toInt() == output[i].size() && v["crc"].toString() == code &&
              (v["sha"].toString().isEmpty() || sha(output[i]) == v["sha"].toString()))
            matched = true;
        }
      if (known && !matched) {
        report += "   ⚠";
        warn = true;
      }
    }
    report += "\n";
  }
  return saveParts(dest, output, names);
}

bool matchesSma(const Parts &input, const B &plain) {
  int banks = 0;
  for (const auto &chip : input)
    if (chip.size() == MB / 4) {
      if (++banks != 1 || plain.mid(3 * MB / 4, MB / 4) != chip)
        return false;
    }
  return banks == 1;
}

void verifyRoundTrip(const QJsonObject &db, const Items &items, const QList<Task> &tasks,
                     const QString &path) {
  need(!tasks.isEmpty());
  QByteArray report;
  QTextStream stream(&report, QIODevice::WriteOnly);
  for (const auto &task : tasks) {
    auto job = task.job;
    need(job.op == 1);
    auto plain = job.run(task.data).first();
    stream << job.type << ":1:";
    if (job.type == 'C' && ruleFor(db, job.id).allows(2)) {
      Job tool = job;
      tool.op = 2;
      tool.n = ruleFor(db, job.id).s;
      auto fixed = tool.run({plain}).first();
      tool.op = 3;
      need(tool.run({plain, fixed}).first() == plain);
      stream << "SOK:";
    }
    if (job.type == 'P' && smaProgram(job.id)) {
      need(matchesSma(task.data, plain));
      stream << "SMAOK:";
    }
    job.op = 0;
    Parts chips;
    QStringList names;
    need(splitChips(job, job.run({plain}).first(), db, 1, chips, names));
    need(chips.size() == task.data.size());
    for (int i = 0; i < chips.size(); ++i) {
      bool found = false;
      for (const auto &item : items)
        if (item.match["name"].toString() == names[i] && item.data == chips[i])
          found = true;
      need(found);
    }
    stream << "OK/0" << Qt::endl;
    need(stream.status() == QTextStream::Ok);
  }
  need(writeNewFile(path, report));
}
