// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_loader.cpp -- implementation of image_loader.h on top of QImageReader.

#include "core/image_loader.h"

#include <QImageReader>

LoadResult loadImage(const QString &path)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    // A file with a wrong extension (a JPEG named .png) should still open.
    reader.setDecideFormatFromContent(true);

    LoadResult result;
    // Asked before read(), which moves the reader past the first frame.
    if (reader.supportsAnimation()) {
        result.frameCount = reader.imageCount();
        result.animated = result.frameCount != 1;
    }
    result.image = reader.read();
    if (result.image.isNull())
        result.error = reader.errorString();
    return result;
}

QStringList supportedImagePatterns()
{
    QStringList patterns;
    for (const QByteArray &format : QImageReader::supportedImageFormats())
        patterns << "*." + QString::fromLatin1(format);
    return patterns;
}
