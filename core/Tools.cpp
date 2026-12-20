// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#include "Tools.h"
#include "Swap.h"

QString runTool(const ToolRequest &request, const QString &dest, QString &report) {
  const auto &[job, data, sourceName, outputName, fill, preset, reverseOrder, rule] = request;
  const int a = job.op, id = job.id;
  QString result;
  if (a == 22 || a == 23) {
    auto out = checkedSwap(data, preset, a == 23, reverseOrder, job.n);
    auto label = preset == presets.size() ? QString("custom") : presets[preset].name();
    auto names = toolNames(job, sourceName, out.size());
    for (auto &name : names)
      name.replace("_bswap_", "_" + label + "_");
    result = saveParts(dest, out, names);
    report = label + "   " + tr4(msg::kRoundTripOK) + "\n" + names.join("\n");
  } else if (a == 31 || a == 32) {
    need(a == 32 || data.size() == 1);
    result = makeDummy(dest, a == 32 ? B() : data.first(), job.n, fill, outputName);
  } else {
    auto out = job.run(data);
    if (a == 4)
      report = keyReport(rule, out.first(), false);
    else if (a == 5) {
      auto actual = m1(out.first(), rule.key, false);
      need(actual == rule.key);
      report = keyReport(rule, actual, true);
      result = saveParts(dest, out, {QString("%1-m1_fixed.m1").arg(id, 3, 10, QChar('0'))});
    } else if (a == 2 || a == 3) {
      auto label = gameId(id) + (a == 2 ? "-s1.s1" : "-c_with_s.bin");
      if (a == 3) {
        Job verify = job;
        verify.op = 2;
        need(verify.run(out).first() == data[1]);
        need(out.first().left(rule.c - rule.s) == data[0].left(rule.c - rule.s));
      }
      result = saveParts(dest, out, {label});
      report = label + "   " + capacityText(out.first().size()) + "   CRC32 " +
               crc(out.first()).toUpper();
    } else
      result = saveParts(dest, out, toolNames(job, sourceName, out.size()));
  }
  return result;
}
