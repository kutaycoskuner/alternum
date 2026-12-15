// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_file_rename.cpp -- tests of core/file_rename.h: name checks, and real renames in a
// temporary folder that is deleted afterwards.

#include "core/file_rename.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

class TestFileRename : public QObject
{
    Q_OBJECT

private slots:
    void acceptsNormalNames();
    void rejectsBadNames_data();
    void rejectsBadNames();
    void renamesFile();
    void keepsUnchangedName();
    void neverOverwrites();
    void changesOnlyCase();
    void reportsMissingFile();
    void badNameLeavesFile();

private:
    /// Creates `name` with a few bytes in `dir`; returns its path.
    static QString makeFile(const QTemporaryDir &dir, const QString &name);
};

QString TestFileRename::makeFile(const QTemporaryDir &dir, const QString &name)
{
    const QString path = dir.filePath(name);
    QFile file(path);
    if (file.open(QIODevice::WriteOnly))
        file.write(name.toUtf8());
    return path;
}

void TestFileRename::acceptsNormalNames()
{
    QVERIFY(fileNameError("photo.jpg").isEmpty());
    QVERIFY(fileNameError("my photo (2).png").isEmpty());
    QVERIFY(fileNameError("console.png").isEmpty());  // starts like CON, but isn't
    QVERIFY(fileNameError("noextension").isEmpty());
}

void TestFileRename::rejectsBadNames_data()
{
    QTest::addColumn<QString>("name");
    QTest::newRow("empty") << QString("");
    QTest::newRow("spaces only") << QString("   ");
    QTest::newRow("slash") << QString("a/b.png");
    QTest::newRow("backslash") << QString("a\\b.png");
    QTest::newRow("colon") << QString("a:b.png");
    QTest::newRow("question mark") << QString("what?.png");
    QTest::newRow("quote") << QString("say\"hi\".png");
    QTest::newRow("trailing dot") << QString("name.");
    QTest::newRow("trailing space") << QString("name ");
    QTest::newRow("reserved") << QString("CON");
    QTest::newRow("reserved with extension") << QString("con.txt");
    QTest::newRow("reserved port") << QString("LPT1.png");
    QTest::newRow("too long") << QString(256, 'a');
}

void TestFileRename::rejectsBadNames()
{
    QFETCH(QString, name);
    QVERIFY(!fileNameError(name).isEmpty());
}

void TestFileRename::renamesFile()
{
    QTemporaryDir dir;
    const QString old = makeFile(dir, "a.png");
    const RenameResult result = renameFile(old, "b.png");
    QVERIFY2(result.ok(), qPrintable(result.error));
    QCOMPARE(QFileInfo(result.newPath).fileName(), QString("b.png"));
    QVERIFY(QFileInfo::exists(dir.filePath("b.png")));
    QVERIFY(!QFileInfo::exists(old));
}

void TestFileRename::keepsUnchangedName()
{
    QTemporaryDir dir;
    const QString path = makeFile(dir, "a.png");
    const RenameResult result = renameFile(path, "a.png");
    QVERIFY(result.ok());
    QCOMPARE(result.newPath, path);
}

void TestFileRename::neverOverwrites()
{
    QTemporaryDir dir;
    const QString a = makeFile(dir, "a.png");
    const QString b = makeFile(dir, "b.png");
    const RenameResult result = renameFile(a, "b.png");
    QVERIFY(!result.ok());
    QCOMPARE(result.newPath, a);
    QFile file(b);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("b.png"));  // b's content untouched
    QVERIFY(QFileInfo::exists(a));
}

void TestFileRename::changesOnlyCase()
{
    QTemporaryDir dir;
    const QString old = makeFile(dir, "photo.png");
    const RenameResult result = renameFile(old, "Photo.png");
    QVERIFY2(result.ok(), qPrintable(result.error));
    const QStringList names = QDir(dir.path()).entryList(QDir::Files);
    QCOMPARE(names, QStringList({"Photo.png"}));
}

void TestFileRename::reportsMissingFile()
{
    QTemporaryDir dir;
    QVERIFY(!renameFile(dir.filePath("missing.png"), "b.png").ok());
}

void TestFileRename::badNameLeavesFile()
{
    QTemporaryDir dir;
    const QString path = makeFile(dir, "a.png");
    QVERIFY(!renameFile(path, "b?.png").ok());
    QVERIFY(QFileInfo::exists(path));
}

QTEST_GUILESS_MAIN(TestFileRename)
#include "test_file_rename.moc"
