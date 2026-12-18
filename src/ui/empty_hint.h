// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// empty_hint.h -- what the window shows while no image is open: the faded app icon, how to
// open an image, and the shortcut list. In a window too small for the list, one line says
// how to open it instead, so nothing is cut off. Clicks and drops pass through.

#pragma once

#include <QWidget>

class QKeySequence;
class QLabel;
class QMenuBar;
class ShortcutList;

class EmptyHint : public QWidget
{
    Q_OBJECT

public:
    /// Fills `area` and follows its size.
    explicit EmptyHint(QWidget *area);

    /// Reads the shortcuts again, e.g. after the keyboard layout changed.
    void setShortcuts(const QMenuBar *menus, const QKeySequence &listKeys);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    /// Shows the list if it fits, else the line about it.
    void chooseContent();

    QLabel *m_icon;
    QLabel *m_open;         // "Open an image with ..."
    QLabel *m_listHint;     // "Hold ... to see all shortcuts"
    ShortcutList *m_list;
};
