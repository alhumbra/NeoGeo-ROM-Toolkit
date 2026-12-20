// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "core/Conversion.h"
#include "core/Tools.h"
#include "cli/Options.h"

// Pure QtCore checks: no window system, private ROMs or test framework required.
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  try {
    const QRegularExpression placeholder("%[1-9]");
    auto tokens = [&](const QString &s) {
      QStringList result;
      auto it = placeholder.globalMatch(s);
      while (it.hasNext())
        result << it.next().captured();
      result.sort();
      return result;
    };
    for (auto entry : msg::all) {
      auto fields = QString::fromUtf8(entry).split('|');
      need(fields.size() == 4);
      for (lang = 0; lang < 4; ++lang)
        need(!fields[lang].isEmpty() && tr4(entry) == fields[lang] &&
             tokens(fields[lang]) == tokens(fields.first()));
    }
    lang = 0;
    need(validVerification("--verify-roundtrip", 4));
    need(!validVerification("--verify-roundtrip", 5));
    Recipes catalog;
    need(catalog.loadRecipes(app.applicationDirPath() + "/recipes.json") == 0);
    QTemporaryDir dir;
    need(dir.isValid());
    auto file = dir.filePath("output.bin");
    need(writeNewFile(file, "original"));
    need(!writeNewFile(file, "new"));
    need(scan({file}, {}).first().data == "original");
    need(catalog.loadRecipes(file) == ExitCode::InvalidRecipes);
    need(catalog.loadRecipes(dir.filePath("missing")) == ExitCode::MissingRecipes);
    for (int width : {0, 1, 2}) {
      need(split(B(8192, 42), 2, width).size() == 4096);
      need(!tryOperation([&] { split(B(8196, 42), 2, width); }));
    }
    ToolRequest req{
        Job{0, 33, 0, 0, 'C', {}, {}}, {B::fromHex("a512")}, "check.bin", {}, 0, 0, false, {}};
    QString report;
    QDir saved(runTool(req, dir.path(), report));
    auto chips = scan(
        {saved.filePath("check_nibble_high.bin"), saved.filePath("check_nibble_low.bin")}, {});
    req.job.op = 34;
    req.data = {chips[0].data, chips[1].data};
    QDir joined(runTool(req, dir.path(), report));
    need(scan({joined.filePath("check_nibble_join.bin")}, {}).first().data ==
         B::fromHex("a512"));
    return 0;
  } catch (const QString &err) {
    qCritical().noquote() << err;
  } catch (...) {
    qCritical() << "Core check failed";
  }
  return 1;
}
