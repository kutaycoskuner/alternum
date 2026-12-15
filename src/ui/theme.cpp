// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// theme.cpp -- implementation of theme.h.

#include "ui/theme.h"

#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QStyleHints>

namespace {
constexpr char kStyleSheet[] = ":/styles/dark.qss";
}  // namespace

namespace theme {

void apply(QApplication &app)
{
    // Fusion draws the same on every system, so the stylesheet looks the same everywhere.
    app.setStyle("Fusion");
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // Native parts Qt can't style (e.g. some system dialogs) follow this where the OS allows.
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif

    QFile file(kStyleSheet);
    if (file.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(file.readAll()));
    else
        qWarning("theme: cannot read %s, using the default look", kStyleSheet);

    app.setWindowIcon(QIcon(kAppIcon));
}

}  // namespace theme
