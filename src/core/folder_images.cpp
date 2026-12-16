// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-16
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// folder_images.cpp -- implementation of folder_images.h.
//
// Numbers in names are compared here, not with QCollator's numeric mode: that mode needs
// ICU on Linux, and without it Qt silently sorts "img10" before "img2" (seen in CI with
// the Qt that install-qt-action installs). Splitting names into number and text runs gives
// the same order on every system.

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

bool isAsciiDigit(QChar c)
{
    return c >= u'0' && c <= u'9';
}

/// End of the run of digits or non-digits that starts at `from`.
qsizetype runEnd(QStringView text, qsizetype from)
{
    const bool digits = isAsciiDigit(text[from]);
    qsizetype end = from;
    while (end < text.size() && isAsciiDigit(text[end]) == digits)
        ++end;
    return end;
}

/// Two digit runs by value; leading zeros don't count ("007" == "7").
int compareNumbers(QStringView a, QStringView b)
{
    while (a.size() > 1 && a.front() == u'0')
        a = a.sliced(1);
    while (b.size() > 1 && b.front() == u'0')
        b = b.sliced(1);
    if (a.size() != b.size())
        return a.size() < b.size() ? -1 : 1;
    return a.compare(b);  // same length: digit by digit
}

/// File names the way a file manager orders them: numbers by value, text ignoring case.
int naturalCompare(QStringView a, QStringView b, const QCollator &collator)
{
    qsizetype i = 0;
    qsizetype j = 0;
    while (i < a.size() && j < b.size()) {
        const qsizetype endA = runEnd(a, i);
        const qsizetype endB = runEnd(b, j);
        const QStringView runA = a.sliced(i, endA - i);
        const QStringView runB = b.sliced(j, endB - j);
        const int order = isAsciiDigit(runA.front()) && isAsciiDigit(runB.front())
                              ? compareNumbers(runA, runB)
                              : collator.compare(runA.toString().toCaseFolded(),
                                                 runB.toString().toCaseFolded());
        if (order != 0)
            return order;
        i = endA;
        j = endB;
    }
    return (i < a.size()) - (j < b.size());  // the shorter name first
}
}  // namespace

QStringList imagesInFolder(const QString &path)
{
    const QDir folder = QFileInfo(path).absoluteDir();
    // Name filters ignore case unless QDir::CaseSensitive is set, so *.png also finds A.PNG.
    const QFileInfoList entries =
        folder.entryInfoList(supportedImagePatterns(), QDir::Files | QDir::Readable);

    const QCollator collator;  // letter order of the user's locale

    QStringList images;
    images.reserve(entries.size());
    for (const QFileInfo &entry : entries)
        images << entry.absoluteFilePath();
    std::sort(images.begin(), images.end(), [&collator](const QString &a, const QString &b) {
        const QString nameA = QFileInfo(a).fileName();
        const QString nameB = QFileInfo(b).fileName();
        int order = naturalCompare(nameA, nameB, collator);
        if (order == 0)
            order = nameA.compare(nameB);  // "a.png" / "A.png": still one fixed order
        return order < 0;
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
