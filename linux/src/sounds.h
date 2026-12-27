#pragma once

#include "pose.h"
#include "style.h"

#include <QDateTime>
#include <QHash>
#include <QObject>

#include <memory>

class QSoundEffect;

class Sounds : public QObject
{
public:
    explicit Sounds(QObject *parent = nullptr);
    ~Sounds() override;

    void setVolume(double volume);
    void play(cat::Act act, cat::Animal animal);

private:
    QString nameFor(cat::Act act, cat::Animal animal) const;
    QSoundEffect *effect(const QString &name);

    double m_volume = 0.5;
    QHash<QString, QSoundEffect *> m_effects;
    QHash<QString, QDateTime> m_began;
    QHash<QString, QDateTime> m_started;
    int m_playing = 0;
};
