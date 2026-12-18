// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-18
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_edit.cpp -- implementation of image_edit.h.

#include "core/image_edit.h"

#include <QDir>
#include <QFileInfo>
#include <QFontMetricsF>
#include <QPainter>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr qreal kMinMarkWidth = 2;   // px, at the normal thickness step
constexpr qreal kMarkWidthShare = 300;  // the long side divided by this is the line width
constexpr qreal kMinDefaultTextSize = 16;  // px, at the normal thickness step
constexpr qreal kTextSizeShare = 40;    // the long side divided by this is the text size
constexpr int kSnapSteps = 24;          // directions in a full turn: every 15 degrees
constexpr int kMinCropSide = 2;      // px
constexpr int kMaxHistory = 30;      // undo steps; each crop keeps one image in memory

QPainterPath textPath(const Mark &mark)
{
    const QFont font = markFont(mark.textSize);
    const QFontMetricsF metrics(font);
    QPainterPath lines;
    qreal baseline = metrics.ascent();
    for (const QString &line : mark.text.split('\n')) {
        lines.addText(QPointF(0, baseline), font, line);
        baseline += metrics.lineSpacing();
    }
    const QPointF corner = mark.points.first();
    QPainterPath path =
        QTransform().translate(corner.x(), corner.y()).rotate(mark.angle).map(lines);
    path.setFillRule(Qt::WindingFill);  // glyphs may overlap; odd-even would cut holes there
    return path;
}
}  // namespace

QPainterPath markPath(const Mark &mark)
{
    QPainterPath path;
    if (mark.points.isEmpty())
        return path;
    if (mark.kind == Mark::Kind::Text)
        return textPath(mark);
    const QPointF first = mark.points.first();
    if (mark.kind == Mark::Kind::Rectangle) {
        path.addRect(QRectF(first, mark.points.last()).normalized());
        return path;
    }
    path.moveTo(first);
    if (mark.points.size() == 1)
        path.lineTo(first + QPointF(0.01, 0));  // a click leaves a dot: the round cap
    for (qsizetype i = 1; i < mark.points.size(); ++i)
        path.lineTo(mark.points[i]);
    return path;
}

QPen markPen(const Mark &mark)
{
    if (mark.kind == Mark::Kind::Text)
        return QPen(Qt::NoPen);
    return QPen(mark.color, mark.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
}

QBrush markBrush(const Mark &mark)
{
    return mark.kind == Mark::Kind::Text ? QBrush(mark.color) : QBrush(Qt::NoBrush);
}

QFont markFont(qreal size)
{
    QFont font;  // the system's UI font
    font.setPixelSize(std::max(1, qRound(size)));
    font.setWeight(QFont::DemiBold);
    // Hinting fits letters to screen pixels; text here is scaled by the zoom and saved.
    font.setHintingPreference(QFont::PreferNoHinting);
    return font;
}

qreal markWidth(const QSize &size, int step)
{
    const qreal normal =
        std::max(kMinMarkWidth, std::max(size.width(), size.height()) / kMarkWidthShare);
    return normal * kSizeSteps.at(step);
}

qreal defaultTextSize(const QSize &size, int step)
{
    const qreal normal =
        std::max(kMinDefaultTextSize, std::max(size.width(), size.height()) / kTextSizeShare);
    return normal * kSizeSteps.at(step);
}

QPointF snapToAngle(const QPointF &from, const QPointF &to)
{
    const QPointF delta = to - from;
    if (delta.isNull())
        return to;
    constexpr qreal step = 2 * std::numbers::pi / kSnapSteps;
    const int steps = qRound(std::atan2(delta.y(), delta.x()) / step);
    QPointF direction(std::cos(steps * step), std::sin(steps * step));
    // cos and sin miss 0 and 1 by a hair; whole numbers keep these lines exactly straight.
    if (steps % (kSnapSteps / 4) == 0)
        direction = QPointF(qRound(direction.x()), qRound(direction.y()));
    return from + direction * QPointF::dotProduct(delta, direction);
}

QRect cropRect(const QRectF &selection, const QSize &size)
{
    const QRect rect = selection.normalized().toAlignedRect() & QRect(QPoint(0, 0), size);
    if (rect.width() < kMinCropSide || rect.height() < kMinCropSide)
        return {};
    return rect;
}

QImage drawMarks(const QImage &image, const QList<Mark> &marks)
{
    if (marks.isEmpty())
        return image;
    // QPainter can't paint on every format (e.g. 8-bit palette images)
    QImage out = image.convertToFormat(image.hasAlphaChannel() ? QImage::Format_ARGB32_Premultiplied
                                                               : QImage::Format_RGB32);
    QPainter painter(&out);
    painter.setRenderHint(QPainter::Antialiasing);
    for (const Mark &mark : marks) {
        painter.setPen(markPen(mark));
        painter.setBrush(markBrush(mark));
        painter.drawPath(markPath(mark));
    }
    return out;
}

QString editedCopyPath(const QString &path, const QString &suffix)
{
    const QFileInfo info(path);
    const QDir folder = info.dir();
    const QString base = info.completeBaseName();
    for (int n = 1;; ++n) {
        QString name = n == 1 ? base + "-edited" : QString("%1-edited-%2").arg(base).arg(n);
        if (!suffix.isEmpty())
            name += '.' + suffix;
        const QString candidate = folder.filePath(name);
        if (!QFileInfo::exists(candidate))
            return candidate;
    }
}

void ImageEdits::reset(const QImage &image)
{
    m_original = image;
    revert();
}

void ImageEdits::revert()
{
    m_image = m_original;
    m_marks.clear();
    m_history.clear();
}

void ImageEdits::addMark(const Mark &mark)
{
    remember();
    m_marks.append(mark);
}

bool ImageEdits::crop(const QRect &rect)
{
    const QRect area = rect & m_image.rect();
    if (area.isEmpty() || area == m_image.rect())
        return false;
    remember();
    m_image = drawMarks(m_image, m_marks).copy(area);
    m_marks.clear();
    return true;
}

bool ImageEdits::undo()
{
    if (m_history.isEmpty())
        return false;
    const State state = m_history.takeLast();
    m_image = state.image;
    m_marks = state.marks;
    return true;
}

bool ImageEdits::isModified() const
{
    // Copies of a QImage share its data and its cache key until one of them changes.
    return !m_marks.isEmpty() || m_image.cacheKey() != m_original.cacheKey();
}

QImage ImageEdits::result(int rotation) const
{
    QImage out = drawMarks(m_image, m_marks);
    if (rotation % 360 != 0)
        out = out.transformed(QTransform().rotate(rotation));
    return out;
}

void ImageEdits::remember()
{
    m_history.append({m_image, m_marks});
    if (m_history.size() > kMaxHistory)
        m_history.removeFirst();
}
