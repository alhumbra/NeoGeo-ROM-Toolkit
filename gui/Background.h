// NRT • structural refactor, 2026-12-20. See NOTICE.txt.
#pragma once
#include <QtConcurrent>
#include <QtWidgets>
#include "core/Errors.h"
#include "words.h"
template <class F> bool background(QWidget *w, F f) {
  QProgressDialog p(tr4(msg::kWorking), {}, 0, 0, w);
  p.setCancelButton(nullptr);
  p.setWindowFlag(Qt::WindowCloseButtonHint, false);
  p.setWindowModality(Qt::ApplicationModal);
  p.setMinimumDuration(0);
  QFutureWatcher<bool> watch;
  QEventLoop loop;
  QObject::connect(&watch, &QFutureWatcher<bool>::finished, &loop, &QEventLoop::quit);
  watch.setFuture(QtConcurrent::run([&] { return tryOperation(f); }));
  loop.exec();
  watch.waitForFinished();
  p.close();
  return watch.result();
}
