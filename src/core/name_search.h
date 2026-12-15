// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// name_search.h -- finds images by file name for the Ctrl+K search; no UI code, so it can
// be tested on its own. (Search by similar image is planned separately.)

#pragma once

#include <QString>
#include <QStringList>

/// The paths whose file name (not folder) contains every word of `query`, ignoring case.
/// Names that start with the first word come first; each group keeps the order of `paths`.
/// An empty query returns all paths.
QStringList searchByName(const QStringList &paths, const QString &query);
