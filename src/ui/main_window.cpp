// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-14
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main_window.cpp -- implementation of main_window.h.

#include "ui/main_window.h"

#include "core/image_loader.h"
#include "ui/image_view.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QStatusBar>
#include <QUrl>

namespace {
constexpr QSize kInitialSize{1024, 720};

/// The first local file in a drag, or an empty string (e.g. for a web link).
QString firstLocalFile(const QMimeData *data)
{
    for (const QUrl &url : data->urls()) {
        if (url.isLocalFile())
            return url.toLocalFile();
    }
    return {};
}
}  // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_view(new ImageView(this))
{
    setCentralWidget(m_view);
    setAcceptDrops(true);
    setWindowTitle(tr("alternum"));
    resize(kInitialSize);
    createMenus();
    statusBar()->showMessage(tr("Open an image or drop one here"));
}

void MainWindow::openImage(const QString &path)
{
    const LoadResult result = loadImage(path);
    if (!result.ok()) {
        QMessageBox::warning(this, tr("Cannot open image"),
                             tr("%1\n\n%2").arg(path, result.error));
        return;
    }

    m_currentPath = path;
    m_view->setImage(result.image);
    const QString name = QFileInfo(path).fileName();
    setWindowTitle(tr("%1 - alternum").arg(name));
    statusBar()->showMessage(tr("%1   %2 x %3 px")
                                 .arg(name)
                                 .arg(result.image.width())
                                 .arg(result.image.height()));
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

void MainWindow::createMenus()
{
    QMenu *file = menuBar()->addMenu(tr("&File"));
    file->addAction(tr("&Open..."), QKeySequence::Open, this, &MainWindow::chooseImage);
    file->addSeparator();
    file->addAction(tr("E&xit"), QKeySequence(tr("Ctrl+Q")), this, &QWidget::close);

    QMenu *view = menuBar()->addMenu(tr("&View"));
    view->addAction(tr("Zoom &in"), QKeySequence::ZoomIn, m_view, &ImageView::zoomIn);
    view->addAction(tr("Zoom &out"), QKeySequence::ZoomOut, m_view, &ImageView::zoomOut);
    view->addAction(tr("&Actual size"), QKeySequence(tr("Ctrl+1")), m_view,
                    &ImageView::showActualSize);
    view->addAction(tr("&Fit to window"), QKeySequence(tr("Ctrl+0")), m_view,
                    &ImageView::fitToWindow);
}

void MainWindow::chooseImage()
{
    const QString filter = tr("Images (%1);;All files (*)").arg(supportedImagePatterns().join(' '));
    const QString folder = QFileInfo(m_currentPath).path();
    const QString path = QFileDialog::getOpenFileName(this, tr("Open image"), folder, filter);
    if (!path.isEmpty())
        openImage(path);
}
