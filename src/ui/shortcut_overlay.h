// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// shortcut_overlay.h -- the panel shown while Ctrl+/ is held: every menu action that has a
// shortcut, one column per menu, plus the mouse and key actions that have no menu entry.
// Built from the menu bar each time it opens, so it never needs a second list.

#pragma once

#include <QFrame>

class QMenuBar;

class ShortcutOverlay : public QFrame
{
    Q_OBJECT

public:
    explicit ShortcutOverlay(QWidget *parent = nullptr);

    /// Fills the panel from `menus` and shows it, centred in the parent.
    void showFor(const QMenuBar *menus);
};
