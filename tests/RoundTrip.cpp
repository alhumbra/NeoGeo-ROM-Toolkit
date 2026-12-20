// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "Tests.h"
// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.2 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#include "svc.h"
int tests() {
  QFile report("tests.log");
  if (!report.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
    report.setFileName("tests-" + QUuid::createUuid().toString(QUuid::WithoutBraces) + ".log");
    if (!report.open(QIODevice::WriteOnly | QIODevice::NewOnly))
      return 2;
  }
  QTextStream log(&report);
  int failures = 0;
  auto check = [&](QString name, auto fn) {
    log << name << " ";
    log.flush();
    try {
      need(fn());
      log << "PASS";
    } catch (const QString &err) {
      failures++;
      log << "FAIL " << err;
    } catch (...) {
      failures++;
      log << "FAIL";
    }
    log << Qt::endl;
  };
  auto rejects = [](auto fn) {
    try { fn(); } catch (...) { return true; }
    return false;
  };
  check("nibble disk roundtrip", [&] {
    QTemporaryDir tmp;
    need(tmp.isValid());
    Job j{0, 33, 0, 0, 'C', {}, {}};
    auto chips = j.run({B::fromHex("a512")});
    auto names = toolNames(j, "sample.bin", 2);
    QDir dir(saveParts(tmp.path(), chips, names));
    auto rows = scan({dir.filePath("sample_nibble_high.bin"),
                      dir.filePath("sample_nibble_low.bin")}, {});
    return rows[0].data == B::fromHex("0a01") && rows[1].data == B::fromHex("0502");
  });
  check("SMA disk names", [&] {
    QTemporaryDir tmp;
    need(tmp.isValid());
    QStringList names{"kf.neo-sma","green.neo-sma","neo-sma","white.neo-sma"};
    QDir d(saveParts(tmp.path(), {"1","2","3","4"}, names));
    for (int i = 0; i < names.size(); ++i)
      need(scan({d.filePath(names[i])}, {}).first().data == B::number(i+1));
    return true;
  });
  check("bounded split", [&] {
    return rejects([&] { split(B(65536, 1), 1); }) &&
           rejects([&] { split(B(8, 1), 0); }) &&
           rejects([&] { split(B(8, 1), 3); });
  });
  check("rollback and reserved names", [&] {
    QTemporaryDir tmp;
    need(tmp.isValid());
    for (QString name : {"../bad.bin", "a:b.bin", "bad.bin\n","CON.bin","same.bin"})
      need(rejects([&]{saveParts(tmp.path(), {"a","b"}, {"same.bin",name});}));
    return QDir(tmp.path()).isEmpty();
  });
  check("strict SHA before CRC fallback", [&] {
    QTemporaryDir tmp;
    need(tmp.isValid());
    QDir dir(saveParts(tmp.path(), {"abc"}, {"data.bin"}));
    QJsonObject weak{{"size",3},{"crc",crc("abc")},{"wk",true}};
    auto strong = weak; strong["sha"] = sha("abc");
    return scan({dir.filePath("data.bin")},{weak,strong}).first().match == strong;
  });
  check("bad BSwap and nibble inputs", [&] {
    return rejects([&]{route({"ab","2 0 0 0 1"},1,false);}) &&
           rejects([&]{route({"ab","2 0 0 1 2"},1,false);}) &&
           rejects([&]{Job{0,34,0,0,'C',{}, {}}.run({B(1,16),B(1,0)});});
  });
  check("supplementary load budgets", [&] {
    QTemporaryDir tmp;
    need(tmp.isValid());
    QDir d(saveParts(tmp.path(), {"aa","bb"}, {"a.bin","b.bin"}));
    QStringList paths{d.filePath("a.bin"), d.filePath("b.bin")};
    return rejects([&]{scan(paths, {}, 3, 2);}) &&
           rejects([&]{scan(paths, {}, 4, 1);}) &&
           scan(paths, {}, 4, 2).size() == 2;
  });
  check("output name policy", [&] {
    return safeLeaf("neo-sma") && safeLeaf("kf.neo-sma") &&
           !safeLeaf("NUL.txt") && !safeLeaf("COM1") &&
           !safeLeaf("bad.bin\\n") && !safeLeaf("../bad");
  });
  B raw(64 * MB, 0);
  quint32 seed = 21;
  for (char &c : raw) {
    seed = 1664525 * seed + 1013904223;
    c = seed >> 24;
  }
  auto round = [&](int id, char t, int size, const char *sub = "") {
    check(QString("%1 %2 %3 %4").arg(id).arg(QChar(t)).arg(size).arg(sub), [&] {
      auto plain = raw.left(size);
      auto cipher = cryptRom(plain, id, t, true, sub);
      return cipher != plain && cryptRom(cipher, id, t, false, sub) == plain;
    });
  };
  for (int n : {131072, 262144, 524288})
    round(265, 'M', n);
  round(265, 'S', 131072);
  round(251, 'C', 64 * MB);
  round(255, 'C', 48 * MB);
  round(269, 'C', 64 * MB);
  round(263, 'V', 16 * MB);
  round(265, 'V', 16 * MB);
  for (int id : {242, 265, 266, 268, 269, 270, 271, 272})
    round(id, 'P', (id == 242 || id == 265 || id == 266 ? 5 : 8) * MB);
  round(271, 'P', 8 * MB, "h");
  check("271 split",
        [&] { return packP(unpackP(raw.left(9 * MB))) == raw.left(9 * MB); });
  check("M1", [&] {
    auto k = B::fromHex("32fb4d68");
    return m1(m1(B(131072, 0), k, true), k, false) == k;
  });
  check("M1 guard", [&] {
    try {
      m1(raw.left(131072), "abcd", true);
    } catch (...) {
      return true;
    }
    return false;
  });
  check("swap", [&] { return swap16("1234") == "2143"; });
  check("hash", [&] {
    return crc("123456789") == "cbf43926" &&
           sha("abc") == "a9993e364706816aba3e25717850c26c9cd0d89d";
  });
  check("svcpcb", [&] { return join(split(raw, 16 * MB, 2), 2) == raw; });
  for (int id : {268, 269})
    check(QString::number(id) + " PCB",
          [&] { return board(board(raw, id, true), id, false) == raw; });
  check("ZIP / new output", [&] {
    auto dir = freshDirectory(QDir::currentPath());
    auto cleanup = qScopeGuard([&] { dir.removeRecursively(); });
    QFile f(dir.filePath("fixture.zip"));
    if (!f.open(QIODevice::NewOnly | QIODevice::WriteOnly))
      throw f.fileName() + f.errorString();
    auto zipped = B::fromHex(
        "504b030414000000080046628e5d2639f4cb0b000000090000000b0000002e2e2f7061"
        "72742e62696e33343236313533b7b00400504b0102140014000000080046628e5d2639"
        "f4cb0b000000090000000b00000000000000000000008001000000002e2e2f70617274"
        "2e62696e504b0506000000000100010039000000340000000000");
    f.write(zipped);
    f.close();
    // Reject the original ../part.bin fixture without touching it.
    need(rejects([&] { scan({f.fileName()}, {}); }));
    need(f.open(QIODevice::ReadOnly) && f.readAll() == zipped);
    f.close();
    zipped.replace("../part.bin", "ok/part.bin");
    f.setFileName(dir.filePath("valid.zip"));
    need(f.open(QIODevice::NewOnly | QIODevice::WriteOnly));
    need(f.write(zipped) == zipped.size() && f.flush());
    f.close();
    auto x = scan({f.fileName()}, {}).first();
    auto a = saveParts(dir.path(), {x.data}),
         b = saveParts(dir.path(), {x.data});
    return a != b && x.data == "123456789" && x.name == "part.bin" &&
           f.open(QIODevice::ReadOnly) && f.readAll() == zipped;
  });
  check("S insert / extract", [&] {
    Job j{269, 3, 524288, 0, 'S', {}, {}};
    B s = raw.left(j.n);
    auto c = j.run({raw.left(MB), s});
    j.op = 2;
    return j.run(c).first() == s;
  });
  check("P size guard", [&] {
    try {
      cryptRom("bad", 271, 'P', true, "");
    } catch (...) {
      return true;
    }
    return false;
  });
  check("C lanes", [&] { return join(split(raw, 8 * MB, 1), 1) == raw; });
  check("recipes", [&] {
    QFile f(QCoreApplication::applicationDirPath() + "/recipes.json");
    need(f.open(QIODevice::ReadOnly));
    auto d = QJsonDocument::fromJson(f.readAll()).object();
    return d["roms"].toArray().size() >= 371 &&
           d["keys"].toObject().size() == 22;
  });
  for (int len : {0, 1, 4}) {
    check("BSwap " + QString::number(len), [&] {
      B cfg = len ? "4 0 0 1 0 2 1 3 1" : "8 7 0 6 0 5 0 4 0 3 0 2 0 1 0 0 0";
      B x = raw.left(4096);
      auto lanes = route({x, cfg}, len, false);
      lanes << cfg;
      return route(lanes, len, true).first() == x;
    });
  }
  for (int id : {70, 252, 253, 254, 256, 257, 259, 260, 261, 262, 263, 264, 265,
                 266, 267, 268, 270, 271, 272})
    round(id, 'C',
          MB * ((id == 70 || id == 252 || id == 259 || id == 260 || id == 267)
                    ? 16
                : id == 261 ? 32
                : id == 263 ? 48
                            : 64));
  for (int id : {264, 266, 267, 268, 269, 270, 271, 272})
    round(id, 'V', (id == 267 ? 4 : 16) * MB);
  for (auto pair : QList<QPair<int, B>>{{251, ""},
                                        {253, ""},
                                        {253, "h"},
                                        {256, ""},
                                        {256, "a"},
                                        {257, ""}}) {
    check("SMA " + QString::number(pair.first) + pair.second, [&] {
      auto encrypted = raw.left(9 * MB);
      auto p =
          cryptRom(encrypted, pair.first, 'P', false, pair.second.constData());
      auto c = cryptRom(p, pair.first, 'P', true, pair.second.constData());
      return c.mid(MB) == encrypted.mid(MB) &&
             cryptRom(c, pair.first, 'P', false, pair.second.constData()) == p;
    });
  }
  check("BIOS bank order", [] {
    B j(bankBytes, 'J'), a(bankBytes, 'A'), b(bankBytes, 'B');
    return sandwich(a + b + a + a, j) == j + b + j + b;
  });
  check("BIOS invalid size", [] {
    try {
      sandwich("a", "b");
    } catch (...) {
      return true;
    }
    return false;
  });
  check("BIOS missing nonfatal", [] {
    auto b = identifyBios({});
    return b.missing.size() == 3 && b.missing.contains("000-lo.lo") &&
           !b.generated;
  });
  check("Reject empty LO by hash", [] {
    B zero(131072, 0);
    Item x{"000-lo.lo", zero, crc(zero), sha(zero), {}};
    auto b = identifyBios({x});
    return b.missing.contains("000-lo.lo") && !b.files.contains("000-lo.lo");
  });
  check("ms5pcb ZIP synthetic round trip", [&] {
    QFile db(QCoreApplication::applicationDirPath() + "/recipes.json");
    need(db.open(QIODevice::ReadOnly));
    auto records =
        QJsonDocument::fromJson(db.readAll()).object()["roms"].toArray();
    Items in;
    QMap<QString, B> original;
    for (QJsonValue row : records) {
      auto r = row.toObject();
      if (r["set"].toString() != "mslug5")
        continue;
      auto name = r["name"].toString();
      B value(r["size"].toInt(), char(in.size() + 1));
      original.insert(name, value);
      in.prepend(Item{name, value, crc(value), sha(value), {}});
    }
    auto plan = planBoard(in, records, false, true, true);
    need(plan.ready() && plan.modified && plan.missingBios.size() == 3);
    in.removeLast();
    need(!planBoard(in, records, false, true, true).ready());
    auto dir = freshDirectory(QDir::currentPath());
    auto clean = qScopeGuard([&] { dir.removeRecursively(); });
    auto result = writeBoard(plan, records, dir.path());
    need(QFileInfo(result.path).fileName() == "ms5pcb.zip");
    QMap<QString, B> out;
    for (auto x : scan({result.path}, {}))
      out.insert(x.name, x.data);
    need(out.size() == 8 && out["268-m1.m1"] == original["268-m1.m1"]);
    need(out["268-p1r.p1"] == original["268-p1cr.p1"] &&
         out["268-p2r.p2"] == original["268-p2cr.p2"]);
    need(out["268-v1.v1"] == original["268-v1c.v1"] + original["268-v2c.v2"]);
    auto pcb = scan({result.path}, records);
    auto back = planBoard(pcb, records, false, true, true, true);
    need(back.ready() && back.modified && back.missingBios.isEmpty());
    pcb.removeLast();
    need(!planBoard(pcb, records, false, true, true, true).ready());
    auto restored = writeBoard(back, records, dir.path());
    need(QFileInfo(restored.path).fileName() == "mslug5.zip");
    QMap<QString, B> checkMvs;
    for (auto x : scan({restored.path}, {}))
      checkMvs.insert(x.name, x.data);
    need(checkMvs == original);
    Parts chips;
    for (int i = 1; i <= 4; i++)
      chips << out[QString("268-c%1.c%1").arg(i)];
    return board(join(chips, 2), 268, false) == join(plan.input.mid(0, 8), 1);
  });
  return failures;
}
