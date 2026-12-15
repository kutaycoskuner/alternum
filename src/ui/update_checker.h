// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// update_checker.h -- asks GitHub for the newest release of this app and compares it with
// the running version. Runs only when check() is called; nothing is sent at startup.
//
// Requires: network access to api.github.com; ALTERNUM_VERSION and ALTERNUM_REPOSITORY
// (set in src/CMakeLists.txt). Releases must be tagged like v1.2.3 to be found.

#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QString>

class QNetworkReply;

struct UpdateResult
{
    enum class Status { UpToDate, UpdateAvailable, NoReleases, Failed };

    Status status = Status::Failed;
    QString latestVersion;  // e.g. "0.13.0"; empty unless a release was read
    QString url;            // the release page; empty unless a release was read
    QString message;        // why it failed; empty otherwise
};

class UpdateChecker : public QObject
{
    Q_OBJECT

public:
    explicit UpdateChecker(QObject *parent = nullptr);

    /// Starts a check; ignored while one is still running. The answer comes as finished().
    void check();
    bool isRunning() const { return !m_reply.isNull(); }

    /// The version this build reports, e.g. "0.12.0".
    static QString currentVersion();

signals:
    void finished(const UpdateResult &result);

private:
    void onReplyFinished();

    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
};
