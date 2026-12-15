// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// title_bar.cpp -- implementation of title_bar.h.

#include "ui/title_bar.h"

#include "ui/theme.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QMouseEvent>
#include <QToolButton>
#include <QWindow>

#include <algorithm>

namespace {
constexpr int kHeight = 36;
constexpr QSize kButtonSize{40, 28};  // shorter than the bar, so the hover box has room around it
constexpr QSize kButtonIconSize{16, 16};
constexpr QSize kAppIconSize{18, 18};
constexpr int kLeftMargin = 10;
constexpr int kRightMargin = 4;
constexpr int kNameEditMinWidth = 240;  // px; grows with the name up to the max
constexpr int kNameEditMaxWidth = 520;
constexpr int kNameEditPadding = 40;    // px beyond the text, room to type
}  // namespace

TitleBar::TitleBar(QWidget *window)
    : QWidget(window)
    , m_menuBar(new QMenuBar(this))
    , m_title(new QLabel(this))
    , m_nameEdit(new QLineEdit(this))
{
    setObjectName("TitleBar");
    setAttribute(Qt::WA_StyledBackground);  // lets the stylesheet paint this plain QWidget
    setFixedHeight(kHeight);
    setCursor(Qt::ArrowCursor);             // not the window's resize cursor

    auto *icon = new QLabel(this);
    icon->setPixmap(QIcon(theme::kAppIconLight).pixmap(kAppIconSize, devicePixelRatioF()));
    icon->setAttribute(Qt::WA_TransparentForMouseEvents);

    // Inside the bar on every system, never the macOS global menu.
    m_menuBar->setNativeMenuBar(false);
    // Fixed height + centred: a stretched QMenuBar draws its items at the top edge.
    m_menuBar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);

    m_title->setObjectName("TitleText");
    m_title->setAlignment(Qt::AlignCenter);
    // Clicks fall through to the bar, so the title can be dragged too.
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(kLeftMargin, 0, kRightMargin, 0);
    layout->setSpacing(6);
    layout->addWidget(icon);
    layout->addWidget(m_menuBar, 0, Qt::AlignVCenter);
    layout->addWidget(m_title, 1);
    layout->addWidget(m_nameEdit, 1, Qt::AlignCenter);

    m_nameEdit->setObjectName("NameEdit");
    m_nameEdit->hide();
    m_nameEdit->installEventFilter(this);  // Esc
    // Enter, and focus moving elsewhere (a click on the image), both save, as in Explorer.
    connect(m_nameEdit, &QLineEdit::editingFinished, this, [this] { finishNameEdit(true); });

    QToolButton *minimize = addWindowButton("MinimizeButton", theme::kMinimizeIcon, tr("Minimize"));
    m_maximize = addWindowButton("MaximizeButton", theme::kMaximizeIcon, tr("Maximize"));
    QToolButton *close = addWindowButton("CloseButton", theme::kCloseIcon, tr("Close"));
    connect(minimize, &QToolButton::clicked, window, &QWidget::showMinimized);
    connect(m_maximize, &QToolButton::clicked, this, &TitleBar::toggleMaximized);
    connect(close, &QToolButton::clicked, window, &QWidget::close);
}

void TitleBar::setTitle(const QString &title)
{
    m_title->setText(title);
}

void TitleBar::editName(const QString &fileName)
{
    m_editedName = fileName;
    m_editing = true;
    m_nameEdit->setText(fileName);
    const int textWidth = m_nameEdit->fontMetrics().horizontalAdvance(fileName);
    m_nameEdit->setFixedWidth(
        std::clamp(textWidth + kNameEditPadding, kNameEditMinWidth, kNameEditMaxWidth));
    m_title->hide();
    m_nameEdit->show();
    m_nameEdit->setFocus();
    // Only the name, so typing keeps the extension; a name like ".hidden" is all name.
    const qsizetype dot = fileName.lastIndexOf('.');
    m_nameEdit->setSelection(0, dot > 0 ? dot : fileName.size());
}

void TitleBar::finishNameEdit(bool save)
{
    // Hiding the box moves the focus away, which finishes the edit a second time.
    if (!m_editing)
        return;
    m_editing = false;
    const QString newName = m_nameEdit->text();
    m_nameEdit->hide();
    m_title->show();
    if (save && newName != m_editedName)
        emit renameRequested(newName);
}

bool TitleBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_nameEdit && event->type() == QEvent::KeyPress
        && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        finishNameEdit(false);
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void TitleBar::setMaximized(bool maximized)
{
    m_maximize->setIcon(QIcon(maximized ? theme::kRestoreIcon : theme::kMaximizeIcon));
    m_maximize->setToolTip(maximized ? tr("Restore") : tr("Maximize"));
}

void TitleBar::mousePressEvent(QMouseEvent *event)
{
    m_pressed = event->button() == Qt::LeftButton;
    m_pressPos = event->position().toPoint();
    QWidget::mousePressEvent(event);
}

void TitleBar::mouseMoveEvent(QMouseEvent *event)
{
    // Started on a real drag, not on the press: on Windows the system move would swallow
    // the second click of a double-click.
    const int distance = (event->position().toPoint() - m_pressPos).manhattanLength();
    if (m_pressed && (event->buttons() & Qt::LeftButton)
        && distance >= QApplication::startDragDistance()) {
        m_pressed = false;
        if (QWindow *handle = window()->windowHandle())
            handle->startSystemMove();
    }
    QWidget::mouseMoveEvent(event);
}

void TitleBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        toggleMaximized();
    QWidget::mouseDoubleClickEvent(event);
}

QToolButton *TitleBar::addWindowButton(const char *objectName, const char *icon, const QString &tip)
{
    auto *button = new QToolButton(this);
    button->setObjectName(objectName);
    button->setIcon(QIcon(icon));
    button->setIconSize(kButtonIconSize);
    button->setFixedSize(kButtonSize);
    button->setToolTip(tip);
    button->setFocusPolicy(Qt::NoFocus);
    static_cast<QBoxLayout *>(layout())->addWidget(button, 0, Qt::AlignVCenter);
    return button;
}

void TitleBar::toggleMaximized()
{
    if (window()->isMaximized())
        window()->showNormal();
    else
        window()->showMaximized();
}
