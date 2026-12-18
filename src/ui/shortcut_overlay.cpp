// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// shortcut_overlay.cpp -- implementation of shortcut_overlay.h.

#include "ui/shortcut_overlay.h"

#include "ui/shortcut_list.h"

#include <QKeySequence>
#include <QVBoxLayout>

namespace {
constexpr int kPadding = 18;  // px inside the panel
}  // namespace

ShortcutOverlay::ShortcutOverlay(QWidget *parent)
    : QFrame(parent)
    , m_list(new ShortcutList(0, this))
{
    setObjectName("ShortcutOverlay");
    setAttribute(Qt::WA_TransparentForMouseEvents);  // it is only there while a key is held
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
    column->addWidget(m_list);
    hide();
}

void ShortcutOverlay::showFor(const QMenuBar *menus, const QKeySequence &listKeys)
{
    // Rebuilt each time: menu entries and their shortcuts may have changed.
    m_list->rebuild(menus, listKeys);
    layout()->invalidate();
    adjustSize();
    if (const QWidget *area = parentWidget())
        move((area->width() - width()) / 2, (area->height() - height()) / 2);
    show();
    raise();
}
