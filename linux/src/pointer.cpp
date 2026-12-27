#include "pointer.h"

#include "paths.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QProcess>
#include <QSettings>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <unistd.h>

namespace {

const QString kOurs = QStringLiteral("catcursor-");

QString themeFolder(const QString &name)
{
    return QDir::homePath() + QStringLiteral("/.icons/") + name;
}

QString stateFile()
{
    return storeFolder() + QStringLiteral("/pointer-state.ini");
}

bool run(const QString &program, const QStringList &arguments, QString *output = nullptr)
{
    QProcess process;
    if (!output)
        process.setStandardOutputFile(QProcess::nullDevice());
    process.start(program, arguments);
    const bool ok = process.waitForFinished(5000) && process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
    if (output)
        *output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    return ok;
}

QString themeInUse()
{
    QString out;
    if (!run(QStringLiteral("gsettings"), {QStringLiteral("get"), QStringLiteral("org.gnome.desktop.interface"), QStringLiteral("cursor-theme")}, &out))
        return QStringLiteral("Adwaita");
    if (out.size() >= 2 && out.startsWith(u'\'') && out.endsWith(u'\''))
        out = out.mid(1, out.size() - 2);
    return out.isEmpty() ? QStringLiteral("Adwaita") : out;
}

bool setTheme(const QString &name)
{
    return run(QStringLiteral("gsettings"), {QStringLiteral("set"), QStringLiteral("org.gnome.desktop.interface"), QStringLiteral("cursor-theme"),
                                             name});
}

bool writeCursor(const QString &path, bool dot)
{
    static constexpr int sizes[] = {24, 30, 36, 48, 60, 72, 96, 120};
    constexpr quint32 count = sizeof(sizes) / sizeof(sizes[0]), image = 0xfffd0002;
    QByteArray data;
    QDataStream out(&data, QIODevice::WriteOnly);
    out.setByteOrder(QDataStream::LittleEndian);
    out << quint32(0x72756358) << quint32(16) << quint32(0x10000) << count;
    quint32 at = 16 + 12 * count;
    for (int n : sizes) {
        out << image << quint32(n) << at;
        at += 36 + 4 * n * n;
    }
    for (int n : sizes) {
        QImage picture(n, n, QImage::Format_ARGB32_Premultiplied);
        picture.fill(Qt::transparent);
        if (dot) {
            QPainter painter(&picture);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            const double s = n / 24.0, outer = 4.5 * s, inner = outer - 1.5 * s;
            const QPointF middle(n / 2.0, n / 2.0);
            painter.setBrush(Qt::white);
            painter.drawEllipse(middle, outer, outer);
            painter.setBrush(QColor(64, 64, 64));
            painter.drawEllipse(middle, inner, inner);
        }
        out << quint32(36) << image << quint32(n) << quint32(1)
            << quint32(n) << quint32(n) << quint32(n / 2) << quint32(n / 2) << quint32(0);
        for (int y = 0; y < n; ++y) {
            const auto *line = reinterpret_cast<const quint32 *>(picture.constScanLine(y));
            for (int x = 0; x < n; ++x)
                out << line[x];
        }
    }
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

bool switchTheme(const QString &kind)
{
    QString theirs = themeInUse();
    if (theirs.startsWith(kOurs)) {
        pointer::restore();
        theirs = themeInUse();
    }
    if (theirs.isEmpty() || theirs.startsWith(kOurs)) {
        std::fprintf(stderr, "Não consegui trocar a seta; ela continua como estava.\n");
        return false;
    }
    {
        QSettings state(stateFile(), QSettings::IniFormat);
        state.setValue(QStringLiteral("theme"), theirs);
        state.sync();
    }
    const QString name = kOurs + kind;
    if (!pointer::writeTheme(themeFolder(name), theirs, kind) || !setTheme(name)) {
        std::fprintf(stderr, "Não consegui trocar a seta; ela continua como estava.\n");
        pointer::restore();
        return false;
    }
    return true;
}

} // namespace

namespace pointer {

bool writeTheme(const QString &folder, const QString &inherits, const QString &kind)
{
    QDir(folder).removeRecursively();
    const QString cursors = folder + QStringLiteral("/cursors/");
    if (!QDir().mkpath(cursors))
        return false;
    QFile index(folder + QStringLiteral("/index.theme"));
    const QByteArray text = "[Icon Theme]\nName=Cat Cursor\nInherits=" + inherits.toUtf8() + "\n";
    if (!index.open(QIODevice::WriteOnly) || index.write(text) != text.size())
        return false;
    const QList<QStringList> groups = {
        {QStringLiteral("default"), QStringLiteral("left_ptr"), QStringLiteral("arrow"), QStringLiteral("top_left_arrow")},
        {QStringLiteral("progress"), QStringLiteral("left_ptr_watch"), QStringLiteral("half-busy"),
         QStringLiteral("00000000000000020006000e7e9ffc3f"), QStringLiteral("08e8e1c95fe2fc01f976f1e063a24ccd"),
         QStringLiteral("3ecb610c1bf2410f44200f48c40d3599")},
    };
    for (const QStringList &names : groups) {
        if (!writeCursor(cursors + names.first(), kind == QStringLiteral("dot")))
            return false;
        for (const QString &other : names.mid(1)) {
            QFile::remove(cursors + other);
            if (!QFile::link(names.first(), cursors + other))
                return false;
        }
    }
    return true;
}

bool isOurs()
{
    return themeInUse().startsWith(kOurs);
}

void restore()
{
    const QSettings state(stateFile(), QSettings::IniFormat);
    if (themeInUse().startsWith(kOurs)) {
        QString theirs = state.value(QStringLiteral("theme")).toString();
        if (theirs.isEmpty() || theirs.startsWith(kOurs))
            theirs = QStringLiteral("Adwaita");
        if (!setTheme(theirs)) {
            std::fprintf(stderr, "Não consegui voltar ao tema de cursor \"%s\". Tente: catcursor --restore-pointer\n", qPrintable(theirs));
            return;
        }
    }
    QDir(themeFolder(kOurs + QStringLiteral("dot"))).removeRecursively();
    QDir(themeFolder(kOurs + QStringLiteral("none"))).removeRecursively();
    QFile::remove(stateFile());
}

int guard(const QString &kind)
{
    for (int s : {SIGINT, SIGTERM, SIGHUP})
        std::signal(s, SIG_IGN);
    setsid();
    if (!switchTheme(kind))
        return 1;
    bool swapped = true;
    char bytes[64];
    for (;;) {
        const ssize_t got = read(STDIN_FILENO, bytes, sizeof bytes);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        bool wanted = swapped;
        for (ssize_t i = 0; i < got; ++i)
            if (bytes[i] == '0' || bytes[i] == '1')
                wanted = bytes[i] == '1';
        if (wanted == swapped)
            continue;
        if (wanted)
            swapped = switchTheme(kind);
        else {
            restore();
            swapped = false;
        }
    }
    restore();
    return 0;
}

} // namespace pointer

void PointerSwap::start(const QString &kind)
{
    m_guard = std::make_unique<QProcess>();
    m_guard->setProcessChannelMode(QProcess::ForwardedChannels);
    m_guard->start(QCoreApplication::applicationFilePath(), {QStringLiteral("--pointer-guard"), kind});
    m_swapped = true;
}

void PointerSwap::set(bool swapped)
{
    if (!m_guard || swapped == m_swapped)
        return;
    m_swapped = swapped;
    m_guard->write(swapped ? "1\n" : "0\n");
}

PointerSwap::~PointerSwap()
{
    if (!m_guard)
        return;
    m_guard->closeWriteChannel();
    if (!m_guard->waitForFinished(5000))
        (void)m_guard.release();
}
