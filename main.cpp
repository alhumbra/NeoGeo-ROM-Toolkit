// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.3 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#include "gui/Workbench.h"
#include "cli/Options.h"
#include "tests/Tests.h"

int main(int argc, char **argv) {
  if (argc > 1 && B(argv[1]).startsWith("--verify")) {
    if (!validVerification(QString::fromUtf8(argv[1]), argc))
      return ExitCode::Failed;
    for (int i = 2; i < argc; ++i)
      if (!*argv[i] || B(argv[i]).startsWith("--"))
        return ExitCode::Failed;
  }
  if (argc > 1 && B(argv[1]) == "--test") {
    QCoreApplication t(argc, argv);
    return tests();
  }
  QApplication app(argc, argv);
  QPixmap cartridge(":/credits/nrt.png");
  if (cartridge.isNull())
    return ExitCode::MissingIcon;
  app.setWindowIcon(QIcon(cartridge));
  Recipes recipes;
  if (int status = recipes.loadRecipes(app.applicationDirPath() + "/recipes.json"))
    return status;
  const auto args = app.arguments();
  if (args.value(1).startsWith("--verify") && !validVerification(args[1], args.size()))
    return ExitCode::Failed;
  Workbench ui(app, recipes, cartridge);
  return ui.dispatch();
}
