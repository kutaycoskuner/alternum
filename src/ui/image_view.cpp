// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.cpp -- implementation of image_view.h.

#include "ui/image_view.h"

#include "ui/theme.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QCursor>
#include <QFile>
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPen>
#include <QIcon>
#include <QImage>
#include <QMovie>
#include <QPixmap>
#include <QTextCursor>
#include <QTextDocument>
#include <QToolButton>
#include <QTransform>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {
constexpr qreal kZoomStep = 1.25;
constexpr qreal kMinZoom = 0.02;
constexpr qreal kMaxZoom = 40.0;
constexpr int kNavButtonSize = 56;
constexpr QSize kNavIconSize{32, 32};
constexpr int kNavMargin = 14;      // px between an arrow and the view's edge
constexpr qreal kNavZone = 0.25;    // share of the width at each side that shows its arrow
constexpr qreal kMinPointStep = 0.5;  // image px a pen point must move to be recorded
const QColor kCropShade(0, 0, 0, 150);   // over what a crop cuts off
const QColor kCropFrame(6, 180, 186);    // the accent colour
constexpr qreal kCropFrameWidth = 1.5;   // screen px, whatever the zoom
constexpr qreal kMinTextSize = 8;        // image px, the smallest size a drag can set
constexpr qreal kCaretShare = 14;        // the text size divided by this is the caret width
constexpr char kTextSample[] = "Abc";    // shown while a drag sets the text size

/// The modifier that `key` itself stands for. A key event's modifiers() may not include it.
Qt::KeyboardModifier modifierOf(int key)
{
    if (key == Qt::Key_Control)
        return Qt::ControlModifier;
    return key == Qt::Key_Shift ? Qt::ShiftModifier : Qt::NoModifier;
}

/// Whether `key` belongs to the text being typed, not to a menu shortcut (P, 1-5, arrows).
bool isTypingKey(const QKeyEvent *key)
{
    switch (key->key()) {
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_Home:
    case Qt::Key_End:
    case Qt::Key_Backspace:
    case Qt::Key_Delete:
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Escape:
        return true;
    default:
        break;
    }
    for (const auto standard : {QKeySequence::Undo, QKeySequence::Redo, QKeySequence::Copy,
                                QKeySequence::Cut, QKeySequence::Paste, QKeySequence::SelectAll}) {
        if (key->matches(standard))
            return true;
    }
    // Windows reports AltGr as Ctrl+Alt; one of them alone is a shortcut or a menu key.
    const bool ctrl = key->modifiers().testFlag(Qt::ControlModifier);
    const bool alt = key->modifiers().testFlag(Qt::AltModifier);
    return ctrl == alt && !key->text().isEmpty() && key->text().at(0).isPrint();
}
}  // namespace

ImageView::ImageView(QWidget *parent)
    : QGraphicsView(parent)
    , m_item(m_scene.addPixmap(QPixmap()))
{
    setScene(&m_scene);
    m_item->setTransformationMode(Qt::SmoothTransformation);
    setDragMode(QGraphicsView::ScrollHandDrag);
    viewport()->setMouseTracking(true);  // the arrows follow the mouse without a click
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setFrameShape(QFrame::NoFrame);

    // QGraphicsView would swallow dropped files; the main window handles them.
    setAcceptDrops(false);
    viewport()->setAcceptDrops(false);
    // The text being typed would offer a menu whose Paste keeps fonts and colours.
    viewport()->setContextMenuPolicy(Qt::PreventContextMenu);
    m_scene.setStickyFocus(true);  // a right click must not take the keys from that text

    // Created after the viewport, so they are drawn on top of the image.
    m_previous = addNavButton(theme::kChevronLeftIcon, tr("Previous image"));
    m_next = addNavButton(theme::kChevronRightIcon, tr("Next image"));
    connect(m_previous, &QToolButton::clicked, this, &ImageView::previousRequested);
    connect(m_next, &QToolButton::clicked, this, &ImageView::nextRequested);

    // What lies outside the image isn't saved, so it isn't shown either.
    m_markLayer = new QGraphicsRectItem(m_item);
    m_markLayer->setPen(Qt::NoPen);
    m_markLayer->setFlag(QGraphicsItem::ItemClipsChildrenToShape);

    // Drawn above the image, hidden until a tool uses them.
    m_cropShade = new QGraphicsPathItem(m_item);
    m_cropShade->setPen(Qt::NoPen);
    m_cropShade->setBrush(kCropShade);
    m_cropShade->hide();
    m_preview = new QGraphicsPathItem(m_item);
    m_preview->hide();
    m_markColor = QColor::fromRgba(theme::kMarkColors.front().argb);

    setFitMode(true);
}

