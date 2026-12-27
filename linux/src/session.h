#pragma once

#include "follower.h"
#include "model.h"
#include "overlay.h"
#include "pointer.h"
#include "sounds.h"
#include "volume.h"
#include "x11.h"
#include "yarn.h"

#include <QElapsedTimer>
#include <QHash>
#include <QPointF>
#include <QTimer>

#include <memory>

class QScreen;

class Session : public QObject
{
    Q_OBJECT
public:
    Session(Model *model, X11Backend *x11, Sounds *sounds, QObject *parent = nullptr);
    ~Session() override;

    bool start(QString *error);
    void setStyle(const cat::Style &style) { m_style = style; }
    void configure();
    void throwYarn();
    void putYarnAway();
    bool hasYarn() const { return m_yarn && m_yarn->present(); }

Q_SIGNALS:
    void yarnChanged();

private:
    void tick();
    void cover(QScreen *screen);
    void updatePointer(bool away, qint64 nowMs, const Settings &set);

    Model *m_model;
    X11Backend *m_x11;
    Sounds *m_sounds;
    cat::Follower m_follower;
    cat::Style m_style;
    QHash<QScreen *, Overlay *> m_overlays;
    QTimer m_timer;
    QElapsedTimer m_clock;
    qint64 m_lastNs = 0;
    Volume m_volume;
    std::optional<float> m_volumeChange;
    std::unique_ptr<Yarn> m_yarn;
    std::unique_ptr<PointerSwap> m_swap;
    QString m_pointerApplied;
    qint64 m_lastSwapCheck = 0;
    qint64 m_lastStateCheck = 0;
    qint64 m_lastLeftCheck = 0;
    qint64 m_lastRaise = 0;
    unsigned long m_lastIdle = 0;
    QPointF m_lastPointerPos;
    QPointF m_cursor;
    double m_fade = 1;
    bool m_typing = false;
    bool m_full = false;
    bool m_started = false;
};
