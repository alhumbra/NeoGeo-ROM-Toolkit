// NRT 0.7.4, 2026-12-20. Input validation and output safety review.
// NRT 0.7.4 Alpha, 2026-12-16. Added or adapted for the Qt GUI. See NOTICE.txt.
#pragma once
#include "identity.h"
inline QString creditsHtml() {
  auto link = [](QString url, QString label) {
    return "<a style='color:#159e8b' href='" + url + "'>" + label + "</a>";
  };
  QString html =
      "<img src=\"qrc:/credits/nrt.png\" width=\"106\" height=\"74\" "
      "style=\"float:right\"><h2>NeoGeo ROM Toolkit &nbsp; 0.7.4 Alpha</h2>";
  html += "<h3>" +
          tr4("Original encryption and decryption "
              "engine|暗号化・復号エンジン原作者|加解密引擎原作者|"
              "加解密引擎原作者") +
          "</h3>";
  html += "<p><b>Neo-CMC v3.3 &nbsp; — &nbsp; ScrapA (scrap_a)</b><br>" +
          link("http://blog.livedoor.jp/scrap_a/archives/37910430.html",
               "発明の友 • Neo-CMC") +
          " &nbsp; " + link("https://github.com/scrap-a", "GitHub • scrap-a") +
          "</p>";
  html += "<h3>" +
          tr4("NRT interface and extensions|NRTのGUI・拡張機能|NRT "
              "界面与扩展|NRT 介面與擴充") +
          "</h3><p>alhumbra &nbsp; " +
          link("https://milkchoco.info/", "milkchoco.info") + "</p>";
  html +=
      "<h3>" + tr4("Acknowledgements|謝辞・参考資料|致谢与参考|致謝與參考") +
      "</h3><p><a href='nrt:gift'><b>しげるさん (Shigeshigeru)</b></a><br>" +
      link("https://github.com/Shigeshigeru/Neo_cmc_xordata.py",
           tr4("ACANEOGEO M1 fix|アケアカネオジオ M1修正|ACANEOGEO "
               "M1修复|ACANEOGEO M1修復")) +
      " · " +
      link("https://github.com/Shigeshigeru/MAKE-CROM-MVS-to-JAMMA",
           tr4("MVS / JAMMA layout|MVS・JAMMA変換資料|MVS / JAMMA 转换|MVS / "
               "JAMMA 轉換")) +
      " · " +
      link("https://note.com/shigeshigeru/n/n6fa35443b5df", "M1 (note)") +
      " · " +
      link("https://note.com/shigeshigeru/n/ne3dc6926a236", "PCB BIOS (note)") +
      "</p>";
  html +=
      "<p>IQ_132 / FBNeo &nbsp; — &nbsp; CMC M1 XOR</p><p>ROM database "
      "&nbsp; " +
      link("https://github.com/mamedev/mame/tree/master/src/mame/snk", "MAME") +
      " · " +
      link("https://github.com/finalburnneo/FBNeo/tree/master/src/burn/drv/"
           "neogeo",
           "FBNeo") +
      " · " + link("https://winkawaks.org/roms/neogeo/index.htm", "WinKawaks") +
      "</p>";
  html += "<p>BSwap · ScrapA &nbsp; / &nbsp; " +
          link("https://milkchoco.info/archives/14455#toc_id_1",
               "MAME presets · alhumbra") +
          "</p>";
  return html + "<p>GPL v2 · BSD notices &nbsp; | &nbsp; Qt " +
         QString::fromLatin1(qVersion()) + " · " +
         QSysInfo::productType().toHtmlEscaped() + " / " +
         QSysInfo::buildCpuArchitecture().toHtmlEscaped() + "</p>";
}
inline void buildCredits(QTabWidget &pages) {
  auto view = new QTextBrowser;
  view->setOpenLinks(false);
  QObject::connect(
      view, &QTextBrowser::anchorClicked, view, [view](const QUrl &url) {
        if (url.toString() == "nrt:gift") {
          QDialog popup(view);
          popup.setWindowTitle("しげるさん");
          QVBoxLayout layout(&popup);
          QLabel image;
          int size =
              qMin(640, qMin(view->screen()->availableGeometry().height(),
                             view->screen()->availableGeometry().width()) *
                            3 / 4);
          image.setPixmap(QPixmap(":/about/egg.png")
                              .scaled(size, size, Qt::KeepAspectRatio,
                                      Qt::SmoothTransformation));
          layout.addWidget(&image);
          popup.exec();
        } else if (url.scheme() == "https" || url.scheme() == "http")
          QDesktopServices::openUrl(url);
      });
  view->document()->setDocumentMargin(16);
  view->setHtml(creditsHtml().replace(
      "#159e8b", pages.palette().color(QPalette::Window).lightness() < 128
                     ? "#68e0c6"
                     : "#09695f"));
  pages.addTab(view, tr4("Credits|クレジット|制作人员|製作人員"));
  for (QString name : QStringList{"engine/README.txt", "COPYING", "BSD.txt"}) {
    QFile f(":/credits/" + name);
    auto text = new QPlainTextEdit;
    text->setReadOnly(true);
    if (f.open(QIODevice::ReadOnly))
      text->setPlainText(QString::fromUtf8(f.readAll()));
    pages.addTab(text, name.startsWith("engine") ? "Neo-CMC README"
                       : name == "COPYING"       ? "GPL v2"
                                                 : "BSD");
  }
}
inline void showCredits(QWidget *parent) {
  QDialog dlg(parent);
  dlg.setPalette(parent->palette());
  dlg.setWindowTitle(tr4("About NRT|NRTについて|关于 NRT|關於 NRT"));
  auto layout = new QVBoxLayout(&dlg);
  QTabWidget pages;
  buildCredits(pages);
  layout->addWidget(&pages);
  dlg.resize(640, 555);
  dlg.exec();
}
inline void fileDetails(QWidget *parent, const Item &x, const QJsonObject &db) {
  QDialog dlg(parent);
  dlg.setPalette(parent->palette());
  dlg.setWindowTitle(tr4("File details|ファイル詳細|文件详情|檔案詳細資料"));
  auto form = new QFormLayout(&dlg);
  auto row = [&](QString name, QString value, bool copy = false) {
    auto line = new QLineEdit(value);
    line->setReadOnly(true);
    line->setCursorPosition(0);
    auto box = new QHBoxLayout;
    box->addWidget(line);
    if (copy) {
      auto button = new QPushButton(tr4("Copy|コピー|复制|複製"));
      QObject::connect(button, &QPushButton::clicked,
                       [value] { QApplication::clipboard()->setText(value); });
      box->addWidget(button);
    }
    form->addRow(name, box);
  };
  row(tr4("File|ファイル|文件|檔案"), x.name);
  row("Bytes", QString::number(x.data.size()));
  auto d = describe(x, db);
  row(tr4("Title|タイトル|游戏|遊戲"), d.title.isEmpty() ? "—" : d.title);
  row(tr4("Identification|照合結果|识别|識別"),
      d.match + "   " + d.chip + "   " + d.state);
  row("CMC", d.method.isEmpty() ? "—" : d.method);
  for (auto name : d.canonical.split('\n', Qt::SkipEmptyParts))
    row("Set / ROM", name, true);
  row(tr4("Database|登録情報|数据库|資料庫"),
      d.sources.isEmpty() ? "—" : d.sources);
  row("CRC32", x.crc32, true);
  row("SHA-1", x.sha1, true);
  row("MD5",
      QString::fromLatin1(
          QCryptographicHash::hash(x.data, QCryptographicHash::Md5).toHex()),
      true);
  dlg.resize(560, dlg.sizeHint().height());
  dlg.exec();
}
class InputTable : public QTableWidget {
public:
  using QTableWidget::QTableWidget;
  std::function<void(int)> moveRows;
  void startDrag(Qt::DropActions) override {
    if (!dragEnabled())
      return;
    QDrag drag(this);
    auto mime = new QMimeData;
    mime->setData("application/x-nrt-row", "1");
    drag.setMimeData(mime);
    drag.exec(Qt::MoveAction);
  }
  void dragEnterEvent(QDragEnterEvent *e) override {
    if (e->source() == this && dragEnabled())
      e->acceptProposedAction();
    else
      e->ignore();
  }
  void dragMoveEvent(QDragMoveEvent *e) override {
    if (e->source() == this && dragEnabled()) {
      e->acceptProposedAction();
      auto y = e->position().toPoint().y();
      if (y < 15)
        verticalScrollBar()->triggerAction(
            QAbstractSlider::SliderSingleStepSub);
      if (y > viewport()->height() - 15)
        verticalScrollBar()->triggerAction(
            QAbstractSlider::SliderSingleStepAdd);
    } else
      e->ignore();
  }
  void dropEvent(QDropEvent *e) override {
    if (e->source() != this || !dragEnabled()) {
      e->ignore();
      return;
    }
    int y = e->position().toPoint().y(), at = rowAt(y);
    if (at < 0)
      at = rowCount();
    else if (y > rowViewportPosition(at) + rowHeight(at) / 2)
      ++at;
    moveRows(at);
    e->acceptProposedAction();
  }
};