void ImageView::setImage(const QImage &image)
{
    stopAnimation();
    closeTextItem();  // belongs to the image before
    setTool(Tool::View);
    m_edits.reset(image);
    refreshMarks();
    m_item->setPixmap(QPixmap::fromImage(image));
    m_markLayer->setRect(m_item->boundingRect());
    m_item->setTransformOriginPoint(m_item->boundingRect().center());
    m_rotation = 0;
    m_item->setRotation(0);
    m_scene.setSceneRect(m_item->sceneBoundingRect());
    fitToWindow();
}

void ImageView::setAnimation(const QString &path, const QImage &firstFrame)
{
    setImage(firstFrame);
    // Played from a copy in memory: a QMovie on the path keeps the file open, and Windows
    // then refuses to rename, move or delete it while it is shown.
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;  // the first frame stays shown
    auto *buffer = new QBuffer;
    buffer->setData(file.readAll());
    buffer->open(QIODevice::ReadOnly);
    m_movie = new QMovie(buffer, QByteArray(), this);
    buffer->setParent(m_movie);  // deleted with the movie
    // Each frame replaces the pixmap; zoom, fit and rotation stay as they are.
    connect(m_movie, &QMovie::frameChanged, this,
            [this] { m_item->setPixmap(m_movie->currentPixmap()); });
    m_movie->start();
}

bool ImageView::togglePause()
{
    if (!m_movie)
        return false;
    const bool pause = m_movie->state() == QMovie::Running;
    m_movie->setPaused(pause);
    return pause;
}

QImage ImageView::currentImage() const
{
    return m_movie ? m_movie->currentImage() : m_edits.result(m_rotation);
}

void ImageView::setNavigationEnabled(bool enabled)
{
    m_navigationEnabled = enabled;
    updateNavButtons(viewport()->mapFromGlobal(QCursor::pos()));
}

void ImageView::zoomIn()
{
    setZoom(transform().m11() * kZoomStep);
}

void ImageView::zoomOut()
{
    setZoom(transform().m11() / kZoomStep);
}

void ImageView::showActualSize()
{
    setZoom(1.0);
}

void ImageView::fitToWindow()
{
    setFitMode(true);
    applyFit();
}

void ImageView::rotateLeft()
{
    rotate(-90);
}

void ImageView::rotateRight()
{
    rotate(90);
}

bool ImageView::canEdit() const
{
    return !m_movie && !m_item->pixmap().isNull();
}

void ImageView::setTool(Tool tool)
{
    if (tool != Tool::View && !canEdit())
        tool = Tool::View;
    commitText();
    m_dragging = false;
    m_preview->hide();
    if (tool != Tool::Crop)
        clearCropSelection();
    if (tool == Tool::View)
        m_lastPoint.reset();
    m_tool = tool;
    // With a tool on, a drag draws instead of panning; the wheel still zooms.
    setDragMode(tool == Tool::View ? QGraphicsView::ScrollHandDrag : QGraphicsView::NoDrag);
    if (tool != Tool::View) {
        viewport()->setCursor(tool == Tool::Text ? Qt::IBeamCursor : Qt::CrossCursor);
        setFocus();  // Enter and Esc reach keyPressEvent
    }
    updateNavButtons(viewport()->mapFromGlobal(QCursor::pos()));
    emit toolChanged(m_tool);
}

void ImageView::finishTool()
{
    // A drawn frame is what the user wants cropped; leaving the tool must not drop it.
    if (m_tool == Tool::Crop && !m_cropSelection.isEmpty())
        applyCrop();
    setTool(Tool::View);
}

void ImageView::setMarkColor(const QColor &color)
{
    m_markColor = color;
    if (m_textItem) {
        m_textMark.color = color;
        m_textItem->setDefaultTextColor(color);
    }
}

