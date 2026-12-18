// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// shortcut_overlay.h -- the panel shown while Ctrl+/ is held: the list of every shortcut
// (ui/shortcut_list), one column per menu.

#pragma once

#include <QFrame>

class QKeySequence;
class QMenuBar;
class ShortcutList;

class ShortcutOverlay : public QFrame
{
    Q_OBJECT

public:
    explicit ShortcutOverlay(QWidget *parent = nullptr);

    /// Fills the panel from `menus` and shows it, centred in the parent. `listKeys` opens
    /// this list; it depends on the keyboard layout and has no menu entry.
    void showFor(const QMenuBar *menus, const QKeySequence &listKeys);

private:
    ShortcutList *m_list;
};
