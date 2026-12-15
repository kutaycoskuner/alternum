// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-14
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.cpp -- implementation of image_view.h.

#include "ui/image_view.h"

#include <QGraphicsPixmapItem>
#include <QImage>
#include <QPixmap>
#include <QWheelEvent>

#include <algorithm>

namespace {
constexpr qreal kZoomStep = 1.25;
constexpr qreal kMinZoom = 0.02;
constexpr qreal kMaxZoom = 40.0;
}  // namespace

ImageView::ImageView(QWidget *parent)
    : QGraphicsView(parent)
    , m_item(m_scene.addPixmap(QPixmap()))
{
    setScene(&m_scene);
    m_item->setTransformationMode(Qt::SmoothTransformation);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setFrameShape(QFrame::NoFrame);
    setBackgroundBrush(palette().window());

    // QGraphicsView would swallow dropped files; the main window handles them.
    setAcceptDrops(false);
    viewport()->setAcceptDrops(false);

    setFitMode(true);
}

void ImageView::setImage(const QImage &image)
{
    m_item->setPixmap(QPixmap::fromImage(image));
    m_scene.setSceneRect(m_item->boundingRect());
    fitToWindow();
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

void ImageView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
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
    const QSizeF image = m_item->boundingRect().size();
    const QSizeF window = viewport()->size();
    if (image.isEmpty() || window.isEmpty())
        return;
    // Never above 1.0: small images stay sharp at their real size.
    const qreal zoom = std::min({1.0, window.width() / image.width(),
                                 window.height() / image.height()});
    setTransform(QTransform::fromScale(zoom, zoom));
    centerOn(m_item);
}