void ImageView::setSizeStep(int step)
{
    step = std::clamp(step, 0, int(kSizeSteps.size()) - 1);
    if (step == m_sizeStep)
        return;
    const qreal ratio = kSizeSteps.at(step) / kSizeSteps.at(m_sizeStep);
    m_sizeStep = step;
    if (m_dragging && m_tool != Tool::Crop && m_tool != Tool::Text) {
        m_current.width = markWidth(m_edits.image().size(), m_sizeStep);
        m_preview->setPen(markPen(m_current));
    }
    if (m_textItem) {
        // By ratio: the size may come from a drag instead of the step.
        m_textMark.textSize *= ratio;
        applyTextSize();
    }
    emit sizeStepChanged(m_sizeStep);
}

void ImageView::commitText()
{
    if (!m_textItem)
        return;
    m_textMark.text = m_textItem->toPlainText().replace('\t', "    ");  // fonts have no tab glyph
    closeTextItem();
    if (!m_textMark.text.trimmed().isEmpty()) {
        m_edits.addMark(m_textMark);
        refreshMarks();
    }
    emit editsChanged();
}

void ImageView::undo()
{
    if (m_textItem) {
        cancelText();
        return;
    }
    if (!m_edits.undo())
        return;
    clearCropSelection();
    refreshImage();
    refreshMarks();
    // Ctrl+click goes on from the line that is the last one now.
    m_lastPoint.reset();
    if (!m_edits.marks().isEmpty() && m_edits.marks().last().kind == Mark::Kind::Line)
        m_lastPoint = m_edits.marks().last().points.last();
    emit editsChanged();
}

void ImageView::discardEdits()
{
    cancelText();
    if (!m_edits.isModified() && !m_edits.canUndo())
        return;
    m_edits.revert();
    m_lastPoint.reset();
    clearCropSelection();
    refreshImage();
    refreshMarks();
    emit editsChanged();
}

bool ImageView::event(QEvent *event)
{
    // Accepting this event keeps the key from triggering a menu shortcut; Qt then sends it
    // as a normal key press.
    if (m_textItem && event->type() == QEvent::ShortcutOverride
        && isTypingKey(static_cast<QKeyEvent *>(event))) {
        event->accept();
        return true;
    }
    return QGraphicsView::event(event);
}

void ImageView::keyPressEvent(QKeyEvent *event)
{
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (m_textItem) {
        if (event->key() == Qt::Key_Escape)
            cancelText();
        else if (enter && !(event->modifiers() & Qt::ShiftModifier))
            commitText();
        else if (event->matches(QKeySequence::Paste))  // without the source's formatting
            m_textItem->textCursor().insertText(QApplication::clipboard()->text());
        else
            QGraphicsView::keyPressEvent(event);
        return;
    }
    if (const auto modifier = modifierOf(event->key()); modifier != Qt::NoModifier)
        modifiersChanged(event->modifiers() | modifier);
    if (m_tool == Tool::Crop && enter && !m_cropSelection.isEmpty()) {
        applyCrop();
        return;
    }
    if (event->key() == Qt::Key_Escape && m_tool != Tool::View) {
        // First Esc drops a crop frame, the next one leaves the tool.
        if (m_tool == Tool::Crop && !m_cropSelection.isEmpty())
            clearCropSelection();
        else
            setTool(Tool::View);
        return;
    }
    QGraphicsView::keyPressEvent(event);
}

void ImageView::keyReleaseEvent(QKeyEvent *event)
{
    if (const auto modifier = modifierOf(event->key()); modifier != Qt::NoModifier) {
        Qt::KeyboardModifiers held = event->modifiers();
        modifiersChanged(held.setFlag(modifier, false));
    }
    QGraphicsView::keyReleaseEvent(event);
}

