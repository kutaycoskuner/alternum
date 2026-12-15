// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// folder_images.h -- the images in a file's folder, in the order a file manager shows them,
// and the previous / next one; no UI code, so it can be tested on its own.

#pragma once

#include <QString>
#include <QStringList>

/// Absolute paths of the images in the folder of `path` (the file itself included), sorted
/// by name the way Explorer does: case-insensitive, numbers by value ("img2" before "img10").
/// Only file types this Qt can read are listed (see supportedImagePatterns()).
QStringList imagesInFolder(const QString &path);

/// The image `step` places away from `path` in `images` (+1 next, -1 previous), wrapping
/// around at both ends. Empty when `path` is not in the list or there's nothing to move to.
QString neighbourImage(const QStringList &images, const QString &path, int step);
