// ----------------------------------------------------------------------------------------
//   author          : Kutay Coskuner
//   ai-contributors : Claude Opus 5.5 (claude-opus-5-5)
//   last update     : 2026-12-15
//   disclaimer      : Provided as is, without warranty of any kind; use at your own risk.
//                     Check outputs before relying on them.
// ----------------------------------------------------------------------------------------
// main.cpp -- starts the alternum image viewer.
//
// Run: alternum [image]

#include "ui/main_window.h"
#include "ui/theme.h"

#include <QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("alternum");
    QApplication::setApplicationVersion(ALTERNUM_VERSION);

    QCommandLineParser parser;
    parser.setApplicationDescription("Image viewer");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("image", "Image file to open.", "[image]");
    parser.process(app);

    theme::apply(app);

    MainWindow window;
    window.show();
    if (const QStringList files = parser.positionalArguments(); !files.isEmpty())
        window.openImage(files.first());

    return app.exec();
}
