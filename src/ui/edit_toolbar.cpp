// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// edit_toolbar.cpp -- implementation of edit_toolbar.h.

#include "ui/edit_toolbar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QToolButton>

namespace {
constexpr QSize kIconSize{18, 18};
constexpr int kButtonSize = 30;  // px
constexpr int kMargin = 4;       // px inside the frame
}  // namespace

EditToolbar::EditToolbar(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("EditToolbar");
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(kMargin, kMargin, kMargin, kMargin);
    layout->setSpacing(2);
    hide();
}

void EditToolbar::setActionGroups(const QList<QList<QAction *>> &groups)
{
    auto *row = static_cast<QHBoxLayout *>(layout());
    for (qsizetype g = 0; g < groups.size(); ++g) {
        if (g > 0) {
            auto *line = new QFrame(this);
            line->setObjectName("EditToolbarLine");
            line->setFixedSize(1, kButtonSize - 8);
            row->addWidget(line, 0, Qt::AlignVCenter);
        }
        for (QAction *action : groups[g]) {
            auto *button = new QToolButton(this);
            button->setDefaultAction(action);  // icon, tooltip, checked and enabled follow it
            button->setIconSize(kIconSize);
            button->setFixedSize(kButtonSize, kButtonSize);
            button->setFocusPolicy(Qt::NoFocus);  // keys keep going to the image
            button->setCursor(Qt::PointingHandCursor);
            row->addWidget(button);
        }
    }
    adjustSize();
}
