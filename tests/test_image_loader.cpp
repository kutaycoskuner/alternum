// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_image_loader.cpp -- tests of core/image_loader.h; creates its own files in a temp folder.

#include "core/image_loader.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TestImageLoader : public QObject
{
    Q_OBJECT

private slots:
    void loadsImage();
    void reportsMissingFile();
    void reportsFileThatIsNoImage();
    void listsPngAsSupported();
    void detectsAnimatedGif();
    void stillImageIsNotAnimated();

private:
    QTemporaryDir m_dir;
};

void TestImageLoader::loadsImage()
{
    const QString path = m_dir.filePath("red.png");
    QImage source(8, 4, QImage::Format_RGB32);
    source.fill(Qt::red);
    QVERIFY(source.save(path));

    const LoadResult result = loadImage(path);

    QVERIFY2(result.ok(), qPrintable(result.error));
    QCOMPARE(result.image.size(), QSize(8, 4));
    QCOMPARE(result.image.pixelColor(0, 0), QColor(Qt::red));
}

void TestImageLoader::reportsMissingFile()
{
    const LoadResult result = loadImage(m_dir.filePath("missing.png"));

    QVERIFY(!result.ok());
    QVERIFY(!result.error.isEmpty());
}

void TestImageLoader::reportsFileThatIsNoImage()
{
    const QString path = m_dir.filePath("text.png");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("this is not an image");
    file.close();

    const LoadResult result = loadImage(path);

    QVERIFY(!result.ok());
    QVERIFY(!result.error.isEmpty());
}

void TestImageLoader::listsPngAsSupported()
{
    QVERIFY(supportedImagePatterns().contains("*.png"));
}

void TestImageLoader::detectsAnimatedGif()
{
    // tests/data/two_frames.gif: 2 x 2 px, a red and a blue frame, made with ImageMagick.
    const LoadResult result = loadImage(QStringLiteral(TEST_DATA_DIR "/two_frames.gif"));

    QVERIFY2(result.ok(), qPrintable(result.error));
    QVERIFY(result.animated);
    QCOMPARE(result.frameCount, 2);
    QCOMPARE(result.image.size(), QSize(2, 2));
}

void TestImageLoader::stillImageIsNotAnimated()
{
    const QString path = m_dir.filePath("still.png");
    QImage source(4, 4, QImage::Format_RGB32);
    source.fill(Qt::green);
    QVERIFY(source.save(path));

    const LoadResult result = loadImage(path);

    QVERIFY2(result.ok(), qPrintable(result.error));
    QVERIFY(!result.animated);
    QCOMPARE(result.frameCount, 1);
}

QTEST_GUILESS_MAIN(TestImageLoader)
#include "test_image_loader.moc"
