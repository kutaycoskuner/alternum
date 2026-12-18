// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// empty_hint.cpp -- implementation of empty_hint.h.

#include "ui/empty_hint.h"

#include "ui/shortcut_list.h"
#include "ui/theme.h"

#include <QKeySequence>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QVBoxLayout>

namespace {
constexpr int kIconSize = 120;          // px
constexpr qreal kIconOpacity = 0.25;    // a watermark, not a button
constexpr int kMargin = 12;             // px around everything
constexpr int kIconGap = 12;            // px below the icon
constexpr int kListGap = 24;            // px above the list
constexpr int kListColumns = 4;         // fits the window's initial width

/// The app icon at `size` px and `opacity`, for a sharp result on high-DPI screens.
QPixmap fadedIcon(int size, qreal opacity, qreal ratio)
{
    const QPixmap icon = QPixmap(theme::kAppIconLight)
                             .scaled(QSize(size, size) * ratio, Qt::KeepAspectRatio,
                                     Qt::SmoothTransformation);
    QPixmap faded(icon.size());
    faded.fill(Qt::transparent);
    QPainter painter(&faded);
    painter.setOpacity(opacity);
    painter.drawPixmap(0, 0, icon);
    painter.end();
    faded.setDevicePixelRatio(ratio);
    return faded;
}

QLabel *createLine(QWidget *parent)
{
    auto *label = new QLabel(parent);
    label->setObjectName("EmptyHint");
    label->setAlignment(Qt::AlignCenter);
    return label;
}
}  // namespace

EmptyHint::EmptyHint(QWidget *area)
    : QWidget(area)
    , m_icon(new QLabel(this))
    , m_open(createLine(this))
    , m_listHint(createLine(this))
    , m_list(new ShortcutList(kListColumns, this))
{
    setObjectName("EmptyWindow");
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_icon->setPixmap(fadedIcon(kIconSize, kIconOpacity, area->devicePixelRatioF()));
    m_icon->setAlignment(Qt::AlignCenter);
    m_list->hide();

    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(kMargin, kMargin, kMargin, kMargin);
    column->setSpacing(0);
    column->addStretch();
    column->addWidget(m_icon);
    column->addSpacing(kIconGap);
    column->addWidget(m_open);
    column->addWidget(m_listHint);
    column->addSpacing(kListGap);
    column->addWidget(m_list, 0, Qt::AlignHCenter);
    column->addStretch();

    auto *fill = new QVBoxLayout(area);
    fill->setContentsMargins(0, 0, 0, 0);
    fill->addWidget(this);
}

void EmptyHint::setShortcuts(const QMenuBar *menus, const QKeySequence &listKeys)
{
    // NativeText: "Ctrl+O" on Windows and Linux, the Command key symbols on macOS.
    const QString open = QKeySequence(QKeySequence::Open).toString(QKeySequence::NativeText);
    m_open->setText(tr("Open an image with %1, or drop one here").arg(open));
    m_listHint->setText(tr("Hold %1 to see all shortcuts")
                            .arg(listKeys.toString(QKeySequence::NativeText)));
    m_list->rebuild(menus, listKeys);
    chooseContent();
}

void EmptyHint::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    chooseContent();
}

void EmptyHint::chooseContent()
{
    const QSize list = m_list->sizeHint();
    const int height = 2 * kMargin + m_icon->sizeHint().height() + kIconGap
                       + m_open->sizeHint().height() + kListGap + list.height();
    const bool fits = list.width() + 2 * kMargin <= width() && height <= this->height();
    m_list->setVisible(fits);
    m_listHint->setVisible(!fits);
}
