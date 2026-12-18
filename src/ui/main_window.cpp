// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main_window.cpp -- implementation of main_window.h.
//
// Edits are saved only after asking: as a copy next to the original (<name>-edited.<ext>)
// or over the original. What is saved is what the view shows: drawings, crop, rotation.
//
// The window has no system frame (Qt::FramelessWindowHint). What the frame did is done
// here: a thin margin around the content catches the mouse for resizing
// (startSystemResize), and TitleBar handles moving, the menus and the window buttons.

#include "ui/main_window.h"

#include "core/file_rename.h"
#include "core/folder_images.h"
#include "core/image_edit.h"
#include "core/image_loader.h"
#include "ui/about_dialog.h"
#include "ui/edit_toolbar.h"
#include "ui/empty_hint.h"
#include "ui/keyboard_layout.h"
#include "ui/search_popup.h"
#include "ui/shortcut_overlay.h"
#include "ui/theme.h"
#include "ui/title_bar.h"

#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageWriter>
#include <QInputMethod>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QUrl>
#include <QWindow>

#include <algorithm>

namespace {
constexpr QSize kInitialSize{1024, 720};
constexpr int kResizeMargin = 5;  // px around the content that resize the window
constexpr int kFloatingGap = 8;   // px between the title bar and a floating toolbar
constexpr int kSaveQuality = 95;  // JPEG and WebP quality of saved edits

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
    , m_editToolbar(new EditToolbar(this))
    , m_shortcuts(new ShortcutOverlay(this))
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
    m_emptyHint = new EmptyHint(m_view->viewport());
    // After every other shortcut is set, so a key that is taken can be found.
    updateLayoutShortcuts();
    connect(QGuiApplication::inputMethod(), &QInputMethod::localeChanged, this,
            &MainWindow::updateLayoutShortcuts);
    connect(m_search, &SearchPopup::imageChosen, this, &MainWindow::openImage);
    connect(m_titleBar, &TitleBar::renameRequested, this, &MainWindow::renameCurrent);
    connect(m_view, &ImageView::toolChanged, this, &MainWindow::syncTool);
    connect(m_view, &ImageView::editsChanged, this, &MainWindow::updateEditState);
    // Ctrl+/ is watched for the whole app: the key may go to any focused widget.
    qApp->installEventFilter(this);
}

