// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// test_name_search.cpp -- tests of core/name_search.h; paths only, no files needed.

#include "core/name_search.h"

#include <QTest>

class TestNameSearch : public QObject
{
    Q_OBJECT

private slots:
    void findsByOneWordIgnoringCase();
    void needsEveryWord();
    void emptyQueryReturnsAll();
    void noMatchReturnsNothing();
    void ignoresFolderNames();

private:
    const QStringList m_paths{
        "/pics/my cat.gif",
        "/pics/Cat_beach_2024.jpg",
        "/pics/dog.png",
        "/pics/CATALOG.png",
        "/pics/bird_2024.png",
    };
};

void TestNameSearch::findsByOneWordIgnoringCase()
{
    // Names starting with the word first, then the rest; each group in the input order.
    QCOMPARE(searchByName(m_paths, "cat"),
             QStringList({"/pics/Cat_beach_2024.jpg", "/pics/CATALOG.png", "/pics/my cat.gif"}));
}

void TestNameSearch::needsEveryWord()
{
    QCOMPARE(searchByName(m_paths, "  cat   2024 "), QStringList({"/pics/Cat_beach_2024.jpg"}));
}

void TestNameSearch::emptyQueryReturnsAll()
{
    QCOMPARE(searchByName(m_paths, ""), m_paths);
    QCOMPARE(searchByName(m_paths, "   "), m_paths);
}

void TestNameSearch::noMatchReturnsNothing()
{
    QVERIFY(searchByName(m_paths, "zebra").isEmpty());
}

void TestNameSearch::ignoresFolderNames()
{
    QVERIFY(searchByName({"/cats/dog.png"}, "cat").isEmpty());
}

QTEST_GUILESS_MAIN(TestNameSearch)
#include "test_name_search.moc"
