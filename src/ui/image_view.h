// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-16
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.h -- widget that shows one image: zooming, panning, fit to window, rotation in
// 90-degree steps, animation playback (GIF, animated WebP), previous / next arrows that
// appear while the mouse is in the outer quarter of its side, and the edit tools: pen,
// rectangle and crop on still images.
//
// Edits are kept in core/image_edit (ImageEdits); drawn marks are child items of the image
// item, so they zoom and turn with it. The view never writes files: the main window saves
// editedImage().

#pragma once

#include "core/image_edit.h"

#include <QColor>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QList>
#include <QPen>

class QGraphicsPathItem;
class QGraphicsPixmapItem;
class QImage;
class QMovie;
class QToolButton;

class ImageView : public QGraphicsView
{
    Q_OBJECT

public:
    enum class Tool { View, Pen, Rectangle, Crop };

    explicit ImageView(QWidget *parent = nullptr);

    /// Replaces the shown image, unrotated and unedited, and fits it to the window.
    void setImage(const QImage &image);
    /// Like setImage(), then plays the animation in `path` in a loop.
    void setAnimation(const QString &path, const QImage &firstFrame);
    /// Pauses or resumes a playing animation; returns whether it is paused now.
    bool togglePause();
    /// The image as seen now: drawings, crop and rotation; for an animation, its frame.
    QImage currentImage() const;
    /// Whether the previous / next arrows may appear (e.g. not for a single image).
    void setNavigationEnabled(bool enabled);

    void zoomIn();
    void zoomOut();
    void showActualSize();
    /// Keeps the whole image visible, also after resizing, until the next zoom.
    void fitToWindow();
    /// Turns the view by 90 degrees; a file changes only when edits are saved.
    void rotateLeft();
    void rotateRight();

    /// Whether the shown image can be edited: a still image, not an animation.
    bool canEdit() const;
    /// Switches the mouse between panning (View) and a tool; tools need canEdit().
    void setTool(Tool tool);
    /// Crops to the frame if one is drawn, then back to panning (the toolbar's Done).
    void finishTool();
    Tool tool() const { return m_tool; }
    void setMarkColor(const QColor &color);
    void undo();
    /// Drops every edit, back to the image as loaded.
    void discardEdits();
    const ImageEdits &edits() const { return m_edits; }

signals:
    void previousRequested();
    void nextRequested();
    void toolChanged(ImageView::Tool tool);
    /// A mark was drawn, the image cropped, or an edit undone or dropped.
    void editsChanged();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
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

    /// `pos` (viewport coordinates) in image pixels, kept inside the image.
    QPointF imagePoint(const QPoint &pos) const;
    /// Shows m_edits.image(); refits when its size changed (after a crop or its undo).
    void refreshImage();
    /// Rebuilds the items of the drawn marks from m_edits.
    void refreshMarks();
    void showPreview(const QPainterPath &path, const QPen &pen);
    void updateCropFrame();
    void clearCropSelection();
    void applyCrop();

    QGraphicsScene m_scene;
    QGraphicsPixmapItem *m_item = nullptr;  // owned by m_scene
    QToolButton *m_previous = nullptr;      // owned by the view
    QToolButton *m_next = nullptr;          // owned by the view
    QMovie *m_movie = nullptr;              // owned by the view; only for animations
    bool m_fitMode = true;
    bool m_navigationEnabled = false;
    int m_rotation = 0;                     // 0, 90, 180 or 270

    ImageEdits m_edits;
    Tool m_tool = Tool::View;
    QColor m_markColor;
    QList<QGraphicsPathItem *> m_markItems;  // children of m_item
    QGraphicsPathItem *m_preview = nullptr;  // child of m_item: the mark or crop frame being drawn
    QGraphicsPathItem *m_cropShade = nullptr;  // child of m_item: dims what the crop cuts off
    Mark m_current;                          // the mark being drawn
    QPointF m_cropStart;
    QRectF m_cropSelection;                  // image pixels; empty when nothing is selected
    bool m_dragging = false;
};
