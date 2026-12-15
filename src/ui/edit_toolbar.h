// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// edit_toolbar.h -- the small toolbar that floats over the image while a drawing or crop
// tool is on. It holds buttons for the window's own menu actions (tools, colours, undo,
// done), so a button and its menu entry are always in the same state.

#pragma once

#include <QFrame>
#include <QList>

class QAction;

class EditToolbar : public QFrame
{
    Q_OBJECT

public:
    explicit EditToolbar(QWidget *parent = nullptr);

    /// One icon button per action; a thin line between the groups.
    void setActionGroups(const QList<QList<QAction *>> &groups);
};
