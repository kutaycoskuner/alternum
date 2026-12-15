// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// release_info.cpp -- implementation of release_info.h.

#include "core/release_info.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

ReleaseInfo parseLatestRelease(const QByteArray &json)
{
    ReleaseInfo info;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        info.error = QStringLiteral("unreadable answer from GitHub");
        return info;
    }

    const QJsonObject release = document.object();
    info.tag = release.value("tag_name").toString();
    info.url = release.value("html_url").toString();

    QString number = info.tag;
    if (number.startsWith('v', Qt::CaseInsensitive))
        number.remove(0, 1);
    qsizetype suffix = 0;
    info.version = QVersionNumber::fromString(number, &suffix);
    // Text after the number ("1.0-beta") is not a version this check understands.
    if (info.version.isNull() || suffix != number.size())
        info.error = QStringLiteral("release tag \"%1\" is not a version like v1.2.3").arg(info.tag);
    return info;
}

bool isNewer(const QVersionNumber &latest, const QVersionNumber &current)
{
    return QVersionNumber::compare(latest.normalized(), current.normalized()) > 0;
}
