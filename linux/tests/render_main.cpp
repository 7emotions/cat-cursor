#include "lang.h"
#include "still.h"

#include <QGuiApplication>
#include <QSurfaceFormat>
#include <QTextStream>
#include <QFileInfo>

int main(int argc, char **argv)
{
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);
    QGuiApplication app(argc, argv);
    Lang::use(QStringLiteral("zh-Hans"));
    QString error;
    const QString out = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("/tmp/catcursor-sheet.png");
    const bool ok = Still::writeSheet(out, &error);
    QTextStream(stdout) << "sheet " << (ok ? "ok" : "failed") << " " << out << " " << error << "\n";
    if (!ok)
        return 1;
    if (argc > 2) {
        const bool icons = Still::writeIcons(QString::fromLocal8Bit(argv[2]), &error);
        QTextStream(stdout) << "icons " << (icons ? "ok" : "failed") << " " << error << "\n";
        if (!icons)
            return 1;
    }
    return 0;
}
