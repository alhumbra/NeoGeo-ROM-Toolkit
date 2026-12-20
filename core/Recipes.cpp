// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "Recipes.h"

int Recipes::loadRecipes(const QString &path) {
  encryptedTypes.clear();
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly))
    return ExitCode::MissingRecipes;
  constexpr qint64 maxRecipe = 4 * MB;
  QByteArray config = file.read(maxRecipe + 1);
  if (config.size() > maxRecipe || config.size() != file.size())
    return ExitCode::InvalidRecipes;
  db = QJsonDocument::fromJson(config).object();
  records = db["roms"].toArray();
  games = db["games"].toObject();
  routes = db["zipRoutes"].toObject();
  if (records.isEmpty() || records.size() > 4096 || games.isEmpty() || games.size() > 256 ||
      routes.isEmpty())
    return ExitCode::InvalidRecipes;
  const QRegularExpression hex8(R"(\A[0-9a-fA-F]{8}\z)");
  const QRegularExpression hex40(R"(\A[0-9a-f]{40}\z)");
  for (auto it = games.constBegin(); it != games.constEnd(); ++it) {
    int id = it.key().toInt();
    if (id < 1 || id > 999 || it.key() != QString::number(id) ||
        !safeLeaf(it.value().toString()))
      return ExitCode::InvalidRecipes;
  }
  const auto keys = db["keys"].toObject();
  for (auto it = keys.constBegin(); it != keys.constEnd(); ++it)
    if (!hex8.match(it.value().toString()).hasMatch())
      return ExitCode::InvalidRecipes;
  for (const auto &v : records) {
    const auto r = v.toObject();
    const auto t = r["t"].toString(), digest = r["sha"].toString();
    if (!games.contains(QString::number(r["id"].toInt())) || !safeLeaf(r["name"].toString()) ||
        !safeLeaf(r["set"].toString()) ||
        (r.contains("wkName") && !safeLeaf(r["wkName"].toString())) || t.size() != 1 ||
        !QString("PCMVS").contains(t) || r["size"].toInt() <= 0 ||
        r["size"].toInt() > 128 * MB || r["op"].toInt(-1) < 0 || r["op"].toInt() > 1 ||
        !hex8.match(r["crc"].toString()).hasMatch() ||
        !(hex40.match(digest).hasMatch() ||
          (r["sha"].isString() && digest.isEmpty() && r["wk"].toBool())))
      return ExitCode::InvalidRecipes;
  }
  const QMap<QString, QStringList> allowedRoutes{{"svc", {"svcpcb", "svcpcba"}},
                                                 {"svcpcb", {"svc", "svcpcba"}},
                                                 {"svcpcba", {"svc", "svcpcb"}},
                                                 {"mslug5", {"ms5pcb"}},
                                                 {"ms5pcb", {"mslug5"}}};
  for (auto it = routes.constBegin(); it != routes.constEnd(); ++it) {
    auto allowed = allowedRoutes.value(it.key());
    auto destinations = it.value().toArray();
    if (destinations.isEmpty() || destinations.size() > 2)
      return ExitCode::InvalidRecipes;
    for (const auto &target : destinations)
      if (!allowed.removeOne(target.toString()))
        return ExitCode::InvalidRecipes;
  }
  // A plain chip is only convertible if this title has an encrypted layout.
  for (const auto &entry : db["roms"].toArray()) {
    auto row = entry.toObject();
    if (row["op"].toInt() == 1 && !row["set"].toString().contains("pcb"))
      encryptedTypes.insert({row["id"].toInt(), row["t"].toString()});
  }
  return 0;
}

bool Recipes::eligible(const QJsonObject &row) const {
  return encryptedTypes.contains({row["id"].toInt(), row["t"].toString()});
}

B Recipes::key(int id) const {
  return B::fromHex(db["keys"].toObject()[QString::number(id)].toString().toLatin1());
}
