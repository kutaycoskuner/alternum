// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// name_search.cpp -- implementation of name_search.h.

#include "core/name_search.h"

#include <QFileInfo>

#include <algorithm>

QStringList searchByName(const QStringList &paths, const QString &query)
{
    const QStringList words = query.simplified().split(' ', Qt::SkipEmptyParts);
    if (words.isEmpty())
        return paths;

    QStringList startsWith;
    QStringList contains;
    for (const QString &path : paths) {
        const QString name = QFileInfo(path).fileName();
        const bool all = std::all_of(words.begin(), words.end(), [&name](const QString &word) {
            return name.contains(word, Qt::CaseInsensitive);
        });
        if (!all)
            continue;
        if (name.startsWith(words.first(), Qt::CaseInsensitive))
            startsWith << path;
        else
            contains << path;
    }
    return startsWith + contains;
}
