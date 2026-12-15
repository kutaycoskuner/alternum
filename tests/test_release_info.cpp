// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_release_info.cpp -- tests of core/release_info.h with hand-written GitHub answers.

#include "core/release_info.h"

#include <QTest>

class TestReleaseInfo : public QObject
{
    Q_OBJECT

private slots:
    void readsTagWithVPrefix();
    void readsTagWithoutPrefix();
    void rejectsTagThatIsNoVersion();
    void rejectsTagWithSuffix();
    void rejectsBrokenJson();
    void comparesVersions();
};

void TestReleaseInfo::readsTagWithVPrefix()
{
    const ReleaseInfo info = parseLatestRelease(
        "{\"tag_name\": \"v0.13.0\", \"html_url\": \"https://example.net/r/v0.13.0\"}");

    QVERIFY2(info.ok(), qPrintable(info.error));
    QCOMPARE(info.version, QVersionNumber(0, 13, 0));
    QCOMPARE(info.url, QString("https://example.net/r/v0.13.0"));
}

void TestReleaseInfo::readsTagWithoutPrefix()
{
    const ReleaseInfo info = parseLatestRelease("{\"tag_name\": \"1.2\"}");

    QVERIFY2(info.ok(), qPrintable(info.error));
    QCOMPARE(info.version, QVersionNumber(1, 2));
}

void TestReleaseInfo::rejectsTagThatIsNoVersion()
{
    QVERIFY(!parseLatestRelease("{\"tag_name\": \"latest\"}").ok());
    QVERIFY(!parseLatestRelease("{\"html_url\": \"https://example.net\"}").ok());
}

void TestReleaseInfo::rejectsTagWithSuffix()
{
    QVERIFY(!parseLatestRelease("{\"tag_name\": \"v1.0-beta\"}").ok());
}

void TestReleaseInfo::rejectsBrokenJson()
{
    QVERIFY(!parseLatestRelease("<html>rate limited</html>").ok());
    QVERIFY(!parseLatestRelease("[]").ok());
}

void TestReleaseInfo::comparesVersions()
{
    QVERIFY(isNewer(QVersionNumber(0, 13, 0), QVersionNumber(0, 12, 0)));
    QVERIFY(isNewer(QVersionNumber(1, 0), QVersionNumber(0, 99, 9)));
    QVERIFY(!isNewer(QVersionNumber(0, 12, 0), QVersionNumber(0, 12, 0)));
    QVERIFY(!isNewer(QVersionNumber(0, 12), QVersionNumber(0, 12, 0)));
    QVERIFY(!isNewer(QVersionNumber(0, 11, 5), QVersionNumber(0, 12, 0)));
}

QTEST_GUILESS_MAIN(TestReleaseInfo)
#include "test_release_info.moc"
