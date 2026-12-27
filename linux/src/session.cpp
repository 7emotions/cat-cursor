#include "session.h"

#include "still.h"

#include <QCursor>
#include <QGuiApplication>
#include <QScreen>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

Session::Session(Model *model, X11Backend *x11, Sounds *sounds, QObject *parent)
    : QObject(parent), m_model(model), m_x11(x11), m_sounds(sounds)
{
    connect(&m_volume, &Volume::changed, this, [this](float level) { m_volumeChange = level; });
}

Session::~Session()
{
    m_timer.stop();
    m_yarn.reset();
    qDeleteAll(m_overlays);
    m_overlays.clear();
}

void Session::cover(QScreen *screen)
{
    auto *overlay = new Overlay(screen);
    m_overlays.insert(screen, overlay);
}

bool Session::start(QString *error)
{
    Q_UNUSED(error);
    for (QScreen *screen : QGuiApplication::screens())
        cover(screen);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &Session::cover);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this](QScreen *screen) { delete m_overlays.take(screen); });
    m_cursor = QCursor::pos();
    m_follower.jump({m_cursor.x() + 60, -m_cursor.y() + 30});
    m_lastNs = 0;
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &Session::tick);
    m_clock.start();
    m_started = true;
    m_timer.start(8);
    std::printf("Cat Cursor running on X11. Press Ctrl+Alt+Shift+C or use the tray/settings to toggle.\n");
    std::fflush(stdout);
    return true;
}

void Session::configure()
{
    setStyle(m_model->current());
}

void Session::updatePointer(bool away, qint64 nowMs, const Settings &set)
{
    const QString want = (!set.hidePointer || away) ? QStringLiteral("own")
                                                    : ((set.showDot && !m_typing) ? QStringLiteral("dot") : QStringLiteral("none"));
    if (want == QStringLiteral("own")) {
        if (m_swap) {
            m_swap.reset();
        }
        m_pointerApplied.clear();
        return;
    }
    bool needs = want != m_pointerApplied || !m_swap;
    if (!needs && nowMs - m_lastSwapCheck > 5000) {
        m_lastSwapCheck = nowMs;
        if (!pointer::isOurs()) {
            m_swap.reset();
            needs = true;
        }
    }
    if (needs) {
        m_swap.reset();
        m_swap = std::make_unique<PointerSwap>();
        m_swap->start(want);
        m_swap->set(!away);
        m_pointerApplied = want;
        m_lastSwapCheck = nowMs;
    } else if (m_swap) {
        m_swap->set(!away);
    }
}

