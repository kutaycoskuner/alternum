// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_edit.cpp -- implementation of image_edit.h.

#include "core/image_edit.h"

#include <QDir>
#include <QFileInfo>
#include <QPainter>
#include <QPen>
#include <QTransform>

#include <algorithm>

namespace {
constexpr qreal kMinMarkWidth = 2;   // px
constexpr qreal kMarkWidthShare = 300;  // the long side divided by this is the line width
constexpr int kMinCropSide = 2;      // px
constexpr int kMaxHistory = 30;      // undo steps; each crop keeps one image in memory
}  // namespace

QPainterPath markPath(const Mark &mark)
{
    QPainterPath path;
    if (mark.points.isEmpty())
        return path;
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

qreal markWidth(const QSize &size)
{
    return std::max(kMinMarkWidth, std::max(size.width(), size.height()) / kMarkWidthShare);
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
    painter.setBrush(Qt::NoBrush);
    for (const Mark &mark : marks) {
        painter.setPen(QPen(mark.color, mark.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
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
