#include "follower.h"

#include <algorithm>
#include <cmath>

namespace cat {

void Follower::jump(P2 p)
{
    pos = p;
    last = p;
    hasLast = true;
    hasTrail = false;
}

void Follower::step(double dt, const MouseSample &m)
{
    clock += dt;
    cooldown -= dt;
    cue.reset();
    const P2 from = hasLast ? last : m.p;
    last = m.p;
    hasLast = true;
    const double dx = m.p.x - from.x, moved = hypotd(dx, m.p.y - from.y), wasIdle = idle;
    if (moved > 0.5 || m.leftClicks + m.rightClicks + m.otherClicks > 0 || m.scroll != 0)
        idle = 0;
    else
        idle += dt;
    if (idle < wasIdle)
        nextStretch = randomd(12, 17);
    if (idle == 0 || m.typed) {
        if (calm > 0) {
            calmPlayFrom = randomd(11, 14);
            calmPlayFor = randomd(14, 20);
        }
        calm = 0;
    } else {
        calm += dt;
    }
    shrink += ((m.small ? 0.62 : 1) - shrink) * (1 - std::exp(-12 * dt));
    const double k = size * shrink;
    const Act act = anim.act;

    if (dx != 0) {
        if (dx * dirX < 0) {
            if (std::abs(runX) > 14 && clock - runStart < 0.6)
                reversals.emplace_back(clock, std::abs(runX) / std::max(0.01, clock - runStart));
            runX = 0;
            runStart = clock;
        }
        if (runX == 0)
            runStart = clock - dt;
        runX += dx;
        dirX = dx;
    }
    reversals.erase(std::remove_if(reversals.begin(), reversals.end(), [&](const auto &r) { return clock - r.first > 1.3; }),
                    reversals.end());
    std::optional<Act> shake;
    if (reversals.size() >= 5 && cooldown <= 0 && !m.left) {
        double speed = 0;
        for (const auto &r : reversals)
            speed += r.second;
        speed /= double(reversals.size());
        shake = speed > 1100 ? Act::fall : Act::purr;
        reversals.clear();
        cooldown = 3;
    }

    const P2 to{m.p.x - pos.x, m.p.y - pos.y};
    const double dist = hypotd(to.x, to.y);
    const P2 tail = hasTrail ? trail : m.p;
    const double px = m.p.x - tail.x, py = m.p.y - tail.y, leash = hypotd(px, py), reachLeash = 12 * k;
    trail = tail;
    hasTrail = true;
    if (leash > reachLeash) {
        trail = P2(m.p.x - px / leash * reachLeash, m.p.y - py / leash * reachLeash);
        wanted = float(std::atan2(py / 0.62, px));
    } else if (idle > 0.35 && !m.left && act != Act::fall && act != Act::purr) {
        wanted = cosf(wanted) <= 0 ? -2.35f : -0.8f;
    }
    const bool locked = (act == Act::fall || act == Act::purr) && !anim.finished();
    if (!locked) {
        float turn = wrapAngle(wanted - anim.heading);
        if (absf(turn) > 2.2f && sinf(wanted) < 0.4f && sinf(anim.heading + turn / 2) > 0.1f)
            turn -= turn > 0 ? 2 * PI : -2 * PI;
        const float maxTurn = float(dt) * 15;
        const float now = clampf(turn * float(1 - std::exp(-18 * dt)), -maxTurn, maxTurn);
        anim.heading = wrapAngle(anim.heading + now);
        anim.turnRate += (now / float(dt) - anim.turnRate) * float(1 - std::exp(-20 * dt));
    } else {
        anim.turnRate = 0;
    }
    const V2 g = Rig::projectGround(cosf(anim.heading) * 33, sinf(anim.heading) * 33);
    const double ex = m.p.x - g.x * k - pos.x, ey = m.p.y - (g.y * k - 1) - pos.y, err = hypotd(ex, ey);
    double speed = 0;
    gap = dist;
    const double pullIn = locked ? std::max(0.0, 1 - 90 / std::max(err, 1.0)) : 1;
    if (pullIn > 0) {
        const double f = (1 - std::exp(-(m.left ? 22.0 : 11.0) * dt)) * pullIn;
        pos.x += ex * f;
        pos.y += ey * f;
        speed = err * f / dt;
    }
    const double unit = speed / k;
    const double push = (unit - velocity) * (1 - std::exp(-9 * dt));
    velocity += push;
    anim.push = clampf(float(push / dt) / 2200, -1, 1);

    anim.held = m.left || m.right || m.other;
    if (m.leftClicks > 0) {
        downAt = m.p;
        hasDownAt = true;
    }
    if (!m.left) {
        hasDownAt = false;
        dragging = false;
    } else if (hasDownAt && hypotd(m.p.x - downAt.x, m.p.y - downAt.y) > 6) {
        dragging = true;
    }
    scrollIdle = m.scroll != 0 ? 0 : scrollIdle + dt;
    const bool moving = unit > 26 || err > 9 * k;
    auto hit = [&](Act a) {
        anim.play(a, true);
        cue = a;
    };
    if (shake) {
        const Act s = *shake;
        if (s == Act::fall) {
            anim.heading = cosf(anim.heading) <= 0 ? -2.75f : -0.4f;
            wanted = anim.heading;
        }
        hit(s);
    } else if (m.leftClicks > 0) {
        hit(Act::leftPaw);
    } else if (m.rightClicks > 0) {
        hit(Act::rightPaw);
    } else if (m.otherClicks > 0) {
        hit(Act::bothPaws);
    } else if (dragging) {
        anim.play(Act::drag);
    } else if (m.volume) {
        anim.loudness = *m.volume;
        const bool again = act == Act::meow;
        hit(Act::meow);
        if (again)
            anim.step(0.13f);
    } else if (actDuration(act) && !anim.finished() &&
               !(moving && (act == Act::stretch || act == Act::wake) && dist > 70 * k)) {
    } else if (scrollIdle < 0.32 && (std::abs(m.scroll) > 0 || act == Act::roll)) {
        if (act != Act::roll)
            cue = Act::roll;
        anim.play(Act::roll);
    } else if (moving) {
        if (act == Act::sleep && anim.t > 3 && dist < 90 * k)
            anim.play(Act::wake);
        else
            anim.play(unit > (act == Act::run ? 190 : 260) ? Act::run : Act::walk);
    } else if (m.busy) {
        anim.play(Act::loading);
    } else if (act == Act::sleep && idle < 0.1) {
        anim.play(Act::wake);
    } else if (idle > (toy == Plaything::none ? 40 : 80) && allowSleep) {
        anim.play(Act::sleep);
    } else if (toy != Plaything::none && calm > calmPlayFrom) {
        anim.toys = toy;
        if (calm < calmPlayFrom + calmPlayFor) {
            anim.play(Act::play);
        } else {
            calmPlayFrom = calm + randomd(8, 14);
            calmPlayFor = randomd(14, 20);
            anim.play(Act::sit);
        }
    } else if (idle > 6) {
        if (idle > nextStretch) {
            nextStretch = idle + randomd(14, 24);
            anim.play(Act::stretch, true);
        } else {
            anim.play(Act::sit);
        }
    } else {
        anim.play(Act::idle);
    }

    anim.gait = anim.act == Act::run ? float(std::min(3.4, std::max(2.0, unit / 120)))
                                     : float(std::min(2.6, std::max(1.1, unit / 55)));
    if (m.scroll != 0)
        anim.rollSpeed = clampf(float(std::abs(m.scroll)) * 1.1f + 4, 4, 16) * (m.scroll > 0 ? -1 : 1);
    anim.step(float(dt));
}

}