void ImageView::mousePressEvent(QMouseEvent *event)
{
    if (m_tool == Tool::View || event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }
    if (m_textItem) {
        // Inside the text a click moves the caret; anywhere else it places the text.
        const QPointF inText = m_textItem->mapFromScene(mapToScene(event->position().toPoint()));
        if (m_textItem->boundingRect().contains(inText))
            QGraphicsView::mousePressEvent(event);
        else
            commitText();
        event->accept();
        return;
    }
    m_dragging = true;
    const QPointF point = imagePoint(event->position().toPoint());
    if (m_tool == Tool::Crop) {
        m_cropStart = point;
        m_cropSelection = QRectF(point, point);
        updateCropFrame();
    } else if (m_tool == Tool::Text) {
        m_textStart = point;
    } else {
        const auto kind = m_tool == Tool::Rectangle ? Mark::Kind::Rectangle : Mark::Kind::Line;
        m_connecting = kind == Mark::Kind::Line && m_lastPoint
                       && event->modifiers().testFlag(Qt::ControlModifier);
        m_current = {kind, {m_connecting ? *m_lastPoint : point}, m_markColor,
                     markWidth(m_edits.image().size(), m_sizeStep)};
        if (m_tool != Tool::Pen || m_connecting) {
            m_current.points.append(point);  // the moving end or corner
            extendMark(point, event->modifiers().testFlag(Qt::ShiftModifier));
        }
        showPreview(markPath(m_current), markPen(m_current));
    }
    event->accept();
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    updateNavButtons(event->position().toPoint());
    if (!m_dragging) {
        updateConnectPreview(event->modifiers());
        QGraphicsView::mouseMoveEvent(event);
        return;
    }
    const QPointF point = imagePoint(event->position().toPoint());
    if (m_tool == Tool::Crop) {
        m_cropSelection = QRectF(m_cropStart, point).normalized();
        updateCropFrame();
    } else if (m_tool == Tool::Text) {
        Mark sample = textMark(point);
        sample.text = kTextSample;
        showPreview(markPath(sample), markPen(sample), markBrush(sample));
    } else {
        extendMark(point, event->modifiers().testFlag(Qt::ShiftModifier));
        m_preview->setPath(markPath(m_current));
    }
    event->accept();
}

void ImageView::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_dragging || event->button() != Qt::LeftButton) {
        QGraphicsView::mouseReleaseEvent(event);
        return;
    }
    m_dragging = false;
    if (m_tool == Tool::Crop) {
        // A click without a drag selects nothing.
        if (cropRect(m_cropSelection, m_edits.image().size()).isEmpty())
            clearCropSelection();
    } else if (m_tool == Tool::Text) {
        m_preview->hide();
        startText(textMark(imagePoint(event->position().toPoint())));
    } else {
        m_preview->hide();
        const bool flat = m_current.kind == Mark::Kind::Rectangle
                          && (m_current.points.first().x() == m_current.points.last().x()
                              || m_current.points.first().y() == m_current.points.last().y());
        // A line without length has only its starting point (a pen click is a dot, not this).
        const bool empty = markPath(m_current).elementCount() < 2;
        // Also for a click with the line tool: it draws nothing, but sets the first point.
        if (m_current.kind == Mark::Kind::Line)
            m_lastPoint = m_current.points.last();
        if (!flat && !empty) {
            m_edits.addMark(m_current);
            refreshMarks();
            emit editsChanged();
        }
    }
    event->accept();
}

void ImageView::leaveEvent(QEvent *event)
{
    // Not sent when the mouse moves onto an arrow (a child), so a hovered arrow stays.
    m_previous->hide();
    m_next->hide();
    updateConnectPreview(Qt::NoModifier);
    QGraphicsView::leaveEvent(event);
}

void ImageView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    placeNavButtons();
    if (m_fitMode)
        applyFit();
}

void ImageView::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta > 0)
        zoomIn();
    else if (delta < 0)
        zoomOut();
    event->accept();
}

QToolButton *ImageView::addNavButton(const char *icon, const QString &tip)
{
    auto *button = new QToolButton(this);
    button->setObjectName("NavButton");
    button->setIcon(QIcon(icon));
    button->setIconSize(kNavIconSize);
    button->setFixedSize(kNavButtonSize, kNavButtonSize);
    button->setToolTip(tip);
    button->setCursor(Qt::PointingHandCursor);
    button->setFocusPolicy(Qt::NoFocus);
    button->hide();
    return button;
}

void ImageView::placeNavButtons()
{
    const int y = (height() - kNavButtonSize) / 2;
    m_previous->move(kNavMargin, y);
    m_next->move(width() - kNavMargin - kNavButtonSize, y);
}

void ImageView::updateNavButtons(const QPoint &pos)
{
    const bool inside = m_navigationEnabled && m_tool == Tool::View
                        && viewport()->rect().contains(pos);
    const int zone = qRound(viewport()->width() * kNavZone);
    m_previous->setVisible(inside && pos.x() < zone);
    m_next->setVisible(inside && pos.x() >= viewport()->width() - zone);
}

