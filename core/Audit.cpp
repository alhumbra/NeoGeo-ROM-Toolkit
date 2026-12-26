// NRT ROM audit. See NOTICE.txt.
#include "Audit.h"
#include "svczip.h"
#include <cstring>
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

// Validate UTF-8 incrementally, including incomplete, overlong and surrogate
// sequences. No named codec lookup is needed.
struct Utf8Check {
  int remaining = 0, low = 0x80, high = 0xbf;
  bool feed(const QByteArray &bytes) {
    for (unsigned char c : bytes) {
      if (remaining) {
        if (c < low || c > high)
          return false;
        --remaining;
        low = 0x80;
        high = 0xbf;
      } else if (c < 0x80) {
        continue;
      } else if (c >= 0xc2 && c <= 0xdf) {
        remaining = 1;
      } else if (c >= 0xe0 && c <= 0xef) {
        remaining = 2;
        low = c == 0xe0 ? 0xa0 : 0x80;
        high = c == 0xed ? 0x9f : 0xbf;
      } else if (c >= 0xf0 && c <= 0xf4) {
        remaining = 3;
        low = c == 0xf0 ? 0x90 : 0x80;
        high = c == 0xf4 ? 0x8f : 0xbf;
      } else {
        return false;
      }
    }
    return true;
  }
};
static bool textBytes(const QByteArray &bytes) {
  for (unsigned char c : bytes)
    if ((c < 0x20 && c != '\t' && c != '\r' && c != '\n') || c == 0x7f)
      return false;
  return true;
}
static bool textUtf8(QIODevice &f) {
  need(f.seek(0));
  Utf8Check check;
  bool utf = true;
  while (!f.atEnd()) {
    auto chunk = f.read(65536);
    need(!chunk.isEmpty() && textBytes(chunk));
    if (utf)
      utf = check.feed(chunk);
  }
  return utf && !check.remaining;
}

// Gate the bytes actually consumed by Qt, on BOTH parsing passes. XML DAT
// uses only UTF-8 (optional BOM) or explicitly declared US-ASCII. Do not
// allow a late/second XML declaration to select an ICU converter, even
// when a reserved declaration token crosses a read boundary.
class XmlDatInput final : public QIODevice {
  QIODevice &source;
  QByteArray pending, tail;
  qsizetype offset = 0;
  qint64 checked = 0, declaration = -1;
  Utf8Check utf;
  bool ascii = false, failed = false;

  bool check(const QByteArray &bytes) {
    if (!textBytes(bytes) || !utf.feed(bytes))
      return false;
    if (ascii)
      for (unsigned char c : bytes)
        if (c >= 0x80)
          return false;
    const auto joined = tail + bytes;
    const auto lower = joined.toLower();
    for (qsizetype pos = lower.indexOf("<?xml"); pos >= 0;
         pos = lower.indexOf("<?xml", pos + 5))
      if (checked - tail.size() + pos != declaration)
        return false;
    tail = joined.right(4);
    checked += bytes.size();
    return !source.atEnd() || !utf.remaining;
  }

public:
  explicit XmlDatInput(QIODevice &f) : source(f) {
    pending = source.read(4096);
    need(!pending.isEmpty());
    const qsizetype bom = pending.startsWith("\xef\xbb\xbf") ? 3 : 0;
    need(pending.mid(bom).trimmed().startsWith('<'));
    if (pending.mid(bom).startsWith("<?xml")) {
      declaration = bom;
      const auto end = pending.indexOf("?>", bom);
      need(end >= 0);
      static const QRegularExpression syntax(
          R"xml(\A<\?xml[ \t\r\n]+version[ \t\r\n]*=[ \t\r\n]*(?:"1\.[01]"|'1\.[01]')(?:[ \t\r\n]+encoding[ \t\r\n]*=[ \t\r\n]*(?:"([A-Za-z][A-Za-z0-9._-]*)"|'([A-Za-z][A-Za-z0-9._-]*)'))?(?:[ \t\r\n]+standalone[ \t\r\n]*=[ \t\r\n]*(?:"(?:yes|no)"|'(?:yes|no)'))?[ \t\r\n]*\?>\z)xml");
      auto match = syntax.match(QString::fromLatin1(pending.mid(bom, end + 2 - bom)));
      need(match.hasMatch());
      auto encoding = (match.captured(1) + match.captured(2)).toLower();
      need(encoding.isEmpty() || encoding == "utf-8" || encoding == "us-ascii");
      ascii = encoding == "us-ascii";
    }
    need(check(pending) && open(QIODevice::ReadOnly | QIODevice::Unbuffered));
  }
  bool ok() const { return !failed && !utf.remaining && source.atEnd(); }
  bool isSequential() const override { return true; }
  bool atEnd() const override {
    return failed || (offset == pending.size() && source.atEnd());
  }
  qint64 bytesAvailable() const override {
    return failed ? 0 : pending.size() - offset + source.bytesAvailable();
  }
protected:
  qint64 readData(char *data, qint64 size) override {
    if (failed)
      return -1;
    if (size <= 0)
      return 0;
    if (offset < pending.size()) {
      const auto n = qMin<qint64>(size, pending.size() - offset);
      std::memcpy(data, pending.constData() + offset, size_t(n));
      offset += n;
      return n;
    }
    auto bytes = source.read(qMin<qint64>(size, 65536));
    if ((bytes.isEmpty() && !source.atEnd()) || !check(bytes)) {
      failed = true;
      setErrorString("Invalid DAT XML encoding");
      return -1;
    }
    std::memcpy(data, bytes.constData(), size_t(bytes.size()));
    return bytes.size();
  }
  qint64 writeData(const char *, qint64) override { return -1; }
};

