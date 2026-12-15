// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// image_loader.h -- reads image files from disk; no UI code, so it can be tested on its own.

#pragma once

#include <QImage>
#include <QString>
#include <QStringList>

/// Either an image, or a null image and the reason it could not be read.
struct LoadResult
{
    QImage image;   // the first frame of an animation
    QString error;
    bool animated = false;
    int frameCount = 1;   // 0 when an animation doesn't say how many frames it has

    bool ok() const { return !image.isNull(); }
};

/// Reads one image file, turned upright according to its EXIF orientation. For an
/// animation (GIF, animated WebP) it reads the first frame and reports the frame count.
LoadResult loadImage(const QString &path);

/// File patterns Qt can read here, e.g. "*.png"; depends on the installed Qt image plugins.
QStringList supportedImagePatterns();
