// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_edit.h -- edits on a still image: drawn lines, rectangles and texts (marks), crop,
// undo, and the final image for saving. No UI code, so it can be tested on its own; the view
// (ui/image_view) draws the same marks with markPath(), so screen and file always agree.
//
// All coordinates are image pixels of the current (possibly cropped) image. Text marks need
// a QGuiApplication, because Qt loads fonts through it.

#pragma once

#include <QBrush>
#include <QColor>
#include <QFont>
#include <QImage>
#include <QList>
#include <QPainterPath>
#include <QPen>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <QString>

#include <array>

/// Thickness steps: factors on the normal line width and text size.
inline constexpr std::array<qreal, 7> kSizeSteps{0.4, 0.7, 1.0, 1.75, 3.0, 5.0, 8.0};
inline constexpr int kNormalSizeStep = 2;  // index of 1.0

/// One drawing on the image.
struct Mark
{
    enum class Kind { Line, Rectangle, Text };

    Kind kind = Kind::Line;
    QList<QPointF> points;  // Line: every point drawn; Rectangle: first and last are corners;
                            // Text: the top left corner of the first line
    QColor color;
    qreal width = 1;        // px of the image; unused for Text
    QString text{};         // Text only; '\n' starts a new line
    qreal textSize = 0;     // Text only: font size in px of the image
    qreal angle = 0;        // Text only: degrees clockwise around its point
};

/// The outline of `mark`; the view and drawMarks() both paint it with markPen() and
/// markBrush(): lines and rectangles are stroked, texts filled.
QPainterPath markPath(const Mark &mark);
QPen markPen(const Mark &mark);
QBrush markBrush(const Mark &mark);

/// The font of text marks at `size` px, also for the text while it is typed.
QFont markFont(qreal size);

/// Line width for an image of `size`: grows with the image, so lines look alike on a
/// small screenshot and a large photo. `step` is an index into kSizeSteps.
qreal markWidth(const QSize &size, int step = kNormalSizeStep);

/// Font size for an image of `size`; grows with the image, like markWidth().
qreal defaultTextSize(const QSize &size, int step = kNormalSizeStep);

/// `to`, moved so that the line from `from` is at the closest multiple of 15 degrees.
QPointF snapToAngle(const QPointF &from, const QPointF &to);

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
