// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_view.h -- widget that shows one image: zooming, panning, fit to window, rotation in
// 90-degree steps, animation playback (GIF, animated WebP), previous / next arrows that
// appear while the mouse is in the outer quarter of its side, and the edit tools: pen, line,
// rectangle, text and crop on still images.
//
// Edits are kept in core/image_edit (ImageEdits); drawn marks are child items of the image
// item, so they zoom and turn with it. A text becomes a mark only when it is placed
// (commitText()). The view never writes files: the main window saves currentImage().

#pragma once

#include "core/image_edit.h"

#include <QColor>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QBrush>
#include <QList>
#include <QPen>

#include <optional>

class QGraphicsPathItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class QGraphicsTextItem;
class QImage;
class QMovie;
class QToolButton;

class ImageView : public QGraphicsView
{
    Q_OBJECT

public:
    enum class Tool { View, Pen, Line, Rectangle, Text, Crop };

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
    /// Switches the mouse between panning (View) and a tool; tools need canEdit(). Places a
    /// text being typed.
    void setTool(Tool tool);
    /// Crops to the frame if one is drawn, then back to panning (the toolbar's Done).
    void finishTool();
    Tool tool() const { return m_tool; }
    void setMarkColor(const QColor &color);
    /// Thickness of new marks (index into kSizeSteps, kept in its range), also of the one
    /// being drawn; scales the text being typed. Placed marks keep theirs.
    void setSizeStep(int step);
    int sizeStep() const { return m_sizeStep; }
    /// Whether a text is being typed; it isn't part of edits() yet.
    bool isTyping() const { return m_textItem != nullptr; }
    /// Places the text being typed, if there is one; an empty one is dropped.
    void commitText();
    /// Takes back the last edit, or drops the text being typed.
    void undo();
    /// Drops every edit, back to the image as loaded.
    void discardEdits();
    const ImageEdits &edits() const { return m_edits; }

signals:
    void previousRequested();
    void nextRequested();
    void toolChanged(ImageView::Tool tool);
    void sizeStepChanged(int step);
    /// A mark was drawn, the image cropped, an edit undone or dropped, or typing began or
    /// ended.
    void editsChanged();

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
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
    QPointF insideImage(const QPointF &point) const;
    /// Extends the pen, line or rectangle being drawn to `point`; `snap` makes a pen or line
    /// one straight line from its start, at a multiple of 15 degrees.
    void extendMark(const QPointF &point, bool snap);
    /// Shift or Ctrl went down or up: shows its effect without waiting for the mouse.
    void modifiersChanged(Qt::KeyboardModifiers modifiers);
    /// With the pen or line tool and Ctrl held: the line a click would draw from m_lastPoint.
    void updateConnectPreview(Qt::KeyboardModifiers modifiers);
    /// An empty text mark for a drag from m_textStart to `end`: the drag's height is the
    /// text size, a click gives the default size.
    Mark textMark(const QPointF &end) const;
    void startText(const Mark &mark);
    /// Gives the text being typed the size in m_textMark.
    void applyTextSize();
    void cancelText();
    void closeTextItem();
    /// Shows m_edits.image(); refits when its size changed (after a crop or its undo).
    void refreshImage();
    /// Rebuilds the items of the drawn marks from m_edits.
    void refreshMarks();
    void showPreview(const QPainterPath &path, const QPen &pen, const QBrush &brush = Qt::NoBrush);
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
    int m_sizeStep = kNormalSizeStep;
    QGraphicsRectItem *m_markLayer = nullptr;  // child of m_item: cuts marks off at its edge
    QList<QGraphicsPathItem *> m_markItems;  // children of m_markLayer
    QGraphicsPathItem *m_preview = nullptr;  // child of m_item: the mark or crop frame being drawn
    QGraphicsPathItem *m_cropShade = nullptr;  // child of m_item: dims what the crop cuts off
    Mark m_current;                          // the mark being drawn
    bool m_connecting = false;               // it is a Ctrl+click line from m_lastPoint
    std::optional<QPointF> m_lastPoint;      // end of the last pen or line mark, for Ctrl+click
    QPointF m_textStart;                     // where the mouse went down with the text tool
    QGraphicsTextItem *m_textItem = nullptr;  // child of m_markLayer, only while typing
    Mark m_textMark;                         // place, size and colour of the text being typed
    QPointF m_cropStart;
    QRectF m_cropSelection;                  // image pixels; empty when nothing is selected
    bool m_dragging = false;
};
