// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// theme.cpp -- implementation of theme.h.

#include "ui/theme.h"

#include <QApplication>
#include <QColor>
#include <QFile>
#include <QIcon>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QStyleHints>

namespace {
constexpr char kStyleSheet[] = ":/styles/dark.qss";
constexpr int kSwatchSize = 32;  // px; drawn large, scaled down sharply
// Qt takes link colours from the palette, not the stylesheet: the accent of dark.qss.
const QColor kLinkColor(0x06, 0xb4, 0xba);
const QColor kIconColor(0xeb, 0xf4, 0xf1);  // the stroke colour of the .svg icons
constexpr qreal kMinDot = 5;   // px of kSwatchSize, the thinnest step
constexpr qreal kMaxDot = 29;  // px of kSwatchSize, the thickest step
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

    // Both sizes in one icon: Qt picks app-small.png for the taskbar and title sizes
    // (the whole drawing is unrecognisable there) and app.png for anything larger.
    QIcon icon;
    icon.addFile(kAppIconSmall);
    icon.addFile(kAppIcon);
    app.setWindowIcon(icon);

    QPalette palette = app.palette();
    palette.setColor(QPalette::Link, kLinkColor);
    palette.setColor(QPalette::LinkVisited, kLinkColor);
    app.setPalette(palette);
}

QIcon colorSwatch(const QColor &color)
{
    QPixmap pixmap(kSwatchSize, kSwatchSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0, 0, 0, 120), 2));  // keeps white visible on white menus
    painter.setBrush(color);
    painter.drawRoundedRect(QRectF(3, 3, kSwatchSize - 6, kSwatchSize - 6), 4, 4);
    return QIcon(pixmap);
}

QIcon sizeDot(int step, int steps)
{
    QPixmap pixmap(kSwatchSize, kSwatchSize);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(kIconColor);
    const qreal radius = (kMinDot + (kMaxDot - kMinDot) * step / (steps - 1)) / 2;
    painter.drawEllipse(QPointF(kSwatchSize / 2.0, kSwatchSize / 2.0), radius, radius);
    return QIcon(pixmap);
}

}  // namespace theme
