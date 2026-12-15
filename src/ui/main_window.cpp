// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main_window.cpp -- implementation of main_window.h.
//
// The window has no system frame (Qt::FramelessWindowHint). What the frame did is done
// here: a thin margin around the content catches the mouse for resizing
// (startSystemResize), and TitleBar handles moving, the menus and the window buttons.

#include "ui/main_window.h"

#include "core/file_rename.h"
#include "core/folder_images.h"
#include "core/image_loader.h"
#include "ui/about_dialog.h"
#include "ui/image_view.h"
#include "ui/search_popup.h"
#include "ui/title_bar.h"

#include <QClipboard>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QUrl>
#include <QWindow>

#include <algorithm>

namespace {
constexpr QSize kInitialSize{1024, 720};
constexpr int kResizeMargin = 5;  // px around the content that resize the window

/// The first local file in a drag, or an empty string (e.g. for a web link).
QString firstLocalFile(const QMimeData *data)
{
    for (const QUrl &url : data->urls()) {
        if (url.isLocalFile())
            return url.toLocalFile();
    }
    return {};
}

Qt::CursorShape cursorFor(Qt::Edges edges)
{
    if (edges == (Qt::LeftEdge | Qt::TopEdge) || edges == (Qt::RightEdge | Qt::BottomEdge))
        return Qt::SizeFDiagCursor;
    if (edges == (Qt::RightEdge | Qt::TopEdge) || edges == (Qt::LeftEdge | Qt::BottomEdge))
        return Qt::SizeBDiagCursor;
    if (edges & (Qt::LeftEdge | Qt::RightEdge))
        return Qt::SizeHorCursor;
    if (edges & (Qt::TopEdge | Qt::BottomEdge))
        return Qt::SizeVerCursor;
    return Qt::ArrowCursor;
}
}  // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_titleBar(new TitleBar(this))
    , m_view(new ImageView(this))
    , m_search(new SearchPopup(this))
{
    // The min/max hints keep taskbar minimize and Windows' snap shortcuts working.
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowMinMaxButtonsHint
                   | Qt::WindowSystemMenuHint);
    setMenuWidget(m_titleBar);
    setCentralWidget(m_view);
    m_view->setCursor(Qt::ArrowCursor);  // children would inherit the resize cursor
    setContentsMargins(kResizeMargin, kResizeMargin, kResizeMargin, kResizeMargin);
    setMouseTracking(true);              // cursor changes over the margin without a click
    setAcceptDrops(true);
    resize(kInitialSize);
    createMenus();
    setTitle(QString());
    connect(m_search, &SearchPopup::imageChosen, this, &MainWindow::openImage);
    connect(m_titleBar, &TitleBar::renameRequested, this, &MainWindow::renameCurrent);
}

