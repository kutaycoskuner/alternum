// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// title_bar.h -- VS Code-style title bar for the frameless main window: app icon, menus,
// title and the minimize / maximize / close buttons, in one row. F2 turns the title into
// a box for editing the file name (editName).
//
// Dragging the bar moves the window and a double-click maximizes it; moving goes through
// the window system (startSystemMove), so snapping to screen edges keeps working.

#pragma once

#include <QPoint>
#include <QWidget>

class QLabel;
class QLineEdit;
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
    /// Replaces the title with a box holding `fileName`, the part before the extension
    /// selected. Enter or clicking elsewhere emits renameRequested, Esc cancels.
    void editName(const QString &fileName);
    /// Switches the maximize button between its maximize and restore icon.
    void setMaximized(bool maximized);

signals:
    /// The user finished editing the name; `newName` differs from the edited one.
    void renameRequested(const QString &newName);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    QToolButton *addWindowButton(const char *objectName, const char *icon, const QString &tip);
    void toggleMaximized();
    /// Hides the name box again; with `save`, emits renameRequested for a changed name.
    void finishNameEdit(bool save);

    QMenuBar *m_menuBar = nullptr;
    QLabel *m_title = nullptr;
    QLineEdit *m_nameEdit = nullptr;  // shown instead of m_title while editing
    QString m_editedName;             // the name the edit started with
    bool m_editing = false;
    QToolButton *m_maximize = nullptr;
    QPoint m_pressPos;
    bool m_pressed = false;
};
