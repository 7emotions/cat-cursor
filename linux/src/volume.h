#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

#include <optional>

class Volume : public QObject
{
    Q_OBJECT
public:
    explicit Volume(QObject *parent = nullptr);
    ~Volume() override;

Q_SIGNALS:
    void changed(float level);

private:
    void read();

    QProcess m_events;
    QTimer m_settle;
    std::optional<float> m_level;
};