void MainWindow::openImage(const QString &path)
{
    // Re-read the folder only when it changes, so stepping through it stays fast.
    m_folderPosition = path;
    if (neighbourImage(m_folderImages, path, 0).isEmpty())
        m_folderImages = imagesInFolder(path);
    const bool hasNeighbours = m_folderImages.size() > 1;
    m_view->setNavigationEnabled(hasNeighbours);
    for (QAction *action : m_folderActions)
        action->setEnabled(hasNeighbours);

    const LoadResult result = loadImage(path);
    if (!result.ok()) {
        QMessageBox::warning(this, tr("Cannot open image"),
                             tr("%1\n\n%2").arg(path, result.error));
        return;
    }

    m_currentPath = path;
    if (result.animated)
        m_view->setAnimation(path, result.image);
    else
        m_view->setImage(result.image);
    m_pause->setEnabled(result.animated);
    m_pause->setChecked(false);
    for (QAction *action : m_imageActions)
        action->setEnabled(true);
    // Kept apart from the name, so a rename can update the title without a reload.
    const QFileInfo file(path);
    m_titleInfo = tr("   %1 x %2   %3")
                      .arg(result.image.width())
                      .arg(result.image.height())
                      .arg(locale().formattedDataSize(file.size(), 1,
                                                      QLocale::DataSizeTraditionalFormat));
    if (result.animated)
        m_titleInfo += result.frameCount > 0 ? tr("   %1 frames").arg(result.frameCount)
                                             : tr("   animated");
    setTitle(file.fileName() + m_titleInfo);
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) {
        const bool maximized = isMaximized() || isFullScreen();
        m_titleBar->setMaximized(maximized);
        const int margin = maximized ? 0 : kResizeMargin;
        setContentsMargins(margin, margin, margin, margin);
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (!firstLocalFile(event->mimeData()).isEmpty())
        event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QString path = firstLocalFile(event->mimeData());
    if (path.isEmpty())
        return;
    event->acceptProposedAction();
    openImage(path);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() == Qt::NoButton)
        setCursor(cursorFor(edgesAt(event->position().toPoint())));
    QMainWindow::mouseMoveEvent(event);
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    const Qt::Edges edges = edgesAt(event->position().toPoint());
    if (event->button() == Qt::LeftButton && edges && windowHandle()) {
        windowHandle()->startSystemResize(edges);
        return;
    }
    QMainWindow::mousePressEvent(event);
}

void MainWindow::createMenus()
{
    QMenuBar *bar = m_titleBar->menuBar();

    QMenu *file = bar->addMenu(tr("&File"));
    file->addAction(tr("&Open..."), QKeySequence::Open, this, &MainWindow::chooseImage);
    QAction *rename = file->addAction(tr("&Rename..."), QKeySequence(Qt::Key_F2), this,
                                      &MainWindow::startRename);
    file->addSeparator();
    file->addAction(tr("E&xit"), QKeySequence(tr("Ctrl+Q")), this, &QWidget::close);

    QMenu *edit = bar->addMenu(tr("&Edit"));
    m_copyImage = edit->addAction(tr("&Copy image"), QKeySequence::Copy, this,
                                  &MainWindow::copyImage);
    m_copyPath = edit->addAction(tr("Copy file &path"), QKeySequence(tr("Ctrl+Shift+C")), this,
                                 &MainWindow::copyPath);
    edit->addSeparator();
    QAction *search = edit->addAction(tr("&Search images..."), QKeySequence(tr("Ctrl+K")),
                                      this, &MainWindow::openSearch);
    m_imageActions = {rename, m_copyImage, m_copyPath, search};

    QMenu *selection = bar->addMenu(tr("&Selection"));
    selection->addAction(tr("No selection tools yet"))->setEnabled(false);

    QMenu *view = bar->addMenu(tr("&View"));
    view->addAction(tr("Zoom &in"), QKeySequence::ZoomIn, m_view, &ImageView::zoomIn);
    view->addAction(tr("Zoom &out"), QKeySequence::ZoomOut, m_view, &ImageView::zoomOut);
    view->addAction(tr("&Actual size"), QKeySequence(tr("Ctrl+1")), m_view,
                    &ImageView::showActualSize);
    view->addAction(tr("&Fit to window"), QKeySequence(tr("Ctrl+0")), m_view,
                    &ImageView::fitToWindow);
    m_pause = view->addAction(tr("&Pause animation"), QKeySequence(Qt::Key_Space), this,
                              &MainWindow::togglePause);
    m_pause->setCheckable(true);
    m_pause->setEnabled(false);
    view->addSeparator();
    m_imageActions << view->addAction(tr("Rotate &left"), QKeySequence(tr("Ctrl+[")), m_view,
                                      &ImageView::rotateLeft);
    m_imageActions << view->addAction(tr("Rotate &right"), QKeySequence(tr("Ctrl+]")), m_view,
                                      &ImageView::rotateRight);
    view->addSeparator();
    m_folderActions << view->addAction(tr("&Previous image"), QKeySequence(Qt::Key_Left), this,
                                       [this] { showNeighbour(-1); });
    m_folderActions << view->addAction(tr("&Next image"), QKeySequence(Qt::Key_Right), this,
                                       [this] { showNeighbour(+1); });

    QMenu *help = bar->addMenu(tr("&Help"));
    help->addAction(tr("&About alternum"), QKeySequence::HelpContents, this,
                    [this] { showAbout(false); });
    help->addAction(tr("Check for &updates..."), this, [this] { showAbout(true); });

    for (QAction *action : m_imageActions + m_folderActions)
        action->setEnabled(false);
    connect(m_view, &ImageView::previousRequested, this, [this] { showNeighbour(-1); });
    connect(m_view, &ImageView::nextRequested, this, [this] { showNeighbour(+1); });
}

