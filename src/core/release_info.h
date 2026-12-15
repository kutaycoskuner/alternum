// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// release_info.h -- reads GitHub's "latest release" answer and compares versions; no
// network code, so it can be tested on its own (the request is in ui/update_checker).

#pragma once

#include <QByteArray>
#include <QString>
#include <QVersionNumber>

/// The newest published release, or the reason it couldn't be read.
struct ReleaseInfo
{
    QVersionNumber version;
    QString tag;    // as published, e.g. "v0.13.0"
    QString url;    // the release's web page
    QString error;

    bool ok() const { return error.isEmpty(); }
};

/// Reads the JSON of GitHub's /releases/latest endpoint (fields tag_name, html_url).
/// A leading "v" on the tag is ignored; a tag that isn't a version is an error.
ReleaseInfo parseLatestRelease(const QByteArray &json);

/// True when `latest` is a newer version than `current`; "0.12" and "0.12.0" count as equal.
bool isNewer(const QVersionNumber &latest, const QVersionNumber &current);
