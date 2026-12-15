// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_edit.h -- edits on a still image: drawn lines and rectangles (marks), crop, undo,
// and the final image for saving. No UI code, so it can be tested on its own; the view
// (ui/image_view) draws the same marks with markPath(), so screen and file always agree.
//
// All coordinates are image pixels of the current (possibly cropped) image.

#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QPainterPath>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QString>

/// One drawing on the image.
struct Mark
{
    enum class Kind { Line, Rectangle };

    Kind kind = Kind::Line;
    QList<QPointF> points;  // Line: every point drawn; Rectangle: first and last are corners
    QColor color;
    qreal width = 1;        // px of the image
};

/// The outline of `mark`, as both the view and drawMarks() stroke it.
QPainterPath markPath(const Mark &mark);

/// Line width for an image of `size`: grows with the image, so lines look alike on a
/// small screenshot and a large photo.
qreal markWidth(const QSize &size);

/// `selection` turned into whole pixels inside an image of `size`; empty when less than
/// 2 x 2 pixels remain.
QRect cropRect(const QRectF &selection, const QSize &size);

/// A copy of `image` with `marks` drawn on it.
QImage drawMarks(const QImage &image, const QList<Mark> &marks);

/// A free path for an edited copy next to `path`: "<name>-edited.<suffix>", then
/// "<name>-edited-2.<suffix>" and so on.
QString editedCopyPath(const QString &path, const QString &suffix);

/// The edits on one image, with undo. Marks stay separate until a crop, which draws them
/// into the image (undo brings them back).
class ImageEdits
{
public:
    /// Starts over with `image`; no edits, nothing to undo.
    void reset(const QImage &image);
    /// Drops every edit, back to the image given to reset().
    void revert();

    void addMark(const Mark &mark);
    /// Crops to `rect` (image pixels); false, and nothing changes, if it is empty or the
    /// whole image.
    bool crop(const QRect &rect);
    bool undo();
    bool canUndo() const { return !m_history.isEmpty(); }
    /// Whether anything differs from the image given to reset().
    bool isModified() const;

    /// The image without marks (cropped, if it was).
    const QImage &image() const { return m_image; }
    const QList<Mark> &marks() const { return m_marks; }
    /// The image with its marks, turned by `rotation` degrees (a multiple of 90).
    QImage result(int rotation) const;

private:
    struct State
    {
        QImage image;
        QList<Mark> marks;
    };

    void remember();

    QImage m_original;
    QImage m_image;
    QList<Mark> m_marks;
    QList<State> m_history;  // oldest first
};
