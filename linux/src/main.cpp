#include "app.h"
#include "lang.h"
#include "paths.h"
#include "pointer.h"
#include "still.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFont>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSurfaceFormat>
#include <QTimer>

#include <cstdio>
#include <cstring>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc == 3 && std::strcmp(argv[1], "--pointer-guard") == 0) {
        QCoreApplication core(argc, argv);
        return pointer::guard(QString::fromLocal8Bit(argv[2]));
    }

    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("catcursor"));
    app.setApplicationDisplayName(QStringLiteral("Cat Cursor"));
    app.setDesktopFileName(QStringLiteral("catcursor"));
    app.setQuitOnLastWindowClosed(false);
    Lang::reload();
    Lang::use(QString());

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Cat Cursor for Linux (X11)"));
    parser.addHelpOption();
    parser.addOption({QStringLiteral("background"), QStringLiteral("Start without opening the settings window.")});
    parser.addOption({QStringLiteral("settings"), QStringLiteral("Open the settings window.")});
    parser.addOption({QStringLiteral("style"), QStringLiteral("Style id."), QStringLiteral("id")});
    parser.addOption({QStringLiteral("size"), QStringLiteral("Size, 36 to 150."), QStringLiteral("n")});
    parser.addOption({QStringLiteral("seconds"), QStringLiteral("Quit after this many seconds."), QStringLiteral("n"), QStringLiteral("0")});
    parser.addOption({QStringLiteral("sheet"), QStringLiteral("Write a contact sheet PNG and exit."), QStringLiteral("file")});
    parser.addOption({QStringLiteral("icons"), QStringLiteral("Write application icons into an icons folder and exit."), QStringLiteral("folder")});
    parser.addOption({QStringLiteral("restore-pointer"), QStringLiteral("Restore the desktop cursor theme and exit.")});
    parser.process(app);

    if (parser.isSet(QStringLiteral("icons"))) {
        QString error;
        if (!Still::writeIcons(parser.value(QStringLiteral("icons")), &error)) {
            std::fprintf(stderr, "%s\n", qPrintable(error));
            return 1;
        }
        return 0;
    }
    if (parser.isSet(QStringLiteral("sheet"))) {
        QString error;
        if (Still::writeSheet(parser.value(QStringLiteral("sheet")), &error))
            return 0;
        std::fprintf(stderr, "%s\n", qPrintable(error));
        return 1;
    }
    if (parser.isSet(QStringLiteral("restore-pointer"))) {
        pointer::restore();
        return 0;
    }

    if (!app.platformName().startsWith(QStringLiteral("xcb"))) {
        std::fprintf(stderr, "Cat Cursor (Linux port) needs an X11 session.\n");
        return 1;
    }

    const QString serverName = QStringLiteral("catcursor-") + QString::number(getuid());
    {
        QLocalSocket probe;
        probe.connectToServer(serverName);
        if (probe.waitForConnected(300)) {
            probe.write("show");
            probe.waitForBytesWritten(500);
            std::fprintf(stderr, "Cat Cursor is already running: opening its settings window.\n");
            return 0;
        }
    }

    QLocalServer server;
    QLocalServer::removeServer(serverName);
    if (!server.listen(serverName))
        std::fprintf(stderr, "Could not start the single-instance socket: %s\n", qPrintable(server.errorString()));

    App pet;
    QObject::connect(&server, &QLocalServer::newConnection, &pet, [&server, &pet] {
        while (QLocalSocket *socket = server.nextPendingConnection()) {
            socket->waitForReadyRead(200);
            socket->readAll();
            socket->disconnectFromServer();
            socket->deleteLater();
            pet.showSettings();
        }
    });

    if (parser.isSet(QStringLiteral("style")))
        pet.model().select(parser.value(QStringLiteral("style")));
    if (parser.isSet(QStringLiteral("size"))) {
        const double size = parser.value(QStringLiteral("size")).toDouble();
        pet.model().change([size](Settings &s) { s.size = size; });
    }

    QString error;
    const bool showStudio = parser.isSet(QStringLiteral("settings")) || !parser.isSet(QStringLiteral("background"));
    if (!pet.start(&error, showStudio)) {
        std::fprintf(stderr, "%s\n", qPrintable(error));
        return 1;
    }
    const int seconds = parser.value(QStringLiteral("seconds")).toInt();
    if (seconds > 0) {
        QTimer::singleShot(seconds * 1000, &app, &QCoreApplication::quit);
        std::printf("Will quit in %d seconds.\n", seconds);
    } else {
        std::printf("Running. Toggle with Ctrl+Alt+Shift+C, or quit from the tray menu.\n");
    }
    std::fflush(stdout);
    return app.exec();
}
