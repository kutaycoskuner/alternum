// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// title_bar.h -- VS Code-style title bar for the frameless main window: app icon, menus,
// title and the minimize / maximize / close buttons, in one row.
//
// Dragging the bar moves the window and a double-click maximizes it; moving goes through
// the window system (startSystemMove), so snapping to screen edges keeps working.

#pragma once

#include <QPoint>
#include <QWidget>

class QLabel;
class QMenuBar;
class QToolButton;

class TitleBar : public QWidget
{
    Q_OBJECT

public:
    explicit TitleBar(QWidget *window);

    /// The menu bar inside the title bar; the window adds its menus here.
    QMenuBar *menuBar() const { return m_menuBar; }

    void setTitle(const QString &title);
    /// Switches the maximize button between its maximize and restore icon.
    void setMaximized(bool maximized);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    QToolButton *addWindowButton(const char *objectName, const char *icon, const QString &tip);
    void toggleMaximized();

    QMenuBar *m_menuBar = nullptr;
    QLabel *m_title = nullptr;
    QToolButton *m_maximize = nullptr;
    QPoint m_pressPos;
    bool m_pressed = false;
};
