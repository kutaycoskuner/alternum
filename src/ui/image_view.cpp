// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.cpp -- implementation of image_view.h.

#include "ui/image_view.h"

#include "ui/theme.h"

#include <QBuffer>
#include <QCursor>
#include <QFile>
#include <QMouseEvent>
#include <QGraphicsPixmapItem>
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

    setFitMode(true);
}

void ImageView::setImage(const QImage &image)
{
    stopAnimation();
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
    return m_movie ? m_movie->currentImage() : m_item->pixmap().toImage();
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

void ImageView::mouseMoveEvent(QMouseEvent *event)
{
    updateNavButtons(event->position().toPoint());
    QGraphicsView::mouseMoveEvent(event);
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
    const bool inside = m_navigationEnabled && viewport()->rect().contains(pos);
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