// Two streaming passes retain only set relationships for non-NeoGeo machines.
Catalog parse(QIODevice &f, const QSet<QString> &known) {
  need(f.size() > 0 && f.size() <= 1024LL * 1024 * 1024);
  need(f.seek(0));
  auto head = f.peek(4096);
  const bool bom = head.startsWith("\xef\xbb\xbf");
  if (bom)
    head = head.mid(3);
  head = head.trimmed();
  const bool xml = head.startsWith('<'), rc = head.startsWith('[');
  bool utf = false;
  if (!xml) {
    utf = textUtf8(f);
    need(!bom || utf);
  }
  QHash<QString, QStringList> links;
  QSet<QString> neo = known;
  neo.unite({"neogeo", "svcpcb", "svcpcba", "ms5pcb"});
  Catalog db;
  int total = 0;
  for (int pass = 0; pass < 2; pass++) {
    need(f.seek(!xml && bom ? 3 : 0));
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
      XmlDatInput input(f);
      QXmlStreamReader x(&input);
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
      need(!x.hasError() && input.ok());
    } else {
      static const QRegularExpression field(
          R"dat((\w+)\s+(?:"([^"]*)"|([^\s()]+)))dat");
      QString parent, rom;
      bool inGame = false, gamesSection = false;
      int rcMode = 0; // 1: old byte delimiter; 2: UTF-8 delimiter
      while (!f.atEnd()) {
        const auto raw = f.readLine(65537);
        need(!raw.isEmpty() && raw.size() < 65536 && textBytes(raw));
        auto bytes = raw.trimmed();
        if (rc) {
          if (bytes.isEmpty())
            continue;
          if (bytes.startsWith('[')) {
            need(bytes.endsWith(']'));
            gamesSection = bytes.toUpper() == "[GAMES]";
            continue;
          }
          if (!gamesSection) {
            need(!bytes.startsWith('\xac') && !bytes.startsWith("\xc2\xac"));
            continue;
          }
          const int mode = bytes.startsWith("\xc2\xac") ? 2 :
                           bytes.startsWith('\xac') ? 1 : 0;
          need(mode && (!rcMode || mode == rcMode));
          rcMode = mode;
          // UTF-8 mode is strict for the entire file. Latin-1 cannot
          // unambiguously encode a mixed UTF-8 delimiter.
          need(mode == 2 ? utf : !bom && !bytes.contains("\xc2\xac"));
          auto line = mode == 2 ? QString::fromUtf8(bytes) :
                                  QString::fromLatin1(bytes);
          auto cols = line.split(QChar(0xac));
          bool validSize = false;
          need(cols.size() == 11 && cols.first().isEmpty() &&
               cols.last().isEmpty() && !cols[3].isEmpty() &&
               !cols[5].isEmpty() && hex(cols[6].toLower(), 8) &&
               cols[7].toInt(&validSize) > 0 && validSize);
          start(cols[3], cols[1], cols[8], {});
          add(cols[5], cols[7], cols[6], {}, {}, {}, cols[9]);
          continue;
        }
        if (utf) {
          Utf8Check lineCheck;
          need(lineCheck.feed(bytes) && !lineCheck.remaining);
        }
        auto line = utf ? QString::fromUtf8(bytes) : QString::fromLatin1(bytes);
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
