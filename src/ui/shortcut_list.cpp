// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// shortcut_list.cpp -- implementation of shortcut_list.h.

#include "ui/shortcut_list.h"

#include <QAction>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QList>
#include <QMenu>
#include <QMenuBar>

#include <algorithm>

namespace {
constexpr int kColumnSpacing = 28;  // px between columns
constexpr int kKeyGap = 12;         // px between a key and its action
constexpr int kRowSpacing = 4;      // px between rows
constexpr int kBlockSpacing = 12;   // px between blocks in one column, plus the row spacing
constexpr int kTitleRows = 2;       // a block's title and gap, counted as rows

struct ExtraKey
{
    const char *keys;
    const char *action;
};
// Things done with the mouse or keys that have no menu entry.
constexpr ExtraKey kExtraKeys[] = {
    {"Mouse wheel", "Zoom"},
    {"Drag", "Pan, or draw with a tool on"},
    {"Shift", "Straight pen or line, in 15-degree steps"},
    {"Ctrl+Click", "Line from the last point (pen, line)"},
    {"Enter", "Apply the crop, place the text"},
    {"Shift+Enter", "New line in a text"},
    {"Esc", "Cancel the crop or text, leave the tool"},
};

struct Row
{
    QString keys;
    QString action;
};
struct Block
{
    QString title;
    QList<Row> rows;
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

QList<Block> readBlocks(const QMenuBar *menus, const QKeySequence &listKeys)
{
    QList<Block> blocks;
    for (const QAction *menuAction : menus->actions()) {
        const QMenu *menu = menuAction->menu();
        if (!menu)
            continue;
        Block block{plainText(menuAction->text()), {}};
        for (const QAction *action : menu->actions()) {
            if (!action->shortcut().isEmpty())
                block.rows.append({action->shortcut().toString(QKeySequence::NativeText),
                                   plainText(action->text())});
        }
        if (!block.rows.isEmpty())
            blocks.append(block);
    }
    Block mouse{ShortcutList::tr("Mouse and keys"), {}};
    for (const ExtraKey &extra : kExtraKeys)
        mouse.rows.append({ShortcutList::tr(extra.keys), ShortcutList::tr(extra.action)});
    mouse.rows.append({listKeys.toString(QKeySequence::NativeText),
                       ShortcutList::tr("This list, while held")});
    blocks.append(mouse);
    return blocks;
}

/// `blocks` in their order, filled into columns of at most `height` rows.
QList<QList<Block>> fillColumns(const QList<Block> &blocks, qsizetype height)
{
    QList<QList<Block>> columns;
    qsizetype used = 0;
    for (const Block &block : blocks) {
        const qsizetype size = block.rows.size() + kTitleRows;
        if (columns.isEmpty() || used + size > height) {
            columns.append(QList<Block>());
            used = 0;
        }
        columns.last().append(block);
        used += size;
    }
    return columns;
}

/// The columns with the lowest height that needs no more than `maxColumns` (0: any number).
QList<QList<Block>> arrange(const QList<Block> &blocks, int maxColumns)
{
    if (maxColumns <= 0)
        return fillColumns(blocks, 0);
    qsizetype height = 0;
    for (const Block &block : blocks)
        height = std::max(height, block.rows.size() + kTitleRows);
    // Ends at the latest when everything fits into one column.
    QList<QList<Block>> columns = fillColumns(blocks, height);
    while (columns.size() > maxColumns)
        columns = fillColumns(blocks, ++height);
    return columns;
}

/// One column, set like film credits: titles at the left edge, and one line down the whole
/// column where the keys end and the actions start. One grid for all blocks keeps that line
/// in the same place.
QGridLayout *createColumn(QWidget *parent, const QList<Block> &blocks)
{
    auto *grid = new QGridLayout;
    // Set here: a layout without its own spacing takes over the one between the columns.
    grid->setHorizontalSpacing(kKeyGap);
    grid->setVerticalSpacing(kRowSpacing);
    grid->setColumnStretch(1, 1);
    int line = 0;
    for (const Block &block : blocks) {
        if (line > 0)
            grid->setRowMinimumHeight(line++, kBlockSpacing);  // an empty row
        auto *title = new QLabel(block.title, parent);
        title->setObjectName("ShortcutSection");
        title->setIndent(0);  // styled labels are indented by a few pixels otherwise
        grid->addWidget(title, line++, 0, 1, 2, Qt::AlignLeft);
        for (const Row &row : block.rows) {
            auto *keys = new QLabel(row.keys, parent);
            keys->setObjectName("ShortcutKey");
            grid->addWidget(keys, line, 0, Qt::AlignRight);
            grid->addWidget(new QLabel(row.action, parent), line++, 1, Qt::AlignLeft);
        }
    }
    grid->setRowStretch(line, 1);  // shorter columns stay at the top
    return grid;
}
}  // namespace

ShortcutList::ShortcutList(int maxColumns, QWidget *parent)
    : QWidget(parent)
    , m_maxColumns(maxColumns)
{
}

void ShortcutList::rebuild(const QMenuBar *menus, const QKeySequence &listKeys)
{
    qDeleteAll(findChildren<QWidget *>(Qt::FindDirectChildrenOnly));
    delete layout();
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(kColumnSpacing);
    for (const QList<Block> &blocks : arrange(readBlocks(menus, listKeys), m_maxColumns))
        row->addLayout(createColumn(this, blocks));
    updateGeometry();  // the parent's layout remembers the size from before
}
