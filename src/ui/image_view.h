// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.h -- widget that shows one image: zooming, panning, fit to window, rotation in
// 90-degree steps, animation playback (GIF, animated WebP), and previous / next arrows
// that appear while the mouse is in the outer quarter of its side.

#pragma once

#include <QGraphicsScene>
#include <QGraphicsView>

class QGraphicsPixmapItem;
class QImage;
class QMovie;
class QToolButton;

class ImageView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    /// Replaces the shown image, unrotated, and fits it to the window.
    void setImage(const QImage &image);
    /// Like setImage(), then plays the animation in `path` in a loop.
    void setAnimation(const QString &path, const QImage &firstFrame);
    /// Pauses or resumes a playing animation; returns whether it is paused now.
    bool togglePause();
    /// The image as shown now: the current frame of an animation.
    QImage currentImage() const;
    /// Whether the previous / next arrows may appear (e.g. not for a single image).
    void setNavigationEnabled(bool enabled);

    void zoomIn();
    void zoomOut();
    void showActualSize();
    /// Keeps the whole image visible, also after resizing, until the next zoom.
    void fitToWindow();
    /// Turns the view (never the file) by 90 degrees.
    void rotateLeft();
    void rotateRight();

signals:
    void previousRequested();
    void nextRequested();

protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QToolButton *addNavButton(const char *icon, const QString &tip);
    void placeNavButtons();
    /// Shows each arrow only while `pos` (viewport coordinates) is in its side's zone.
    void updateNavButtons(const QPoint &pos);
    void rotate(int degrees);
    void stopAnimation();
    void setZoom(qreal zoom);
    void setFitMode(bool enabled);
    void applyFit();

    QGraphicsScene m_scene;
    QGraphicsPixmapItem *m_item = nullptr;  // owned by m_scene
    QToolButton *m_previous = nullptr;      // owned by the view
    QToolButton *m_next = nullptr;          // owned by the view
    QMovie *m_movie = nullptr;              // owned by the view; only for animations
    bool m_fitMode = true;
    bool m_navigationEnabled = false;
    int m_rotation = 0;                     // 0, 90, 180 or 270
};
