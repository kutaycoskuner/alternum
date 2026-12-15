// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_folder_images.cpp -- tests of core/folder_images.h; builds its own folder of files.

#include "core/folder_images.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

class TestFolderImages : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void sortsNumbersByValueAndIgnoresCase();
    void skipsFilesThatAreNoImageType();
    void nextAndPreviousWrapAround();
    void noNeighbourForSingleImage();
    void noNeighbourForUnknownPath();

private:
    QString path(const QString &name) const { return m_dir.filePath(name); }
    QStringList names(const QStringList &paths) const;
    static void writePng(const QString &path);

    QTemporaryDir m_dir;
    QTemporaryDir m_single;
};

void TestFolderImages::initTestCase()
{
    QVERIFY(m_dir.isValid());
    for (const char *name : {"img10.png", "img2.png", "img1.png", "IMG3.PNG"})
        writePng(path(name));
    QFile text(path("notes.txt"));
    QVERIFY(text.open(QIODevice::WriteOnly));
    text.write("not an image");

    QVERIFY(m_single.isValid());
    writePng(m_single.filePath("only.png"));
}

void TestFolderImages::sortsNumbersByValueAndIgnoresCase()
{
    QCOMPARE(names(imagesInFolder(path("img1.png"))),
             QStringList({"img1.png", "img2.png", "IMG3.PNG", "img10.png"}));
}

void TestFolderImages::skipsFilesThatAreNoImageType()
{
    QVERIFY(!names(imagesInFolder(path("img1.png"))).contains("notes.txt"));
}

void TestFolderImages::nextAndPreviousWrapAround()
{
    const QStringList images = imagesInFolder(path("img1.png"));

    QCOMPARE(QFileInfo(neighbourImage(images, path("img2.png"), +1)).fileName(), "IMG3.PNG");
    QCOMPARE(QFileInfo(neighbourImage(images, path("img2.png"), -1)).fileName(), "img1.png");
    QCOMPARE(QFileInfo(neighbourImage(images, path("img10.png"), +1)).fileName(), "img1.png");
    QCOMPARE(QFileInfo(neighbourImage(images, path("img1.png"), -1)).fileName(), "img10.png");
}

void TestFolderImages::noNeighbourForSingleImage()
{
    const QString only = m_single.filePath("only.png");
    QVERIFY(neighbourImage(imagesInFolder(only), only, +1).isEmpty());
}

void TestFolderImages::noNeighbourForUnknownPath()
{
    const QStringList images = imagesInFolder(path("img1.png"));
    QVERIFY(neighbourImage(images, path("missing.png"), +1).isEmpty());
}

QStringList TestFolderImages::names(const QStringList &paths) const
{
    QStringList result;
    for (const QString &p : paths)
        result << QFileInfo(p).fileName();
    return result;
}

void TestFolderImages::writePng(const QString &path)
{
    QImage image(2, 2, QImage::Format_RGB32);
    image.fill(Qt::gray);
    // Format named explicitly: the upper-case .PNG suffix must not matter here.
    QVERIFY(image.save(path, "PNG"));
}

QTEST_GUILESS_MAIN(TestFolderImages)
#include "test_folder_images.moc"
