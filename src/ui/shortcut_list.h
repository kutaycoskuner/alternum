// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// shortcut_list.h -- every menu action that has a shortcut, one titled block per menu, plus
// the mouse and key actions that have no menu entry. Read from the menu bar each time, so it
// never needs a second list. Shown by the Ctrl+/ panel (ui/shortcut_overlay) and the empty
// window (ui/empty_hint); their colours come from dark.qss.

#pragma once

#include <QWidget>

class QKeySequence;
class QMenuBar;

class ShortcutList : public QWidget
{
    Q_OBJECT

public:
    /// `maxColumns`: short blocks share a column so that no more are needed; 0 gives every
    /// block its own.
    explicit ShortcutList(int maxColumns, QWidget *parent = nullptr);

    /// Reads `menus` again. `listKeys` opens the Ctrl+/ panel; it depends on the keyboard
    /// layout and has no menu entry.
    void rebuild(const QMenuBar *menus, const QKeySequence &listKeys);

private:
    int m_maxColumns;
};