void ImageView::rotate(int degrees)
{
    if (m_item->pixmap().isNull())
        return;
    commitText();  // upright in the view it was typed in
    m_rotation = (m_rotation + degrees + 360) % 360;
    m_item->setRotation(m_rotation);
    // A turned image is as wide as it was tall; the scene must follow, or panning breaks.
    m_scene.setSceneRect(m_item->sceneBoundingRect());
    if (m_fitMode)
        applyFit();
    else
        centerOn(m_item);
}

void ImageView::stopAnimation()
{
    if (!m_movie)
        return;
    m_movie->stop();
    m_movie->deleteLater();  // may be inside its own frameChanged signal
    m_movie = nullptr;
}

void ImageView::setZoom(qreal zoom)
{
    if (m_item->pixmap().isNull())
        return;
    setFitMode(false);
    // scale() instead of setTransform(), because only scale() keeps the point under the mouse
    const qreal factor = std::clamp(zoom, kMinZoom, kMaxZoom) / transform().m11();
    scale(factor, factor);
}

void ImageView::setFitMode(bool enabled)
{
    m_fitMode = enabled;
    // A fitted image needs no scrollbars; rounding could otherwise show them for one pixel.
    const auto policy = enabled ? Qt::ScrollBarAlwaysOff : Qt::ScrollBarAsNeeded;
    setHorizontalScrollBarPolicy(policy);
    setVerticalScrollBarPolicy(policy);
}

void ImageView::applyFit()
{
    const QSizeF image = m_item->sceneBoundingRect().size();  // rotation included
    const QSizeF window = viewport()->size();
    if (image.isEmpty() || window.isEmpty())
        return;
    // Never above 1.0: small images stay sharp at their real size.
    const qreal zoom = std::min({1.0, window.width() / image.width(),
                                 window.height() / image.height()});
    setTransform(QTransform::fromScale(zoom, zoom));
    centerOn(m_item);
}

QPointF ImageView::imagePoint(const QPoint &pos) const
{
    // Through the item, so rotation and zoom are undone.
    return insideImage(m_item->mapFromScene(mapToScene(pos)));
}

QPointF ImageView::insideImage(const QPointF &point) const
{
    const QRectF bounds = m_item->boundingRect();
    return {std::clamp(point.x(), bounds.left(), bounds.right()),
            std::clamp(point.y(), bounds.top(), bounds.bottom())};
}

void ImageView::extendMark(const QPointF &point, bool snap)
{
    QList<QPointF> &points = m_current.points;
    if (m_tool == Tool::Rectangle) {
        points.last() = point;
    } else if (m_tool == Tool::Line || m_connecting || snap) {
        // Two points only: Shift in the middle of a pen stroke replaces what was drawn.
        const QPointF from = points.first();
        points = {from, snap ? snapToAngle(from, point) : point};
    } else if (QLineF(points.last(), point).length() >= kMinPointStep) {
        points.append(point);
    }
}

void ImageView::modifiersChanged(Qt::KeyboardModifiers modifiers)
{
    if (!m_dragging) {
        updateConnectPreview(modifiers);
    } else if (m_tool == Tool::Pen || m_tool == Tool::Line) {
        extendMark(imagePoint(viewport()->mapFromGlobal(QCursor::pos())),
                   modifiers.testFlag(Qt::ShiftModifier));
        m_preview->setPath(markPath(m_current));
    }
}

void ImageView::updateConnectPreview(Qt::KeyboardModifiers modifiers)
{
    // The preview item also holds the crop frame, so other tools leave it alone.
    if (m_dragging || (m_tool != Tool::Pen && m_tool != Tool::Line))
        return;
    const QPoint pos = viewport()->mapFromGlobal(QCursor::pos());
    if (!m_lastPoint || !modifiers.testFlag(Qt::ControlModifier)
        || !viewport()->rect().contains(pos)) {
        m_preview->hide();
        return;
    }
    QPointF end = imagePoint(pos);
    if (modifiers.testFlag(Qt::ShiftModifier))
        end = snapToAngle(*m_lastPoint, end);
    const Mark line{Mark::Kind::Line, {*m_lastPoint, end}, m_markColor,
                    markWidth(m_edits.image().size(), m_sizeStep)};
    showPreview(markPath(line), markPen(line));
}

