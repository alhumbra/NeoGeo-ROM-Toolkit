// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.3 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "romtools.h"
inline QString wkFilename(const QJsonObject &record) {
  auto name = record["wkName"].toString();
  if (!QRegularExpression("^[a-zA-Z0-9_-]+(?:[.][a-zA-Z0-9_-]+)?$")
           .match(name)
           .hasMatch())
    return record["name"].toString();
  return name;
}
struct Identity {
  QString set = "—", chip = "—", state = "—", match, title, method, canonical,
          sources;
  int quality = 0;
};
inline QString gameId(int id) {
  return QString::number(id).rightJustified(3, '0');
}
inline Identity describe(const Item &x, const QJsonObject &db) {
  Identity d;
  d.match = tr4("Unknown|未登録|未注册|未登錄");
  auto rec = x.match;
  static const QRegularExpression rx("^([0-9]{3})[-_.]([pcvms])([0-9]*)",
                                     QRegularExpression::CaseInsensitiveOption);
  auto guess = rx.match(x.name);
  int id = hintId(x);
  const auto rows = db["roms"].toArray();
  QStringList sources, names;
  bool sameName = false, sameSize = false;
  for (const QJsonValue v : rows) {
    if (v["name"].toString().compare(x.name, Qt::CaseInsensitive) == 0) {
      sameName = true;
      if (v["size"].toInt() == x.data.size())
        sameSize = true;
    }
    if (rec.isEmpty() || v["size"].toInt() != x.data.size() ||
        v["crc"].toString() != x.crc32)
      continue;
    if (v["sha"].toString() != x.sha1 &&
        !(v["wk"].toBool() && v["sha"].toString().isEmpty()))
      continue;
    names << v["set"].toString() + " / " + v["name"].toString();
    if (!v["sha"].toString().isEmpty())
      sources << "MAME";
    if (v["fb"].toBool())
      sources << "FBNeo";
    if (v["wk"].toBool()) {
      sources << "WinKawaks";
      if (v["wkName"].isString())
        names << "WinKawaks / " + wkFilename(v.toObject());
    }
  }
  auto k = QString::number(id);
  auto game = db["games"].toObject().value(k).toString();
  if (!game.isEmpty()) {
    d.title =
        gameId(id) + "  " + db["titles"].toObject().value(k).toString(game);
    d.method = ruleFor(db, id).cmc;
  }
  if (!rec.isEmpty()) {
    d.set = rec["set"].toString();
    auto slot = rx.match(rec["name"].toString());
    d.chip = slot.hasMatch() ? slot.captured(2).toUpper() + slot.captured(3)
                             : rec["t"].toString();
    d.quality = rec["sha"].toString().isEmpty() ? 2 : 3;
    d.match = d.quality == 3 ? tr4("Match|一致|一致|一致")
                             : tr4("CRC only|CRCのみ|仅CRC|僅CRC");
    d.state = rec["op"].toInt() == 1 ? tr4("Encrypted|暗号化済|已加密|已加密")
                                     : tr4("Plain|平文|明文|明文");
    sources.removeDuplicates();
    names.removeDuplicates();
    d.canonical = names.join("\n");
    d.sources = sources.join(" / ");
  } else {
    if (guess.hasMatch() && !game.isEmpty()) {
      d.chip = guess.captured(2).toUpper() + guess.captured(3);
      d.set = game + " ?";
      d.match = tr4("Inferred|推定|推测|推測");
      d.quality = 1;
      auto lower = x.name.toLower();
      if (lower.contains("_decrypted"))
        d.state = tr4("Plain ?|復号済？|已解密？|已解密？");
      if (lower.contains("_encrypted"))
        d.state = tr4("Encrypted ?|暗号化済？|已加密？|已加密？");
    }
    if (sameName) {
      d.quality = -1;
      d.match = sameSize ? tr4("Hash differs|ハッシュ相違|哈希不符|雜湊不符")
                         : tr4("Size differs|容量相違|大小不符|大小不符");
    }
  }
  return d;
}
inline QString cryptName(const Job &j) {
  return gameId(j.id) + "-" + QChar(j.type).toLower() +
         (j.op == 0 ? "_encrypted.bin" : "_decrypted.bin");
}
inline QStringList toolNames(const Job &j, const QString &input, int count) {
  auto base = QFileInfo(input).completeBaseName().left(72);
  base.replace(QRegularExpression("[^A-Za-z0-9_-]+"), "_");
  if (base.isEmpty())
    base = "file";
  static const QMap<int, QString> suffix{
      {6, "p_joined"},     {7, "p"},
      {8, "swap"},         {9, "cut"},
      {10, "joined"},      {11, "part"},
      {17, "interleave8"}, {18, "interleave16"},
      {19, "separate8"},   {20, "separate16"},
      {21, "patched"},     {22, "bswap_split"},
      {23, "bswap_join"},  {31, "padded"},
      {33, "nibble"},      {34, "nibble_join"},
      {35, "nibble_swap"}};
  QStringList names;
  for (int i = 1; i <= count; i++) {
    QString stem = (j.op == 6 || j.op == 7 ? "271-" : base + "_") +
                   suffix.value(j.op, "output");
    if (j.op == 33)
      stem += i == 1 ? "_high" : "_low";
    else if (j.op == 7)
      stem += QString::number(i);
    else if (count > 1)
      stem += QString("-%1").arg(i, 2, 10, QChar('0'));
    names << stem + ".bin";
  }
  return names;
}
// Only emit database chip names when the layout can be reconstructed.
inline bool splitChips(const Job &j, const B &data, const QJsonObject &db,
                       int mode, Parts &parts, QStringList &names) {
  if (j.op != 0 || mode == 0)
    return false;
  auto set = db["games"].toObject().value(QString::number(j.id)).toString() +
             QString::fromLatin1(j.sub);
  QList<QJsonObject> refs;
  for (QJsonValue r : db["roms"].toArray()) {
    if (r["set"].toString() != set ||
        r["t"].toString() != QString(QChar(j.type)))
      continue;
    if (!r["op"].toInt() ||
        (mode == 2 ? !r["wk"].toBool()
                   : r["sha"].toString().isEmpty() && !r["fb"].toBool()))
      return false;
    refs << r.toObject();
  }
  if (refs.isEmpty())
    return false;
  const bool sma = j.type == 'P' && smaProgram(j.id);
  std::sort(refs.begin(), refs.end(),
            [sma](const QJsonObject &a, const QJsonObject &b) {
              if (sma && a["size"] != b["size"])
                return a["size"].toInt() < b["size"].toInt();
              return a["name"].toString() < b["name"].toString();
            });
  int bytes = 0;
  QStringList labels;
  for (auto &r : refs) {
    int n = r["size"].toInt();
    if (n <= 0 || n > data.size() - bytes)
      return false;
    bytes += n;
    labels << (mode == 2 ? wkFilename(r) : r["name"].toString());
  }
  int offset = 0;
  if (sma && data.size() == 9 * MB) {
    offset = 3 * MB / 4;
    if (refs.first()["size"].toInt() != MB / 4 ||
        data.mid(offset, MB / 4) == B(MB / 4, 0))
      return false;
  }
  if (bytes != data.size() - offset)
    return false;
  Parts pieces;
  if (j.type == 'P' && j.id == 271)
    pieces = unpackP(data);
  else if (j.type == 'C' || (j.type == 'P' && (j.id == 268 || j.id == 269))) {
    int len = refs.first()["size"].toInt();
    if (refs.size() % 2 || len * qsizetype(refs.size()) != bytes)
      return false;
    pieces = split(data, len, j.type == 'C' ? 1 : 2);
  } else {
    int pos = offset;
    for (auto &r : refs) {
      int n = r["size"].toInt();
      pieces << data.mid(pos, n);
      pos += n;
    }
  }
  if (pieces.size() != refs.size())
    return false;
  for (int i = 0; i < pieces.size(); i++)
    if (pieces[i].size() != refs[i]["size"].toInt())
      return false;
  parts += pieces;
  names += labels;
  return true;
}
