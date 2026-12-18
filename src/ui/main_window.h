// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main_window.h -- frameless application window: title bar with menus, image view,
// open dialog, drag and drop, previous / next image in the folder, renaming the file (F2),
// the drawing and crop tools with their floating toolbar, saving edits (as a copy or over
// the original, always asked), the Ctrl+/ shortcut list, resizing from the window edges,
// and the empty window's content (ui/empty_hint) while no image is open.

#pragma once

#include "ui/image_view.h"

#include <QImage>
#include <QMainWindow>

class EditToolbar;
class EmptyHint;
class SearchPopup;
class ShortcutOverlay;
class QAction;
class QActionGroup;
class TitleBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    /// Shows the image; if it can't be read, reports why and keeps the current one.
    /// Unsaved edits of the current image are asked about first.
    void openImage(const QString &path);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void createMenus();
    /// The Draw menu, Selection > Crop and the toolbar's actions.
    void createEditActions(QMenu *selection, QMenu *draw);
    void chooseImage();
    void copyImage();
    void togglePause();
    void copyPath();
    /// Starts editing the file name in the title bar (F2).
    void startRename();
    /// Renames the current file; on failure says why and keeps the old name.
    void renameCurrent(const QString &newName);
    /// Opens the image `step` places away in the folder (+1 next, -1 previous).
    void showNeighbour(int step);
    /// Opens Help > About; with `checkNow` the update check starts right away.
    void showAbout(bool checkNow);
    /// Opens the Ctrl+K search over the current folder, centred below the title bar.
    void openSearch();

    /// Follows the view's tool: checks its action, shows or hides the toolbar.
    void syncTool(ImageView::Tool tool);
    /// Enables the edit actions for what the view holds now; updates the title.
    void updateEditState();
    /// Asks "save as copy" or "overwrite" (with `offerDiscard` also "discard") and does it.
    /// Returns false when cancelled or when saving failed.
    bool saveEdits(bool offerDiscard);
    /// Whether the current image may be left: no edits, or they were saved or dropped.
    bool confirmLeave();
    /// The thickness dot, and which of thinner / thicker are possible.
    void updateSizeActions();
    /// Puts thickness, rotation and the shortcut list on their keys in the active keyboard
    /// layout (ui/keyboard_layout), and updates the texts that name them.
    void updateLayoutShortcuts();
    /// Writes the edited image to `target`; says why on failure.
    bool writeEdited(const QString &target);
    void placeFloatingWidgets();

    void updateTitle();
    void setTitle(const QString &title);
    /// Window edges under `pos` (window coordinates); none while maximized.
    Qt::Edges edgesAt(const QPoint &pos) const;

    TitleBar *m_titleBar = nullptr;  // owned by the window (menu widget)
    SearchPopup *m_search = nullptr;  // owned by the window; floats over the view
    ImageView *m_view = nullptr;     // owned by the window (central widget)
    EditToolbar *m_editToolbar = nullptr;    // owned by the window; floats over the view
    ShortcutOverlay *m_shortcuts = nullptr;  // owned by the window; shown while Ctrl+/ is held
    EmptyHint *m_emptyHint = nullptr;  // owned by the view; shown until an image opens
    QAction *m_copyImage = nullptr;
    QAction *m_copyPath = nullptr;
    QList<QAction *> m_imageActions;  // enabled once an image is shown
    QList<QAction *> m_folderActions;  // enabled when the folder has other images
    QList<QAction *> m_editActions;    // tools and colours: enabled for still images
    QAction *m_pause = nullptr;        // enabled for animations only
    QActionGroup *m_tools = nullptr;   // the drawing tools and crop: at most one checked
    QAction *m_pen = nullptr;
    QAction *m_line = nullptr;
    QAction *m_rectangle = nullptr;
    QAction *m_text = nullptr;
    QAction *m_crop = nullptr;
    QAction *m_thinner = nullptr;
    QAction *m_normalSize = nullptr;   // its icon, a dot, shows the thickness
    QAction *m_thicker = nullptr;
    Qt::Key m_listKey = Qt::Key_Slash;  // with Ctrl: the shortcut list
    QAction *m_rotateLeft = nullptr;
    QAction *m_rotateRight = nullptr;
    QAction *m_undo = nullptr;
    QAction *m_save = nullptr;
    QString m_currentPath;
    QSize m_loadedSize;          // of the image as read; edits may crop it
    QString m_fileSizeText;      // e.g. "2.4 MB", for the title
    QString m_framesText;        // e.g. "   12 frames" for animations, else empty
    QStringList m_folderImages;  // images in the current image's folder, in order
    // Where previous / next continue from: the last image tried, which differs from
    // m_currentPath when it couldn't be read, so the next step skips it.
    QString m_folderPosition;
};