void MainWindow::chooseImage()
{
    const QString filter = tr("Images (%1);;All files (*)").arg(supportedImagePatterns().join(' '));
    const QString folder = QFileInfo(m_currentPath).path();
    const QString path = QFileDialog::getOpenFileName(this, tr("Open image"), folder, filter);
    if (!path.isEmpty())
        openImage(path);
}

void MainWindow::copyImage()
{
    QGuiApplication::clipboard()->setImage(m_view->currentImage());
}

void MainWindow::togglePause()
{
    m_pause->setChecked(m_view->togglePause());
}

void MainWindow::copyPath()
{
    QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(m_currentPath));
}

void MainWindow::startRename()
{
    m_titleBar->editName(QFileInfo(m_currentPath).fileName());
}

void MainWindow::renameCurrent(const QString &newName)
{
    const RenameResult result = renameFile(m_currentPath, newName);
    if (!result.ok()) {
        QMessageBox::warning(this, tr("Cannot rename"),
                             tr("%1\n\n%2").arg(QFileInfo(m_currentPath).fileName(), result.error));
        return;
    }
    // The image stays as shown (zoom, rotation); the folder is re-read, since the new
    // name can move the file to another place in the order.
    m_currentPath = result.newPath;
    m_folderPosition = result.newPath;
    m_folderImages = imagesInFolder(result.newPath);
    setTitle(QFileInfo(result.newPath).fileName() + m_titleInfo);
}

void MainWindow::showNeighbour(int step)
{
    const QString path = neighbourImage(m_folderImages, m_folderPosition, step);
    if (!path.isEmpty())
        openImage(path);
}

void MainWindow::openSearch()
{
    constexpr int kMaxWidth = 560;
    constexpr int kSideGap = 20;
    constexpr int kTopGap = 8;
    const int width = std::min(kMaxWidth, this->width() - 2 * kSideGap);
    m_search->setFixedWidth(width);
    m_search->open(m_folderImages);
    m_search->move((this->width() - width) / 2, m_titleBar->geometry().bottom() + kTopGap);
}

void MainWindow::showAbout(bool checkNow)
{
    AboutDialog dialog(this);
    if (checkNow)
        dialog.checkForUpdates();
    dialog.exec();
}

void MainWindow::setTitle(const QString &title)
{
    // The taskbar shows the window title; the title bar shows the same text.
    m_titleBar->setTitle(title);
    setWindowTitle(title.isEmpty() ? tr("alternum") : tr("%1 - alternum").arg(title));
}

Qt::Edges MainWindow::edgesAt(const QPoint &pos) const
{
    Qt::Edges edges;
    if (isMaximized() || isFullScreen())
        return edges;
    if (pos.x() < kResizeMargin)
        edges |= Qt::LeftEdge;
    if (pos.x() >= width() - kResizeMargin)
        edges |= Qt::RightEdge;
    if (pos.y() < kResizeMargin)
        edges |= Qt::TopEdge;
    if (pos.y() >= height() - kResizeMargin)
        edges |= Qt::BottomEdge;
    return edges;
}
