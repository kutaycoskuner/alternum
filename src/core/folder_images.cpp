// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// folder_images.cpp -- implementation of folder_images.h.

#include "core/folder_images.h"

#include "core/image_loader.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>

#include <algorithm>

namespace {
// The same file can arrive as C:/a.png and c:/A.png on Windows, never on Linux or macOS.
#ifdef Q_OS_WIN
constexpr Qt::CaseSensitivity kPathCase = Qt::CaseInsensitive;
#else
constexpr Qt::CaseSensitivity kPathCase = Qt::CaseSensitive;
#endif

qsizetype indexOfPath(const QStringList &images, const QString &path)
{
    const QString wanted = QFileInfo(path).absoluteFilePath();
    for (qsizetype i = 0; i < images.size(); ++i) {
        if (images[i].compare(wanted, kPathCase) == 0)
            return i;
    }
    return -1;
}
}  // namespace

QStringList imagesInFolder(const QString &path)
{
    const QDir folder = QFileInfo(path).absoluteDir();
    // Name filters ignore case unless QDir::CaseSensitive is set, so *.png also finds A.PNG.
    const QFileInfoList entries =
        folder.entryInfoList(supportedImagePatterns(), QDir::Files | QDir::Readable);

    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    QStringList images;
    images.reserve(entries.size());
    for (const QFileInfo &entry : entries)
        images << entry.absoluteFilePath();
    std::sort(images.begin(), images.end(), [&collator](const QString &a, const QString &b) {
        return collator.compare(QFileInfo(a).fileName(), QFileInfo(b).fileName()) < 0;
    });
    return images;
}

QString neighbourImage(const QStringList &images, const QString &path, int step)
{
    const qsizetype index = indexOfPath(images, path);
    const qsizetype count = images.size();
    if (index < 0 || count < 2)
        return {};
    return images[((index + step) % count + count) % count];
}
