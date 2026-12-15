// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-14
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.h -- widget that shows one image, with zooming, panning and fit to window.

#pragma once

#include <QGraphicsScene>
#include <QGraphicsView>

class QGraphicsPixmapItem;
class QImage;

class ImageView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit ImageView(QWidget *parent = nullptr);

    /// Replaces the shown image and fits it to the window.
    void setImage(const QImage &image);

    void zoomIn();
    void zoomOut();
    void showActualSize();
    /// Keeps the whole image visible, also after resizing, until the next zoom.
    void fitToWindow();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void setZoom(qreal zoom);
    void setFitMode(bool enabled);
    void applyFit();

    QGraphicsScene m_scene;
    QGraphicsPixmapItem *m_item = nullptr;  // owned by m_scene
    bool m_fitMode = true;
};
