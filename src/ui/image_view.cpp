// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-16
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.cpp -- implementation of image_view.h.

#include "ui/image_view.h"

#include "ui/theme.h"

#include <QBuffer>
#include <QCursor>
#include <QFile>
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPen>
#include <QIcon>
#include <QImage>
#include <QMovie>
#include <QPixmap>
#include <QToolButton>
#include <QWheelEvent>

#include <algorithm>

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

    // Created after the viewport, so they are drawn on top of the image.
    m_previous = addNavButton(theme::kChevronLeftIcon, tr("Previous image"));
    m_next = addNavButton(theme::kChevronRightIcon, tr("Next image"));
    connect(m_previous, &QToolButton::clicked, this, &ImageView::previousRequested);
    connect(m_next, &QToolButton::clicked, this, &ImageView::nextRequested);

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
    setTool(Tool::View);
    m_edits.reset(image);
    refreshMarks();
    m_item->setPixmap(QPixmap::fromImage(image));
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
    m_dragging = false;
    m_preview->hide();
    if (tool != Tool::Crop)
        clearCropSelection();
    m_tool = tool;
    // With a tool on, a drag draws instead of panning; the wheel still zooms.
    setDragMode(tool == Tool::View ? QGraphicsView::ScrollHandDrag : QGraphicsView::NoDrag);
    if (tool != Tool::View) {
        viewport()->setCursor(Qt::CrossCursor);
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
}

void ImageView::undo()
{
    if (!m_edits.undo())
        return;
    clearCropSelection();
    refreshImage();
    refreshMarks();
    emit editsChanged();
}

void ImageView::discardEdits()
{
    if (!m_edits.isModified() && !m_edits.canUndo())
        return;
    m_edits.revert();
    clearCropSelection();
    refreshImage();
    refreshMarks();
    emit editsChanged();
}

void ImageView::keyPressEvent(QKeyEvent *event)
{
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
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

void ImageView::mousePressEvent(QMouseEvent *event)
{
    if (m_tool == Tool::View || event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }
    m_dragging = true;
    const QPointF point = imagePoint(event->position().toPoint());
    if (m_tool == Tool::Crop) {
        m_cropStart = point;
        m_cropSelection = QRectF(point, point);
        updateCropFrame();
    } else {
        const auto kind = m_tool == Tool::Pen ? Mark::Kind::Line : Mark::Kind::Rectangle;
        m_current = {kind, {point}, m_markColor, markWidth(m_edits.image().size())};
        if (kind == Mark::Kind::Rectangle)
            m_current.points.append(point);  // the moving corner
        showPreview(markPath(m_current),
                    QPen(m_current.color, m_current.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    }
    event->accept();
}

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    updateNavButtons(event->position().toPoint());
    if (!m_dragging) {
        QGraphicsView::mouseMoveEvent(event);
        return;
    }
    const QPointF point = imagePoint(event->position().toPoint());
    if (m_tool == Tool::Crop) {
        m_cropSelection = QRectF(m_cropStart, point).normalized();
        updateCropFrame();
    } else {
        if (m_current.kind == Mark::Kind::Rectangle)
            m_current.points.last() = point;
        else if (QLineF(m_current.points.last(), point).length() >= kMinPointStep)
            m_current.points.append(point);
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
    } else {
        m_preview->hide();
        const bool flat = m_current.kind == Mark::Kind::Rectangle
                          && (m_current.points.first().x() == m_current.points.last().x()
                              || m_current.points.first().y() == m_current.points.last().y());
        if (!flat) {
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
    const QPointF point = m_item->mapFromScene(mapToScene(pos));
    const QRectF bounds = m_item->boundingRect();
    return {std::clamp(point.x(), bounds.left(), bounds.right()),
            std::clamp(point.y(), bounds.top(), bounds.bottom())};
}

void ImageView::refreshImage()
{
    const QSize before = m_item->pixmap().size();
    m_item->setPixmap(QPixmap::fromImage(m_edits.image()));
    if (m_item->pixmap().size() == before)
        return;
    m_item->setTransformOriginPoint(m_item->boundingRect().center());
    m_scene.setSceneRect(m_item->sceneBoundingRect());
    fitToWindow();
}

void ImageView::refreshMarks()
{
    qDeleteAll(m_markItems);
    m_markItems.clear();
    for (const Mark &mark : m_edits.marks()) {
        auto *item = new QGraphicsPathItem(markPath(mark), m_item);
        item->setPen(QPen(mark.color, mark.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        m_markItems.append(item);
    }
    // the shade and the frame stay on top of the marks
    m_cropShade->setZValue(1);
    m_preview->setZValue(2);
}

void ImageView::showPreview(const QPainterPath &path, const QPen &pen)
{
    m_preview->setPen(pen);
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
    refreshImage();
    refreshMarks();
    emit editsChanged();
}