void MainWindow::openImage(const QString &path)
{
    if (!confirmLeave())
        return;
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
    m_emptyHint->hide();
    if (result.animated)
        m_view->setAnimation(path, result.image);
    else
        m_view->setImage(result.image);
    m_pause->setEnabled(result.animated);
    m_pause->setChecked(false);
    for (QAction *action : m_imageActions)
        action->setEnabled(true);
    // Kept apart from the name, so a rename or a crop can update the title without a reload.
    m_loadedSize = result.image.size();
    m_fileSizeText = locale().formattedDataSize(QFileInfo(path).size(), 1,
                                                QLocale::DataSizeTraditionalFormat);
    m_framesText.clear();
    if (result.animated)
        m_framesText = result.frameCount > 0 ? tr("   %1 frames").arg(result.frameCount)
                                             : tr("   animated");
    updateEditState();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    // Held Ctrl+/ shows the shortcut list: the key at that place in any layout (Ctrl+. on
    // Turkish Q) or the character itself (Ctrl+Shift+7 there, or the number pad).
    const bool press = event->type() == QEvent::KeyPress;
    if ((press || event->type() == QEvent::KeyRelease) && isActiveWindow()) {
        const auto *key = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers mods = key->modifiers();
        const bool slash = key->key() == m_listKey || key->key() == Qt::Key_Slash
                           || (key->key() == Qt::Key_7 && (mods & Qt::ShiftModifier));
        if (press && slash && (mods & Qt::ControlModifier)) {
            if (!key->isAutoRepeat())
                m_shortcuts->showFor(m_titleBar->menuBar(), QKeySequence(Qt::CTRL | m_listKey));
            return true;
        }
        if (!press && m_shortcuts->isVisible() && !key->isAutoRepeat()
            && (slash || key->key() == Qt::Key_Control)) {
            m_shortcuts->hide();
            return slash;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::WindowStateChange) {
        const bool maximized = isMaximized() || isFullScreen();
        m_titleBar->setMaximized(maximized);
        const int margin = maximized ? 0 : kResizeMargin;
        setContentsMargins(margin, margin, margin, margin);
    }
    // A key released in another window never reaches us: don't leave the list open.
    if (event->type() == QEvent::ActivationChange && !isActiveWindow())
        m_shortcuts->hide();
    QMainWindow::changeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!confirmLeave()) {
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    placeFloatingWidgets();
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
    m_save = file->addAction(tr("&Save..."), QKeySequence::Save, this,
                             [this] { saveEdits(false); });
    QAction *rename = file->addAction(tr("&Rename..."), QKeySequence(Qt::Key_F2), this,
                                      &MainWindow::startRename);
    file->addSeparator();
    file->addAction(tr("E&xit"), QKeySequence(tr("Ctrl+Q")), this, &QWidget::close);

    QMenu *edit = bar->addMenu(tr("&Edit"));
    m_undo = edit->addAction(QIcon(theme::kUndoIcon), tr("&Undo"), QKeySequence::Undo, m_view,
                             &ImageView::undo);
    edit->addSeparator();
    m_copyImage = edit->addAction(tr("&Copy image"), QKeySequence::Copy, this,
                                  &MainWindow::copyImage);
    m_copyPath = edit->addAction(tr("Copy file &path"), QKeySequence(tr("Ctrl+Shift+C")), this,
                                 &MainWindow::copyPath);
    edit->addSeparator();
    QAction *search = edit->addAction(tr("&Search images..."), QKeySequence(tr("Ctrl+K")),
                                      this, &MainWindow::openSearch);
    m_imageActions = {rename, m_copyImage, m_copyPath, search};

    QMenu *selection = bar->addMenu(tr("&Selection"));
    QMenu *draw = bar->addMenu(tr("&Draw"));
    createEditActions(selection, draw);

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
    m_rotateLeft = view->addAction(tr("Rotate &left"), m_view, &ImageView::rotateLeft);
    m_rotateRight = view->addAction(tr("Rotate &right"), m_view, &ImageView::rotateRight);
    m_imageActions << m_rotateLeft << m_rotateRight;
    view->addSeparator();
    m_folderActions << view->addAction(tr("&Previous image"), QKeySequence(Qt::Key_Left), this,
                                       [this] { showNeighbour(-1); });
    m_folderActions << view->addAction(tr("&Next image"), QKeySequence(Qt::Key_Right), this,
                                       [this] { showNeighbour(+1); });

    QMenu *help = bar->addMenu(tr("&Help"));
    help->addAction(tr("&About alternum"), QKeySequence::HelpContents, this,
                    [this] { showAbout(false); });
    help->addAction(tr("Check for &updates..."), this, [this] { showAbout(true); });

    for (QAction *action : m_imageActions + m_folderActions + m_editActions)
        action->setEnabled(false);
    m_undo->setEnabled(false);
    m_save->setEnabled(false);
    connect(m_view, &ImageView::previousRequested, this, [this] { showNeighbour(-1); });
    connect(m_view, &ImageView::nextRequested, this, [this] { showNeighbour(+1); });
}

void MainWindow::createEditActions(QMenu *selection, QMenu *draw)
{
    m_tools = new QActionGroup(this);
    m_tools->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
    const auto addTool = [this](QMenu *menu, const char *icon, const QString &text,
                                Qt::Key key, ImageView::Tool tool) {
        QAction *action = menu->addAction(QIcon(icon), text);
        action->setShortcut(QKeySequence(key));
        action->setCheckable(true);
        action->setToolTip(tr("%1 (%2)").arg(text, QKeySequence(key).toString(QKeySequence::NativeText)));
        m_tools->addAction(action);
        // Clicking the checked tool again unchecks it: back to panning.
        connect(action, &QAction::triggered, this, [this, tool](bool checked) {
            m_view->setTool(checked ? tool : ImageView::Tool::View);
        });
        m_editActions << action;
        return action;
    };
    m_crop = addTool(selection, theme::kCropIcon, tr("&Crop"), Qt::Key_C, ImageView::Tool::Crop);
    m_pen = addTool(draw, theme::kPenIcon, tr("&Pen"), Qt::Key_P, ImageView::Tool::Pen);
    m_line = addTool(draw, theme::kLineIcon, tr("&Line"), Qt::Key_L, ImageView::Tool::Line);
    m_rectangle = addTool(draw, theme::kRectangleIcon, tr("&Rectangle"), Qt::Key_U,
                          ImageView::Tool::Rectangle);
    m_text = addTool(draw, theme::kTextIcon, tr("&Text"), Qt::Key_T, ImageView::Tool::Text);
    m_line->setToolTip(tr("Line (L): drag, or click and Ctrl+click to connect two points; "
                          "Shift snaps to 15° steps"));
    m_text->setToolTip(tr("Text (T): click and type, or drag to set the size"));
    draw->addSeparator();

    const auto addSize = [this, draw](const QString &text, const QString &tip, auto newStep) {
        QAction *action = draw->addAction(text);
        action->setToolTip(tip);
        connect(action, &QAction::triggered, m_view,
                [this, newStep] { m_view->setSizeStep(newStep(m_view->sizeStep())); });
        return action;
    };
    // Shortcuts and tooltips of these two: updateLayoutShortcuts().
    m_thinner = addSize(tr("T&hinner"), QString(),
                        [](int step) { return step - 1; });
    m_thinner->setIcon(QIcon(theme::kThinnerIcon));
    m_normalSize = addSize(tr("&Normal thickness"), tr("Thickness; click for normal"),
                           [](int) { return kNormalSizeStep; });
    m_thicker = addSize(tr("Thic&ker"), QString(),
                        [](int step) { return step + 1; });
    m_thicker->setIcon(QIcon(theme::kThickerIcon));
    connect(m_view, &ImageView::sizeStepChanged, this, &MainWindow::updateSizeActions);
    updateSizeActions();
    draw->addSeparator();

    auto *colors = new QActionGroup(this);  // exactly one checked
    QList<QAction *> colorActions;
    for (int i = 0; i < int(theme::kMarkColors.size()); ++i) {
        const QColor color = QColor::fromRgba(theme::kMarkColors[i].argb);
        const QString name = tr(theme::kMarkColors[i].name);
        QAction *action = draw->addAction(theme::colorSwatch(color), name);
        action->setShortcut(QKeySequence(Qt::Key_1 + i));
        action->setToolTip(tr("%1 (%2)").arg(name).arg(i + 1));
        action->setCheckable(true);
        action->setChecked(i == 0);
        colors->addAction(action);
        connect(action, &QAction::triggered, this, [this, color] { m_view->setMarkColor(color); });
        colorActions << action;
    }
    m_editActions << colorActions;

    // Only on the toolbar. It applies a drawn crop frame (like Enter), then leaves the tool;
    // Esc instead drops the frame first.
    auto *done = new QAction(QIcon(theme::kCheckIcon), tr("Done"), this);
    done->setToolTip(tr("Done: apply the crop (Enter), leave the tool"));
    connect(done, &QAction::triggered, m_view, &ImageView::finishTool);

    m_editToolbar->setActionGroups({{m_pen, m_line, m_rectangle, m_text, m_crop},
                                    colorActions, {m_thinner, m_normalSize, m_thicker},
                                    {m_undo, done}});
}

void MainWindow::syncTool(ImageView::Tool tool)
{
    const QList<std::pair<QAction *, ImageView::Tool>> tools = {
        {m_pen, ImageView::Tool::Pen},
        {m_line, ImageView::Tool::Line},
        {m_rectangle, ImageView::Tool::Rectangle},
        {m_text, ImageView::Tool::Text},
        {m_crop, ImageView::Tool::Crop}};
    for (const auto &[action, kind] : tools)
        action->setChecked(kind == tool);
    m_editToolbar->setVisible(tool != ImageView::Tool::View);
    placeFloatingWidgets();
}

void MainWindow::updateSizeActions()
{
    const int step = m_view->sizeStep();
    const bool editable = m_view->canEdit();
    m_normalSize->setIcon(theme::sizeDot(step, int(kSizeSteps.size())));
    m_normalSize->setEnabled(editable);
    m_thinner->setEnabled(editable && step > 0);
    m_thicker->setEnabled(editable && step < int(kSizeSteps.size()) - 1);
}

void MainWindow::updateLayoutShortcuts()
{
    struct Binding
    {
        QAction *action;
        Qt::KeyboardModifiers modifiers;
        Qt::Key key;       // what the active layout has at this position
        Qt::Key fallback;  // when another action uses that key already
    };
    const LayoutKeys keys = layoutKeys();
    const QList<Binding> bindings = {
        {m_thinner, Qt::NoModifier, keys.left, Qt::Key_BracketLeft},
        {m_thicker, Qt::NoModifier, keys.right, Qt::Key_BracketRight},
        {m_rotateLeft, Qt::ControlModifier, keys.left, Qt::Key_BracketLeft},
        {m_rotateRight, Qt::ControlModifier, keys.right, Qt::Key_BracketRight}};
    for (const Binding &binding : bindings)
        binding.action->setShortcut(QKeySequence());  // their old keys don't count as taken

    const QList<QAction *> actions = findChildren<QAction *>();
    for (const Binding &binding : bindings) {
        const QKeySequence wanted(QKeyCombination(binding.modifiers, binding.key));
        const bool taken = std::any_of(actions.begin(), actions.end(), [&](const QAction *action) {
            return action->shortcuts().contains(wanted);
        });
        binding.action->setShortcut(
            taken ? QKeySequence(QKeyCombination(binding.modifiers, binding.fallback)) : wanted);
    }
    m_thinner->setToolTip(tr("Thinner lines, smaller text (%1)")
                              .arg(m_thinner->shortcut().toString(QKeySequence::NativeText)));
    m_thicker->setToolTip(tr("Thicker lines, larger text (%1)")
                              .arg(m_thicker->shortcut().toString(QKeySequence::NativeText)));

    m_listKey = keys.slash;
    m_emptyHint->setShortcuts(m_titleBar->menuBar(), QKeySequence(Qt::CTRL | m_listKey));
}

void MainWindow::updateEditState()
{
    const bool editable = m_view->canEdit();
    for (QAction *action : m_editActions)
        action->setEnabled(editable);
    updateSizeActions();
    // A text being typed can be dropped with Undo, and is placed before saving.
    m_undo->setEnabled(m_view->edits().canUndo() || m_view->isTyping());
    m_save->setEnabled(m_view->edits().isModified() || m_view->isTyping());
    updateTitle();
}

bool MainWindow::confirmLeave()
{
    return saveEdits(true);
}

bool MainWindow::saveEdits(bool offerDiscard)
{
    m_view->commitText();  // a text still being typed counts as an edit
    if (!m_view->edits().isModified())
        return true;
    const QFileInfo info(m_currentPath);
    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Save changes"));
    box.setText(tr("Save the changes to %1?").arg(info.fileName()));
    box.setInformativeText(tr("A copy keeps the original as it is. "
                              "Drawings, crop and rotation are saved as you see them."));
    QPushButton *copy = box.addButton(tr("Save as copy"), QMessageBox::AcceptRole);
    QPushButton *overwrite = box.addButton(tr("Overwrite"), QMessageBox::DestructiveRole);
    QPushButton *discard =
        offerDiscard ? box.addButton(tr("Discard"), QMessageBox::DestructiveRole) : nullptr;
    box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(copy);
    box.exec();

    QAbstractButton *clicked = box.clickedButton();
    if (discard && clicked == discard) {
        m_view->discardEdits();
        return true;
    }
    if (clicked != copy && clicked != overwrite)
        return false;

    // Qt reads more formats than it writes (e.g. GIF): such a copy becomes a PNG.
    const QByteArray format = info.suffix().toLower().toLatin1();
    const bool writable = QImageWriter::supportedImageFormats().contains(format);
    if (clicked == overwrite && !writable) {
        QMessageBox::warning(this, tr("Cannot overwrite"),
                             tr("%1 files can't be written. Save as copy instead; "
                                "the copy becomes a PNG.").arg(info.suffix().toUpper()));
        return false;
    }
    const QString target = clicked == overwrite
                               ? m_currentPath
                               : editedCopyPath(m_currentPath, writable ? info.suffix() : "png");
    if (!writeEdited(target))
        return false;
    // The file holds the edits now; show it as it is on disk (a copy joins the folder list).
    m_view->discardEdits();
    openImage(target);
    return true;
}

bool MainWindow::writeEdited(const QString &target)
{
    QImageWriter writer(target);
    writer.setQuality(kSaveQuality);  // ignored by formats without a quality setting
    if (writer.write(m_view->currentImage()))
        return true;
    QMessageBox::warning(this, tr("Cannot save"),
                         tr("%1\n\n%2").arg(QDir::toNativeSeparators(target), writer.errorString()));
    return false;
}

void MainWindow::placeFloatingWidgets()
{
    if (m_editToolbar->isVisible()) {
        m_editToolbar->adjustSize();
        m_editToolbar->move((width() - m_editToolbar->width()) / 2,
                            m_titleBar->geometry().bottom() + kFloatingGap);
        m_editToolbar->raise();
    }
    if (m_shortcuts->isVisible())
        m_shortcuts->move((width() - m_shortcuts->width()) / 2,
                          (height() - m_shortcuts->height()) / 2);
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
    m_view->commitText();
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
    updateTitle();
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

void MainWindow::updateTitle()
{
    if (m_currentPath.isEmpty()) {
        setTitle(QString());
        return;
    }
    // A crop changes the size; an animation can't be edited, so its size stays as read.
    const QSize size = m_view->canEdit() ? m_view->edits().image().size() : m_loadedSize;
    QString title = tr("%1   %2 x %3   %4")
                        .arg(QFileInfo(m_currentPath).fileName())
                        .arg(size.width())
                        .arg(size.height())
                        .arg(m_fileSizeText)
                    + m_framesText;
    if (m_view->edits().isModified())
        title += tr("   (edited)");
    setTitle(title);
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