void Session::tick()
{
    if (!m_started)
        return;
    const qint64 nowNs = m_clock.nsecsElapsed();
    double dt = m_lastNs == 0 ? 1.0 / 60.0 : double(nowNs - m_lastNs) / 1e9;
    m_lastNs = nowNs;
    dt = cat::clampf(float(dt), 0.001f, 0.05f);
    const qint64 nowMs = nowNs / 1000000;

    const Settings &set = m_model->settings();
    m_style = m_model->current();
    m_cursor = QCursor::pos();
    const X11Backend::Buttons btn = m_x11->takeButtons();

    if (nowMs - m_lastStateCheck > 200) {
        m_x11->refreshState();
        m_lastStateCheck = nowMs;
    }
    if (nowMs - m_lastLeftCheck > 2000) {
        m_x11->refreshLeftHanded();
        m_lastLeftCheck = nowMs;
    }

    const unsigned long idle = m_x11->idleMs();
    const bool moved = (m_cursor - m_lastPointerPos).manhattanLength() > 0.5;
    const bool typed = m_x11->idleMsAvailable() && idle < m_lastIdle && !moved &&
                       btn.leftClicks + btn.rightClicks + btn.middleClicks == 0 && btn.scroll == 0;
    m_lastIdle = idle;
    m_lastPointerPos = m_cursor;

    cat::MouseSample m;
    m.p = {m_cursor.x(), -m_cursor.y()};
    m.left = btn.left;
    m.right = btn.right;
    m.other = btn.middle;
    m.leftClicks = btn.leftClicks;
    m.rightClicks = btn.rightClicks;
    m.otherClicks = btn.middleClicks;
    m.scroll = btn.scroll;
    if (m_volumeChange) {
        m.volume = *m_volumeChange;
        m_volumeChange.reset();
    }
    m.typed = typed;
    m_follower.size = set.size / 100.0;
    m_follower.allowSleep = set.naps;
    m_follower.toy = cat::readToy(set.toy);
    const cat::P2 before = m_follower.pos;
    m_follower.step(dt, m);
    if (m_follower.cue)
        m_model->sound(*m_follower.cue);

    if (typed && set.hideTyping && m_follower.idle > 0.3)
        m_typing = true;
    if (m_follower.idle < 0.05 || (m_follower.calm > 30 && m_follower.anim.act == cat::Act::play) || !set.hideTyping)
        m_typing = false;

    const bool away = m_x11->fullscreen();
    m_full = away;
    m_fade += ((m_typing || away ? 0.0 : 1.0) - m_fade) * (1 - std::exp(-10 * dt));
    updatePointer(away, nowMs, set);

    QScreen *screen = QGuiApplication::screenAt(m_cursor.toPoint());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    const double dpr = screen ? screen->devicePixelRatio() : 1.0;
    const QPointF phys(m_cursor.x() * dpr, m_cursor.y() * dpr);
    QList<QRectF> areasPhys;
    for (QScreen *s : QGuiApplication::screens()) {
        const QRect g = s->availableGeometry();
        areasPhys << QRectF(g.x() * dpr, g.y() * dpr, g.width() * dpr, g.height() * dpr);
    }
    if (btn.leftClicks > 0 && m_yarn)
        m_yarn->tryGrab(phys);
    if (m_yarn) {
        const bool had = m_yarn->present();
        m_yarn->step(dt, phys, btn.left, btn.rightClicks > 0, dpr, areasPhys);
        if (had && !m_yarn->present()) {
            m_yarn.reset();
            Q_EMIT yarnChanged();
        }
    }

    QList<Overlay::Sprite> sprites;
    if (m_fade > 0.01 && !away) {
        const double k = set.size / 100.0 * m_follower.shrink;
        const double z = dpr * k;
        const double x0 = m_follower.pos.x * dpr - cat::Rig::OriginX * z;
        const double y0 = -m_follower.pos.y * dpr + cat::Rig::OriginY * z;
        const int left = int(std::floor(x0)), bottom = int(std::ceil(y0));
        const int w = int(std::ceil(cat::Rig::CanvasW * z)) + 1, h = int(std::ceil(cat::Rig::CanvasH * z)) + 1;
        const int top = bottom - h;
        const double ox = (left - x0) / z, oy = (y0 - bottom) / z;
        QImage img(w, h, QImage::Format_RGBA8888_Premultiplied);
        img.fill(Qt::transparent);
        Still::live(img, m_follower.anim, m_style, float(z), float(ox), float(oy), false, sharedRenderer());
        Overlay::Sprite sp;
        sp.image = img;
        sp.rect = QRectF(left / dpr, top / dpr, w / dpr, h / dpr);
        sp.opacity = float(m_fade * set.opacity);
        sprites << sp;
    }
    if (m_yarn && m_yarn->present() && !away) {
        const int n = int(64 * dpr);
        QImage yi = m_yarn->image(m_model->red());
        if (yi.format() != QImage::Format_RGBA8888_Premultiplied)
            yi = yi.convertToFormat(QImage::Format_RGBA8888_Premultiplied);
        const QPointF pos = m_yarn->physicalPosition();
        Overlay::Sprite sp;
        sp.image = yi;
        sp.rect = QRectF((pos.x() - n / 2.0) / dpr, (pos.y() - n / 2.0) / dpr, n / dpr, n / dpr);
        sp.opacity = 1;
        sprites << sp;
    }
    for (Overlay *o : std::as_const(m_overlays))
        o->setSprites(sprites);
    if (nowMs - m_lastRaise > 1000) {
        m_lastRaise = nowMs;
        if (!away) {
            for (Overlay *o : std::as_const(m_overlays))
                o->raiseAbove();
        }
    }

    int wait = 8;
    const bool quiet = m_follower.idle > 1.5 && cat::hypotd(m_follower.pos.x - before.x, m_follower.pos.y - before.y) < 0.05 &&
                       !(m_yarn && m_yarn->moving()) && m_follower.anim.act != cat::Act::play;
    if ((m_follower.anim.act == cat::Act::sleep && m_follower.idle > 45) || m_fade < 0.01)
        wait = 50;
    else if (quiet)
        wait = 26;
    m_timer.start(wait);
}

void Session::throwYarn()
{
    if (m_full)
        return;
    QScreen *screen = QGuiApplication::screenAt(m_cursor.toPoint());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    const double dpr = screen ? screen->devicePixelRatio() : 1.0;
    if (!m_yarn)
        m_yarn = std::make_unique<Yarn>();
    m_yarn->toss(QPointF(m_cursor.x() * dpr, m_cursor.y() * dpr), dpr);
    Q_EMIT yarnChanged();
}

void Session::putYarnAway()
{
    m_yarn.reset();
    Q_EMIT yarnChanged();
}
