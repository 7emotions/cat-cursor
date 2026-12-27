#include "sounds.h"

#include <QSoundEffect>
#include <QUrl>

#include <algorithm>
#include <utility>

Sounds::Sounds(QObject *parent) : QObject(parent) {}

Sounds::~Sounds()
{
    for (QSoundEffect *e : std::as_const(m_effects))
        delete e;
}

void Sounds::setVolume(double volume)
{
    m_volume = std::clamp(volume, 0.0, 1.0);
    for (QSoundEffect *e : std::as_const(m_effects))
        e->setVolume(float(m_volume));
}

QString Sounds::nameFor(cat::Act act, cat::Animal animal) const
{
    using cat::Act;
    switch (act) {
    case Act::leftPaw: case Act::bothPaws: return QStringLiteral("tap");
    case Act::rightPaw: return QStringLiteral("tap2");
    case Act::roll: return QStringLiteral("roll");
    case Act::purr: return QStringLiteral("purr");
    case Act::fall: return QStringLiteral("fall");
    case Act::meow: return QStringLiteral("voice-") + cat::animalName(animal);
    default: return QString();
    }
}

QSoundEffect *Sounds::effect(const QString &name)
{
    auto it = m_effects.find(name);
    if (it != m_effects.end())
        return it.value();
    auto *e = new QSoundEffect(this);
    e->setSource(QUrl(QStringLiteral("qrc:/sounds/") + name + QStringLiteral(".wav")));
    e->setVolume(float(m_volume));
    e->setLoopCount(1);
    m_effects.insert(name, e);
    return e;
}

void Sounds::play(cat::Act act, cat::Animal animal)
{
    const QString name = nameFor(act, animal);
    if (name.isEmpty())
        return;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (name.startsWith(QStringLiteral("tap"))) {
        auto &last = m_started[name];
        if (last.isValid() && last.msecsTo(now) < 45)
            return;
        last = now;
    } else if (m_began.contains(name) && m_began[name].msecsTo(now) < 450) {
        return;
    }
    if (m_playing >= 6)
        return;
    m_began[name] = now;
    ++m_playing;
    QSoundEffect *e = effect(name);
    if (e->status() == QSoundEffect::Error) {
        --m_playing;
        return;
    }
    QObject::connect(e, &QSoundEffect::playingChanged, this, [this, e] {
        if (!e->isPlaying())
            m_playing = std::max(0, m_playing - 1);
    }, Qt::QueuedConnection);
    e->play();
}
