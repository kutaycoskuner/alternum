// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// update_checker.cpp -- implementation of update_checker.h.

#include "ui/update_checker.h"

#include "core/release_info.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {
constexpr int kTimeoutMs = 10'000;
constexpr char kLatestReleaseUrl[] =
    "https://api.github.com/repos/" ALTERNUM_REPOSITORY "/releases/latest";
}  // namespace

UpdateChecker::UpdateChecker(QObject *parent)
    : QObject(parent)
{
}

QString UpdateChecker::currentVersion()
{
    return QStringLiteral(ALTERNUM_VERSION);
}

void UpdateChecker::check()
{
    if (isRunning())
        return;
    QNetworkRequest request{QUrl(QString::fromLatin1(kLatestReleaseUrl))};
    // GitHub refuses requests without a User-Agent; this one names only the app.
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("alternum-update-check"));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(kTimeoutMs);
    m_reply = m_network.get(request);
    connect(m_reply, &QNetworkReply::finished, this, &UpdateChecker::onReplyFinished);
}

void UpdateChecker::onReplyFinished()
{
    QNetworkReply *reply = m_reply;
    m_reply = nullptr;
    reply->deleteLater();

    UpdateResult result;
    const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (httpStatus == 404) {
        // GitHub answers 404 for /releases/latest until a first release is published.
        result.status = UpdateResult::Status::NoReleases;
    } else if (reply->error() != QNetworkReply::NoError) {
        result.message = reply->error() == QNetworkReply::OperationCanceledError
                             ? tr("no answer within %1 seconds").arg(kTimeoutMs / 1000)
                             : reply->errorString();
    } else {
        const ReleaseInfo release = parseLatestRelease(reply->readAll());
        if (!release.ok()) {
            result.message = release.error;
        } else {
            result.latestVersion = release.version.toString();
            result.url = release.url;
            const bool newer =
                isNewer(release.version, QVersionNumber::fromString(currentVersion()));
            result.status = newer ? UpdateResult::Status::UpdateAvailable
                                  : UpdateResult::Status::UpToDate;
        }
    }
    emit finished(result);
}
