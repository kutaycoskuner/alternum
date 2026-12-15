// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main_window.h -- frameless application window: title bar with menus, image view,
// open dialog, drag and drop, previous / next image in the folder, resizing from the
// window edges.

#pragma once

#include <QImage>
#include <QMainWindow>

class ImageView;
class QAction;
class TitleBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    /// Shows the image; if it can't be read, reports why and keeps the current one.
    void openImage(const QString &path);

protected:
    void changeEvent(QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    void createMenus();
    void chooseImage();
    void copyImage();
    void togglePause();
    void copyPath();
    /// Opens the image `step` places away in the folder (+1 next, -1 previous).
    void showNeighbour(int step);
    /// Opens Help > About; with `checkNow` the update check starts right away.
    void showAbout(bool checkNow);
    void setTitle(const QString &title);
    /// Window edges under `pos` (window coordinates); none while maximized.
    Qt::Edges edgesAt(const QPoint &pos) const;

    TitleBar *m_titleBar = nullptr;  // owned by the window (menu widget)
    ImageView *m_view = nullptr;     // owned by the window (central widget)
    QAction *m_copyImage = nullptr;
    QAction *m_copyPath = nullptr;
    QList<QAction *> m_imageActions;  // enabled once an image is shown
    QList<QAction *> m_folderActions;  // enabled when the folder has other images
    QAction *m_pause = nullptr;        // enabled for animations only
    QString m_currentPath;
    QStringList m_folderImages;  // images in the current image's folder, in order
    // Where previous / next continue from: the last image tried, which differs from
    // m_currentPath when it couldn't be read, so the next step skips it.
    QString m_folderPosition;
};
