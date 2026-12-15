// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// shortcut_overlay.cpp -- implementation of shortcut_overlay.h.

#include "ui/shortcut_overlay.h"

#include <QAction>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QVBoxLayout>

namespace {
constexpr int kPadding = 18;        // px inside the panel
constexpr int kColumnSpacing = 28;  // px between menus

struct ExtraKey
{
    const char *keys;
    const char *action;
};
// Things done with the mouse or keys that have no menu entry.
constexpr ExtraKey kExtraKeys[] = {
    {"Mouse wheel", "Zoom"},
    {"Drag", "Pan, or draw with a tool on"},
    {"Enter", "Apply the crop"},
    {"Esc", "Cancel the crop, leave the tool"},
    {"Ctrl+/", "This list, while held"},
};

/// Menu text without the "&" mnemonics and the "..." of dialog entries.
QString plainText(const QString &text)
{
    QString plain = text;
    plain.remove('&');
    if (plain.endsWith("..."))
        plain.chop(3);
    return plain;
}

/// A titled column of key / action rows; returns the column's layout.
QGridLayout *addColumn(QWidget *parent, QHBoxLayout *row, const QString &title)
{
    auto *column = new QVBoxLayout;
    auto *heading = new QLabel(title, parent);
    heading->setObjectName("ShortcutSection");
    column->addWidget(heading);
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(4);
    column->addLayout(grid);
    column->addStretch();
    row->addLayout(column);
    return grid;
}

void addRow(QWidget *parent, QGridLayout *grid, const QString &keys, const QString &action)
{
    const int line = grid->rowCount();
    auto *keyLabel = new QLabel(keys, parent);
    keyLabel->setObjectName("ShortcutKey");
    grid->addWidget(keyLabel, line, 0, Qt::AlignRight);
    grid->addWidget(new QLabel(action, parent), line, 1);
}
}  // namespace

ShortcutOverlay::ShortcutOverlay(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("ShortcutOverlay");
    setAttribute(Qt::WA_TransparentForMouseEvents);  // it is only there while a key is held
    hide();
}

void ShortcutOverlay::showFor(const QMenuBar *menus)
{
    // Rebuilt each time: menu entries and their shortcuts may have changed.
    qDeleteAll(findChildren<QWidget *>(Qt::FindDirectChildrenOnly));
    delete layout();
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
    row->setSpacing(kColumnSpacing);

    for (const QAction *menuAction : menus->actions()) {
        const QMenu *menu = menuAction->menu();
        if (!menu)
            continue;
        QList<const QAction *> entries;
        for (const QAction *action : menu->actions()) {
            if (!action->shortcut().isEmpty())
                entries.append(action);
        }
        if (entries.isEmpty())
            continue;
        QGridLayout *grid = addColumn(this, row, plainText(menuAction->text()));
        for (const QAction *action : entries)
            addRow(this, grid, action->shortcut().toString(QKeySequence::NativeText),
                   plainText(action->text()));
    }
    QGridLayout *grid = addColumn(this, row, tr("Mouse and keys"));
    for (const ExtraKey &extra : kExtraKeys)
        addRow(this, grid, tr(extra.keys), tr(extra.action));

    adjustSize();
    if (const QWidget *area = parentWidget())
        move((area->width() - width()) / 2, (area->height() - height()) / 2);
    show();
    raise();
}
