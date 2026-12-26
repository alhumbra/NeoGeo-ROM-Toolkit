// NRT. Synthetic fixtures only. See NOTICE.txt.
#include "core/Audit.h"
#include <cstdio>
using namespace audit;
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  try {
    if (argc > 1) {
      QStringList previous;
      for (int i = 1; i < argc; i++) {
        QFile file(app.arguments()[i]);
        need(file.open(QIODevice::ReadOnly));
        QElapsedTimer t;
        t.start();
        auto db = parse(file, {});
        need(db.contains("zupapa") && db.contains("2020bbh") &&
             !db.contains("sf2"));
        auto elapsed = t.elapsed();
        need(db.contains("neogeo"));
        if (!previous.isEmpty())
          need(previous == db.keys());
        previous = db.keys();
        QTemporaryDir tmp;
        need(tmp.isValid());
        auto cache = tmp.filePath("cache");
        need(save(cache, db));
        t.restart();
        need(load(cache) == db);
        printf("%lld sets, import %lld ms, cache %lld bytes, reload and "
               "compare %lld ms\n",
               (long long)db.size(), (long long)elapsed,
               (long long)QFileInfo(cache).size(), (long long)t.elapsed());
      }
      return 0;
    }
    auto decode = [](QByteArray b) {
      QBuffer f(&b);
      need(f.open(QIODevice::ReadOnly));
      return parse(f, {});
    };
    QTemporaryDir dir;
    need(dir.isValid());
    auto input = dir.filePath("raw.bin");
    QFile f(input);
    need(f.open(QIODevice::NewOnly | QIODevice::WriteOnly) &&
         f.write("abc") == 3);
    f.close();
    auto items = scan({input}, {});
    auto xml = QByteArray(R"(<datafile>
 <game name="child" cloneof="parent"><rom name="opt.bin" size="3" crc="deadbeef" optional="yes"/></game>
 <machine name="wrong"><rom name="bad" size="3" crc="deadbeef"/></machine>
 <machine name="parent" romof="neogeo">
 <rom name="new.bin" size="3" crc="352441C2" sha1="a9993e364706816aba3e25717850c26c9cd0d89d"/>
 <rom name="absent" size="3" crc="00001234"/>
 <rom name="essential" size="3" crc="00001234" optional="no"/>
 <rom name="undumped" status="nodump"/>
 <rom name="shared" merge="bios" size="3" crc="00001234"/>
 <rom name="raw.bin" size="3" crc="352441c2" sha1="0000000000000000000000000000000000000000"/>
 <rom name="../evil.bin" size="3" crc="352441c2"/>
 </machine></datafile>)");
    auto db = decode(xml);
    need(db.size() == 2 && ranked(db, items).first() == "parent");
    need(!save(input, db) && !isCache(input));
    auto rows = db["parent"];
    auto item = rows.first().toObject();
    item["set"] = "test";
    item["fb"] = true;
    need(internal({item, item}, false)["test"].size() == 1);
    auto result = compare(rows, items);
    need(result.size() == 7 && result[0].state == Exact &&
         result[1].state == Missing && result[2].state == Required &&
         result[3].state == NoDump && result[4].state == Shared &&
         result[5].state == Mismatch && result[6].state == Unsafe);
    need(compare(db["child"], items)[0].state == Optional);
    auto alias = items;
    alias[0].name = "new.bin";
    need(compare(rows, items + alias)[0].input == 1);
    alias[0].data = "xyz";
    need(compare(rows, items + alias)[0].state == Ambiguous);
    need(safeArchiveLeaf("sp1.jipan.1024") && !safeArchiveLeaf("CON.x.y") &&
         !safeArchiveLeaf("test..rom"));
    auto cache = dir.filePath("test.cache");
    need(save(cache, db) && load(cache) == db);
    QFile corrupt(cache);
    need(corrupt.open(QIODevice::Append) && corrupt.write("!") == 1);
    corrupt.close();
    need(load(cache).isEmpty());
    need(!tryOperation([&] { decode(xml.chopped(6)); }));
    auto zip = exportZip(dir.path(), "parent", rows, items);
    auto copy = scan({zip}, {});
    need(copy.size() == 1 && copy[0].name == "new.bin" &&
         copy[0].data == "abc");
    need(zip != exportZip(dir.path(), "parent", rows, items) &&
         scan({input}, {}).first().data == "abc");
    need(!tryOperation([&] { exportZip(dir.path(), "../bad", rows, items); }));
    auto cmp = decode("clrmamepro (\n)\ngame (\n name demo\n romof neogeo\n "
                      "rom ( name a.bin size 3 crc 352441c2 )\n)\n");
    need(compare(cmp["demo"], items).at(0).state == CrcOnly);
    auto rc = decode(
        QByteArray("[GAMES]\n|demo|Demo|demo|Demo|a.bin|352441c2|3|neogeo||\n")
            .replace('|', char(0xac)));
    need(rc == cmp);
    // XML declaration is restricted before Qt receives any bytes.
    const auto bom = QByteArray::fromHex("efbbbf");
    const auto utfDecl = QByteArray("<?xml version=\"1.0\" encoding=\"UTF-8\"?>");
    need(decode(utfDecl + xml) == db);
    need(decode(bom + utfDecl + xml) == db);
    need(decode("<?xml version='1.0' encoding='us-ascii'?>" + xml) == db);
    need(decode("<?xml version=\"1.0\"?>" + xml) == db);
    const auto unicodeName = QString::fromUtf8(u8"日本語€.bin");
    auto unicodeXml = xml;
    unicodeXml.replace("new.bin", unicodeName.toUtf8());
    need(decode(utfDecl + unicodeXml)["parent"].first().toObject()["name"] ==
         unicodeName);
    const auto reject = [&](const QByteArray &bytes) {
      need(!tryOperation([&] { decode(bytes); }));
    };
    for (const auto &enc : {"x11-compound-text", "COMPOUND_TEXT", "UTF-16",
                            "ISO-8859-1", "Shift_JIS", "UTF-7", "UTF8"}) {
      auto decl = "<?xml version=\"1.0\" encoding=\"" + QByteArray(enc) + "\"?>";
      reject(decl + xml);
      reject(bom + decl + xml);
    }
    reject(" \n" + QByteArray("<?xml version=\"1.0\" encoding=\"UTF-8\"?>") + xml);
    reject("<?xml version=\"1.0\" encoding=\"UTF-8\" encoding=\"US-ASCII\"?>" + xml);
    reject("<?xml version='1.0' encoding='US-ASCII'?>" + unicodeXml);
    reject(QByteArray::fromHex("fffe") + xml);
    reject(QByteArray::fromHex("0000feff") + xml);
    for (const auto &bad : {"c0af", "eda080", "f4908080", "e282", "ff", "00"}) {
      auto badXml = unicodeXml;
      badXml.replace(unicodeName.toUtf8(), QByteArray::fromHex(bad));
      reject(utfDecl + badXml);
    }
    // Split a valid multi-byte code point across the 4096-byte gate boundary.
    auto padded = QByteArray("<!--") + QByteArray(4091, 'a') +
                  QString::fromUtf8(u8"€").toUtf8() + "-->" + xml;
    need(decode(padded) == db);
    auto late = QByteArray("<!--") + QByteArray(4090, 'a') +
                "<?xml version='1.0' encoding='x11-compound-text'?>" + "-->" + xml;
    reject(late);
    reject("<?xml " + QByteArray(4096, ' ') +
           "version='1.0' encoding='UTF-8'?>" + xml);
    auto malformedTail = padded;
    malformedTail.append(char(0xe2));
    reject(malformedTail);
    auto truncated = padded;
    truncated.chop(1);
    reject(truncated);
    // UTF-8 CMP and unmarked Latin-1 CMP, plus the BOM policy.
    auto cmpText = QByteArray("clrmamepro (\n)\ngame (\n name demo\n romof neogeo\n "
                              "rom ( name \"a.bin\" size 3 crc 352441c2 )\n)\n");
    auto cmpUtf = cmpText;
    cmpUtf.replace("a.bin", unicodeName.toUtf8());
    const auto cmpUtfDb = decode(cmpUtf);
    need(cmpUtfDb["demo"].first().toObject()["name"] == unicodeName);
    need(decode(bom + cmpUtf) == cmpUtfDb);
    auto cmpLatin = cmpText;
    cmpLatin.replace("a.bin", QByteArray("caf\xe9.bin"));
    need(decode(cmpLatin)["demo"].first().toObject()["name"] ==
         QString::fromLatin1("caf\xe9.bin"));
    reject(bom + cmpLatin);
    auto cmpNul = cmpText;
    cmpNul.replace("a.bin", QByteArray("a\0.bin", 6));
    reject(cmpNul);
    // WinKawaks legacy delimiter AC and UTF-8 C2 AC. U+20AC includes
    // byte AC in a multibyte character: splitting raw bytes would corrupt it.
    auto rcText = QByteArray("[GAMES]\n|demo|Demo|demo|Demo|a.bin|352441c2|3|neogeo||\n");
    auto rcU = rcText;
    rcU.replace("a.bin", unicodeName.toUtf8());
    rcU.replace("|", "\xc2\xac");
    need(decode(rcU) == cmpUtfDb);
    need(decode(bom + rcU) == cmpUtfDb);
    auto rcL = rcText;
    rcL.replace("a.bin", QByteArray("caf\xe9.bin"));
    rcL.replace('|', char(0xac));
    need(decode(rcL) == decode(cmpLatin));
    reject(bom + rcL);
    auto legacy = rcText;
    legacy.replace('|', char(0xac));
    auto encoded = rcText;
    encoded.replace("|", "\xc2\xac");
    need(decode(legacy) == cmp && decode(encoded) == cmp);
    reject(legacy + encoded.mid(8));
    reject(encoded + legacy.mid(8));
    auto mixed = encoded;
    mixed.replace("\xc2\xac" "a.bin", "\xac" "a.bin");
    reject(mixed);
    mixed = legacy;
    mixed.replace("\xac" "a.bin", "\xc2\xac" "a.bin");
    reject(mixed);
    auto foreign = rcU;
    foreign.replace(unicodeName.toUtf8(), QByteArray::fromHex("e282"));
    reject(foreign);
    auto extraColumn = encoded;
    extraColumn.replace("a.bin", "a\xc2\xac" "extra.bin");
    reject(extraColumn);
    auto missingColumn = legacy;
    missingColumn.replace("\xac" "352441c2", "");
    reject(missingColumn);
    auto noTrailing = legacy;
    noTrailing.chop(2);
    reject(noTrailing);
    reject(legacy + "broken row\n");

    auto bios = decode("resource (\n name neogeo\n rom ( name bios.bin size 3 "
                       "crc 352441c2 )\n)\n");
    need(bios.contains("neogeo"));
    return 0;
  } catch (const QString &e) {
    qWarning() << e;
    return 1;
  } catch (...) {
    return 2;
  }
}
