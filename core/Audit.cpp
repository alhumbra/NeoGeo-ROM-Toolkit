// NRT ROM audit. See NOTICE.txt.
#include "Audit.h"
#include "svczip.h"
namespace audit {
using Obj = QJsonObject;
static bool hex(const QString &h, int len) {
  static const QRegularExpression re("\\A[0-9a-f]+\\z");
  return h.size() == len && re.match(h).hasMatch();
}
static bool valid(const Obj &r) {
  auto c = r["crc"].toString(), h = r["sha"].toString(),
       n = r["name"].toString();
  return !n.isEmpty() && n.size() <= 255 &&
         (r["nodump"].toBool() ||
          (r["size"].toInt() > 0 && (c.isEmpty() || hex(c, 8)) &&
           (h.isEmpty() || hex(h, 40)) && !(c + h).isEmpty()));
}
static bool allowed(QString name) {
  return name != "kf2k3pcb" && safeLeaf(name);
}
Catalog internal(const QJsonArray &rows, bool wk) {
  Catalog result;
  for (auto v : rows) {
    auto r = v.toObject();
    auto n = r["set"].toString();
    if (allowed(n) && valid(r) && (wk ? r["wk"].toBool() : r["fb"].toBool()) &&
        !result[n].contains(r))
      result[n].append(r);
  }
  return result;
}
// Shared BIOS references are recognized by identity, not by merge alone.
static Catalog normalize(Catalog db) {
  auto bios = db.value("neogeo");
  for (auto it = db.begin(); it != db.end(); ++it) {
    QJsonArray clean;
    for (auto value : it.value()) {
      auto r = value.toObject();
      if (clean.contains(r))
        continue;
      bool shared = false;
      if (it.key() != "neogeo" && it.key() != "svcpcb" &&
          it.key() != "svcpcba" && it.key() != "ms5pcb" &&
          !r["merge"].toString().isEmpty()) {
        for (auto bv : bios) {
          auto b = bv.toObject();
          if (b["name"] == r["merge"] && b["crc"] == r["crc"] &&
              b["size"] == r["size"] && b["sha"] == r["sha"] &&
              !b["crc"].toString().isEmpty()) {
            shared = true;
            break;
          }
        }
      }
      if (!shared)
        clean.append(r);
    }
    it.value() = clean;
  }
  for (auto it = db.begin(); it != db.end();)
    if (it.value().isEmpty())
      it = db.erase(it);
    else
      ++it;
  return db;
}
static constexpr int limit = 10 * 1024 * 1024;
bool isCache(const QString &path) {
  QFile f(path);
  return !QFileInfo(path).isSymLink() && f.open(QIODevice::ReadOnly) &&
         f.read(8) == "NRTDAT1\n";
}
bool save(const QString &path, const Catalog &db) {
  if (QFileInfo(path).isSymLink() ||
      (QFileInfo::exists(path) && !isCache(path)))
    return false;
  Obj o;
  for (auto i = db.begin(); i != db.end(); ++i)
    o.insert(i.key(), i.value());
  auto b = QJsonDocument(o).toJson(QJsonDocument::Compact);
  if (db.isEmpty() || b.size() > limit)
    return false;
  QSaveFile f(path);
  auto data = QByteArray("NRTDAT1\n") +
              QCryptographicHash::hash(b, QCryptographicHash::Sha256) + b;
  return f.open(QIODevice::WriteOnly) && f.write(data) == data.size() &&
         f.commit();
}
Catalog load(const QString &path) {
  QFile f(path);
  Catalog db;
  if (!f.open(QIODevice::ReadOnly) || f.size() > limit + 40 ||
      f.read(8) != "NRTDAT1\n")
    return {};
  auto digest = f.read(32), b = f.read(limit + 1);
  if (QCryptographicHash::hash(b, QCryptographicHash::Sha256) != digest)
    return {};
  auto obj = QJsonDocument::fromJson(b).object();
  for (auto it = obj.begin(); it != obj.end(); ++it) {
    auto rows = it.value().toArray();
    if (!allowed(it.key()) || rows.isEmpty() || rows.size() > 1024)
      return {};
    for (auto r : rows)
      if (!valid(r.toObject()))
        return {};
    db.insert(it.key(), rows);
  }
  return normalize(db);
}
// Two streaming passes retain only set relationships for non-NeoGeo machines.
Catalog parse(QIODevice &f, const QSet<QString> &known) {
  need(f.size() > 0 && f.size() <= 1024LL * 1024 * 1024);
  auto head = f.peek(4096).trimmed();
  if (head.startsWith("\xef\xbb\xbf"))
    head = head.mid(3).trimmed();
  const bool xml = head.startsWith('<'), rc = head.startsWith('[');
  QHash<QString, QStringList> links;
  QSet<QString> neo = known;
  neo.unite({"neogeo", "svcpcb", "svcpcba", "ms5pcb"});
  Catalog db;
  int total = 0;
  for (int pass = 0; pass < 2; pass++) {
    need(f.seek(0));
    QString set;
    auto start = [&](QString name, QString parent, QString rom,
                     QString source) {
      set = name.toLower();
      if (!pass) {
        need(set.size() <= 256 && links.size() < 150000);
        if (!links.contains(set))
          links.insert(set, {parent.toLower(), rom.toLower()});
        if (source.endsWith("neogeo.cpp", Qt::CaseInsensitive) ||
            source.endsWith("neopcb.cpp"))
          neo.insert(set);
      }
    };
    auto add = [&](QString n, QString size, QString crc, QString sha,
                   QString status, QString opt, QString merge) {
      if (!pass || !neo.contains(set) || !allowed(set))
        return;
      bool no = status == "nodump",
           optional = opt == "yes" || opt == "true" || opt == "1";
      Obj r{{"name", n},
            {"size", size.toInt()},
            {"crc", crc.toLower()},
            {"sha", sha.toLower()},
            {"nodump", no},
            {"optional", optional},
            {"required", opt == "no" || opt == "false" || opt == "0"},
            {"merge", merge}};
      need(valid(r) && ++total <= 60000 && db[set].size() < 1024);
      db[set].append(r);
    };
    if (xml) {
      QXmlStreamReader x(&f);
      x.setEntityExpansionLimit(1024);
      while (!x.atEnd()) {
        auto token = x.readNext();
        if (token == QXmlStreamReader::EndElement &&
            (x.name() == u"game" || x.name() == u"machine"))
          set.clear();
        if (token != QXmlStreamReader::StartElement)
          continue;
        if (x.name() != u"game" && x.name() != u"machine" && x.name() != u"rom")
          continue;
        auto attrs = x.attributes();
        auto a = [&](const char *k) {
          return attrs.value(QLatin1String(k)).toString();
        };
        if (x.name() != u"rom")
          start(a("name"), a("cloneof"), a("romof"), a("sourcefile"));
        else if (pass && neo.contains(set))
          add(a("name"), a("size"), a("crc"), a("sha1"), a("status"),
              a("optional"), a("merge"));
      }
      need(!x.hasError());
    } else {
      static const QRegularExpression field(
          R"dat((\w+)\s+(?:"([^"]*)"|([^\s()]+)))dat");
      QString parent, rom;
      bool inGame = false;
      while (!f.atEnd()) {
        auto bytes = f.readLine(65537).trimmed();
        need(bytes.size() < 65536);
        if (rc) {
          if (bytes.startsWith("\xc2\xac"))
            bytes.replace("\xc2\xac", "\xac");
          if (!bytes.startsWith('\xac'))
            continue;
          auto cols = QString::fromLatin1(bytes).split(QChar(0xac));
          need(cols.size() >= 10);
          start(cols[3], cols[1], cols[8], {});
          add(cols[5], cols[7], cols[6], {}, {}, {}, cols[9]);
          continue;
        }
        auto line = QString::fromLatin1(bytes);
        if (line.startsWith("game (") || line.startsWith("resource (") ||
            line.startsWith("machine (")) {
          inGame = true;
          parent.clear();
          rom.clear();
          set.clear();
          continue;
        }
        if (!inGame)
          continue;
        if (line == ")") {
          start(set, parent, rom, {});
          inGame = false;
          continue;
        }
        QHash<QString, QString> fields;
        auto it = field.globalMatch(line);
        while (it.hasNext()) {
          auto m = it.next();
          fields[m.captured(1)] = m.captured(2) + m.captured(3);
        }
        if (line.startsWith("rom ") || line.startsWith("rom\t")) {
          need(line.endsWith(')'));
          add(fields["name"], fields["size"], fields["crc"], fields["sha1"],
              fields.value("status", fields["flags"]), fields["optional"],
              fields["merge"]);
        } else if (fields.contains("name"))
          set = fields["name"].toLower();
        else if (fields.contains("romof"))
          rom = fields["romof"];
        else if (fields.contains("cloneof"))
          parent = fields["cloneof"];
      }
      need(!inGame);
    }
    if (!pass)
      for (int i = 0; i < 32; i++) {
        auto count = neo.size();
        for (auto it = links.cbegin(); it != links.cend(); ++it)
          if (!neo.contains(it.key()))
            for (const auto &ancestor : it.value())
              if (!ancestor.isEmpty() && neo.contains(ancestor)) {
                neo.insert(it.key());
                break;
              }
        if (neo.size() == count)
          break;
      }
  }
  need(!db.isEmpty());
  return normalize(db);
}
using Index = QHash<QString, QList<int>>;
static Index indexItems(const Items &items) {
  Index idx;
  for (int i = 0; i < items.size(); i++)
    idx[items[i].crc32].append(i);
  return idx;
}
static QList<int> hits(const Obj &r, const Items &items, const Index &idx) {
  QList<int> result;
  auto crc = r["crc"].toString(), sha = r["sha"].toString();
  auto check = [&](int i) {
    const auto &x = items.at(i);
    if (x.data.size() == r["size"].toInt() && (sha.isEmpty() || sha == x.sha1))
      result << i;
  };
  if (crc.isEmpty()) {
    for (int i = 0; i < items.size(); i++)
      check(i);
  } else
    for (auto i : idx.value(crc))
      check(i);
  return result;
}
QStringList ranked(const Catalog &db, const Items &items) {
  auto idx = indexItems(items);
  QMultiMap<int, QString> scores;
  for (auto it = db.cend(); it != db.cbegin();) {
    --it;
    int score = 0;
    if (!items.isEmpty())
      for (auto v : it.value()) {
        auto r = v.toObject();
        if (!r["nodump"].toBool() && !hits(r, items, idx).isEmpty())
          score += !r["merge"].toString().isEmpty() ? 1
                   : r["sha"].toString().isEmpty()  ? 10
                                                    : 20;
      }
    scores.insert(-score, it.key());
  }
  return scores.values();
}
QList<Row> compare(const QJsonArray &rows, const Items &items) {
  QList<Row> out;
  QSet<int> used;
  QHash<QString, int> names;
  for (auto v : rows)
    names[v.toObject()["name"].toString().toLower()]++;
  auto idx = indexItems(items);
  for (auto v : rows) {
    auto r = v.toObject();
    QString name = r["name"].toString();
    int input = -1;
    State state = r["optional"].toBool()             ? Optional
                  : !r["merge"].toString().isEmpty() ? Shared
                  : r["required"].toBool()           ? Required
                                                     : Missing;
    if (r["nodump"].toBool())
      state = NoDump;
    else if (!safeArchiveLeaf(name))
      state = Unsafe;
    else if (names.value(name.toLower()) != 1)
      state = Ambiguous;
    else {
      auto candidates = hits(r, items, idx);
      if (candidates.size() > 1) {
        int chosen = candidates.first();
        bool identical = true;
        for (int i : candidates) {
          if (items[i].data != items[chosen].data) {
            identical = false;
            break;
          }
          if (items[i].name == name)
            chosen = i;
        }
        if (identical)
          candidates = {chosen};
      }
      if (candidates.size() > 1)
        state = Ambiguous;
      else if (candidates.size() == 1) {
        input = candidates.first();
        state = r["sha"].toString().isEmpty() ? CrcOnly : Exact;
        used.insert(input);
      } else
        for (int i = 0; i < items.size(); i++)
          if (!items[i].name.compare(name, Qt::CaseInsensitive)) {
            state = Mismatch;
            input = i;
            break;
          }
    }
    out.append(Row{name, input, state, r});
  }
  for (int i = 0; i < items.size(); i++)
    if (!used.contains(i))
      out.append(Row{{}, i, Extra, {}});
  return out;
}
QString exportZip(QString root, QString set, const QJsonArray &rows,
                  const Items &items) {
  need(allowed(set));
  Parts data;
  QStringList names;
  qint64 bytes = 0;
  for (const auto &row : compare(rows, items))
    if (row.state == Exact || row.state == CrcOnly) {
      const auto &b = items.at(row.input).data;
      need((bytes += b.size()) <= 512 * MB && names.size() < 1024);
      names << row.name;
      data << b;
    }
  need(!data.isEmpty());
  return verifiedZip(root, set, names, data);
}
} // namespace audit
