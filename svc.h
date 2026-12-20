// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "identity.h"
#include "pcbbios.h"
#include "svczip.h"

// FBNeo d_neogeo.cpp: svcRomDesc, svcpcbRomDesc, svcpcbaRomDesc and
// ms5pcbRomDesc. Resolve by reference CRC/SHA first; retain named modified
// chips with a warning.
struct BoardPlan {
  QString target, source;
  QList<int> rows;
  QStringList missing;
  bool kawaks = false;
  bool generated = false, modified = false, archive = false;
  B pcbP;
  QMap<QString, B> bios;
  QStringList missingBios;
  bool compat() const {
    return archive && target == "svcpcb" && pcbP.isEmpty();
  }
  Parts input;
  bool ready() const {
    if (!source.isEmpty())
      return missing.empty() && input.size() == (source == "svcpcb" ? 6 : 8);
    return input.size() == (target == "mslug5" ? 8
                            : archive          ? 13
                                               : 10) &&
           missing.isEmpty();
  }
};
inline BoardPlan planBoard(const Items &items, const QJsonArray &records,
                    bool alternate, bool archive = false, bool metal = false,
                    bool reverse = false, QString source = {},
                    QString dest = {}, bool kawaks = false) {
  BoardPlan p;
  p.kawaks = kawaks;
  if (metal)
    need(archive);
  need(!reverse || metal);
  p.target = reverse     ? "mslug5"
             : metal     ? "ms5pcb"
             : alternate ? "svcpcba"
                         : "svcpcb";
  p.archive = archive;
  QStringList pcbNames;
  if (!source.isEmpty()) {
    need(source == "svcpcb" || source == "svcpcba");
    p.source = source;
    p.target = dest;
    if (source == "svcpcb")
      pcbNames = {"269-c1.c1", "269-c2.c2", "269-v1.v1",
                  "269-v2.v2", "269-p1.p1", "269-m1.m1"};
    else
      pcbNames = {"269-c1a.c1", "269-c2a.c2", "269-c3a.c3", "269-c4a.c4",
                  "269-v1a.v1", "269-p1a.p1", "269-p2a.p2", "269-m1.m1"};
  }
  if (archive && !reverse && dest != "svc") {
    for (auto &item : items)
      if (!metal && !alternate && item.data.size() == 32 * MB &&
          item.sha1 == "19b40d32188a8bace6d2d570c6cf3d2f1e31e379")
        p.pcbP = item.data;
    auto bios = identifyBios(items, false, kawaks);
    p.bios = bios.files;
    p.rows += bios.rows;
    p.missingBios = bios.missing;
    p.generated = bios.generated;
  }
  for (int k = 0; k < (!pcbNames.empty()      ? pcbNames.size()
                       : p.target == "mslug5" ? 8
                       : archive              ? 13
                                              : 10);
       k++) {
    QString name = k < 8 ? QString("269-c%1r.c%1").arg(k + 1)
                         : QString("269-v%1.v%1").arg(k - 7);
    if (k >= 10)
      name = QStringList{"269-p1.p1", "269-p2.p2", "269-m1.m1"}.at(k - 10);
    if (metal) {
      if (k < 8)
        name = QString("268-c%1c.c%1").arg(k + 1);
      else if (k < 10)
        name = QString("268-v%1c.v%1").arg(k - 7);
      else
        name =
            QStringList{"268-p1cr.p1", "268-p2cr.p2", "268-m1.m1"}.at(k - 10);
    }
    if (reverse)
      name = k < 4 ? QString("268-c%1.c%1").arg(k + 1)
                   : QStringList{"268-v1.v1", "268-p1r.p1", "268-p2r.p2",
                                 "268-m1.m1"}
                         .at(k - 4);
    if (!pcbNames.empty())
      name = pcbNames[k];
    QJsonObject ref;
    for (QJsonValue e : records)
      if (e["set"].toString() == (!source.isEmpty() ? source
                                  : reverse         ? "ms5pcb"
                                  : metal           ? "mslug5"
                                                    : "svc") &&
          e["name"].toString() == name)
        ref = e.toObject();
    if (ref.isEmpty()) {
      p.missing << name;
      continue;
    }
    QList<int> good, named;
    for (int i = 0; i < items.size(); i++) {
      const auto &x = items[i];
      if (x.data.size() != ref["size"].toInt())
        continue;
      if (x.crc32 == ref["crc"].toString() && x.sha1 == ref["sha"].toString())
        good << i;
      else if (x.name.compare(name, Qt::CaseInsensitive) == 0 ||
               x.name.compare(wkFilename(ref), Qt::CaseInsensitive) == 0)
        named << i;
    }
    auto candidates = good.isEmpty() ? named : good;
    if (candidates.empty() || (good.empty() && candidates.size() != 1) ||
        p.rows.contains(candidates.first())) {
      p.missing << name;
      continue;
    }
    p.modified |= good.isEmpty();
    p.rows << candidates.first();
    p.input << items[candidates.first()].data;
  }
  return p;
}
struct BoardResult {
  QString path;
  QStringList report;
  int matched = 0;
};
inline BoardResult writeBoard(const BoardPlan &plan, const QJsonArray &records,
                       const QString &root) {
  need(plan.ready());
  Parts out;
  QStringList names;
  if (!plan.source.isEmpty()) {
    bool flat = plan.source == "svcpcb";
    auto &a = plan.input;
    auto c = join(a.mid(0, flat ? 2 : 4), flat ? 0 : 2);
    Parts v = flat ? a.mid(2, 2) : split(a[4], 8 * MB);
    Parts p = flat ? split(a[4].left(8 * MB), 4 * MB, 2) : a.mid(5, 2);
    if (plan.target != "svc") {
      BoardPlan m = plan;
      m.source.clear();
      m.input = split(board(c, 269, false), 8 * MB, 1) + v + p;
      m.input << a.last();
      return writeBoard(m, records, root);
    }
    out = split(board(c, 269, false), 8 * MB, 1) + v + p;
    out << a.last();
    for (int i = 1; i <= 8; i++)
      names << QString("269-c%1r.c%1").arg(i);
    names << "269-v1.v1" << "269-v2.v2" << "269-p1.p1" << "269-p2.p2"
          << "269-m1.m1";
  } else if (plan.target == "mslug5") {
    out = split(board(join(plan.input.mid(0, 4), 2), 268, false), 8 * MB, 1);
    out += split(plan.input[4], 8 * MB);
    out += plan.input.mid(5, 3);
    for (int i = 1; i <= 8; ++i)
      names << QString("268-c%1c.c%1").arg(i);
    names << "268-v1c.v1" << "268-v2c.v2" << "268-p1cr.p1" << "268-p2cr.p2"
          << "268-m1.m1";
  } else {
    bool metal = plan.target == "ms5pcb";
    bool alt = metal || plan.target == "svcpcba";
    auto c = board(join(plan.input.mid(0, 8), 1), metal ? 268 : 269, true);
    out = alt ? split(c, 16 * MB, 2) : split(c, 32 * MB);
    auto v = plan.input.mid(8, 2);
    if (alt)
      out << join(v, 0);
    else
      out += v;
    for (int i = 1; i <= (alt ? 4 : 2); i++)
      names << QString(metal ? "268-c%1.c%1"
                       : alt ? "269-c%1a.c%1"
                             : "269-c%1.c%1")
                   .arg(i);
    if (alt)
      names << (metal ? "268-v1.v1" : "269-v1a.v1");
    else
      names << "269-v1.v1" << "269-v2.v2";
    if (plan.archive) {
      names << (metal ? "268-m1.m1" : "269-m1.m1");
      out << plan.input[12];
      if (alt) {
        if (metal)
          names << "268-p1r.p1" << "268-p2r.p2";
        else
          names << "269-p1a.p1" << "269-p2a.p2";
        out << plan.input[10] << plan.input[11];
      } else {
        names << "269-p1.p1";
        out << (plan.compat() ? svcCompatP(plan.input[10], plan.input[11])
                              : plan.pcbP);
      }
    }
  }
  need(names.size() == out.size());
  BoardResult result;
  for (int i = 0; i < names.size(); i++) {
    QJsonObject ref;
    for (QJsonValue r : records)
      if (r["set"].toString() == plan.target &&
          r["name"].toString() == names[i])
        ref = r.toObject();
    need(ref["size"].toInt() == out[i].size());
    if (plan.kawaks)
      names[i] = wkFilename(ref);
    auto code = crc(out[i]);
    bool ok =
        code == ref["crc"].toString() && sha(out[i]) == ref["sha"].toString();
    if (plan.compat() && names[i] == "269-p1.p1") {
      need(code == ref["crc"].toString() && !ok);
      result.report << names[i] + "   " + code + "   COMPAT • SHA-1 ≠";
      continue;
    }
    if (ok)
      result.matched++;
    result.report << names[i] + "   " + code +
                         (ok ? "   OK" : "   ≠ " + ref["crc"].toString());
  }
  need(plan.modified || result.matched + int(plan.compat()) == out.size());
  for (auto it = plan.bios.cbegin(); it != plan.bios.cend(); ++it) {
    names << it.key();
    out << it.value();
    result.report << it.key() + "   " + crc(it.value()) + "   OK";
    result.matched++;
  }
  result.path = plan.archive ? boardZip(root, plan.target, names, out)
                             : saveParts(root, out, names, plan.target);
  return result;
}
