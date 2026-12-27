#include "volume.h"

#include <QRegularExpression>

#include <cmath>

Volume::Volume(QObject *parent) : QObject(parent)
{
    m_settle.setSingleShot(true);
    m_settle.setInterval(100);
    connect(&m_settle, &QTimer::timeout, this, &Volume::read);
    connect(&m_events, &QProcess::readyReadStandardOutput, this, [this] {
        const QByteArray news = m_events.readAllStandardOutput();
        if ((news.contains("on sink #") || news.contains("on server")) && !m_settle.isActive())
            m_settle.start();
    });
    m_events.start(QStringLiteral("pactl"), {QStringLiteral("subscribe")});
    read();
}

Volume::~Volume()
{
    m_events.disconnect(this);
    if (m_events.state() != QProcess::NotRunning) {
        m_events.terminate();
        m_events.waitForFinished(500);
        if (m_events.state() != QProcess::NotRunning)
            m_events.kill();
    }
}

void Volume::read()
{
    auto *ask = new QProcess(this);
    connect(ask, &QProcess::finished, this, [this, ask](int code) {
        ask->deleteLater();
        const QString out = QString::fromUtf8(ask->readAllStandardOutput());
        if (code != 0)
            return;
        static const QRegularExpression percent(QStringLiteral("(\\d+)%"));
        const auto match = percent.match(out);
        if (!match.hasMatch())
            return;
        const float level = float(match.captured(1).toInt()) / 100.0f;
        const bool news = m_level && std::abs(level - *m_level) > 0.004f;
        m_level = level;
        if (news)
            Q_EMIT changed(level);
    });
    ask->start(QStringLiteral("pactl"), {QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@")});
    auto *mute = new QProcess(this);
    connect(mute, &QProcess::finished, this, [this, mute](int code) {
        mute->deleteLater();
        if (code == 0 && QString::fromUtf8(mute->readAllStandardOutput()).trimmed() == QStringLiteral("yes") && m_level && *m_level != 0.0f) {
            m_level = 0.0f;
            Q_EMIT changed(0.0f);
        }
    });
    mute->start(QStringLiteral("pactl"), {QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@")});
}