Mark ImageView::textMark(const QPointF &end) const
{
    // Up and down are meant as seen, also when the view is turned.
    const QTransform toSeen = QTransform().rotate(m_rotation);
    const qreal height = toSeen.map(end - m_textStart).y();
    const bool dragged =
        std::abs(height) * transform().m11() >= QApplication::startDragDistance();
    const qreal size = dragged ? std::max(kMinTextSize, std::abs(height))
                               : defaultTextSize(m_edits.image().size(), m_sizeStep);
    // A dragged text fills the drag; a clicked one is centred on the mouse.
    const qreal top = dragged ? std::min(height, qreal(0)) : -size / 2;
    const QPointF corner = insideImage(m_textStart + toSeen.inverted().map(QPointF(0, top)));
    return {Mark::Kind::Text, {corner}, m_markColor, 0, QString(), size, qreal(-m_rotation)};
}

void ImageView::startText(const Mark &mark)
{
    m_textMark = mark;
    m_textItem = new QGraphicsTextItem(m_markLayer);
    m_textItem->document()->setDocumentMargin(0);  // typed text sits where the mark will be
    applyTextSize();
    m_textItem->setDefaultTextColor(mark.color);
    m_textItem->setTextInteractionFlags(Qt::TextEditorInteraction);
    m_textItem->setPos(mark.points.first());
    m_textItem->setRotation(mark.angle);
    setFocus();
    m_textItem->setFocus();
    emit editsChanged();
}

void ImageView::applyTextSize()
{
    m_textItem->setFont(markFont(m_textMark.textSize));
    // The default caret is 1 image pixel wide, invisible on a zoomed-out photo.
    m_textItem->document()->documentLayout()->setProperty(
        "cursorWidth", std::max(1, qRound(m_textMark.textSize / kCaretShare)));
}

void ImageView::cancelText()
{
    if (!m_textItem)
        return;
    closeTextItem();
    emit editsChanged();
}

void ImageView::closeTextItem()
{
    delete m_textItem;
    m_textItem = nullptr;
}

void ImageView::refreshImage()
{
    const QSize before = m_item->pixmap().size();
    m_item->setPixmap(QPixmap::fromImage(m_edits.image()));
    if (m_item->pixmap().size() == before)
        return;
    m_markLayer->setRect(m_item->boundingRect());
    m_item->setTransformOriginPoint(m_item->boundingRect().center());
    m_scene.setSceneRect(m_item->sceneBoundingRect());
    fitToWindow();
}

void ImageView::refreshMarks()
{
    qDeleteAll(m_markItems);
    m_markItems.clear();
    for (const Mark &mark : m_edits.marks()) {
        auto *item = new QGraphicsPathItem(markPath(mark), m_markLayer);
        item->setPen(markPen(mark));
        item->setBrush(markBrush(mark));
        m_markItems.append(item);
    }
    // the shade and the frame stay on top of the marks
    m_cropShade->setZValue(1);
    m_preview->setZValue(2);
}

void ImageView::showPreview(const QPainterPath &path, const QPen &pen, const QBrush &brush)
{
    m_preview->setPen(pen);
    m_preview->setBrush(brush);
    m_preview->setPath(path);
    m_preview->show();
}

void ImageView::updateCropFrame()
{
    QPainterPath shade;
    shade.setFillRule(Qt::OddEvenFill);  // the selection becomes a hole in the shade
    shade.addRect(m_item->boundingRect());
    shade.addRect(m_cropSelection);
    m_cropShade->setPath(shade);
    m_cropShade->show();

    QPen frame(kCropFrame, kCropFrameWidth, Qt::DashLine);
    frame.setCosmetic(true);
    QPainterPath outline;
    outline.addRect(m_cropSelection);
    showPreview(outline, frame);
}

void ImageView::clearCropSelection()
{
    m_cropSelection = QRectF();
    m_cropShade->hide();
    if (m_tool == Tool::Crop)
        m_preview->hide();
}

void ImageView::applyCrop()
{
    const QRect rect = cropRect(m_cropSelection, m_edits.image().size());
    clearCropSelection();
    if (!m_edits.crop(rect))
        return;
    m_lastPoint.reset();  // the pixels have moved
    refreshImage();
    refreshMarks();
    emit editsChanged();
}
