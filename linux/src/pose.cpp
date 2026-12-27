#include "pose.h"

#include "lang.h"

#include <cmath>

namespace cat {

QString actName(Act a)
{
    switch (a) {
    case Act::idle: return QStringLiteral("idle");
    case Act::walk: return QStringLiteral("walk");
    case Act::run: return QStringLiteral("run");
    case Act::sit: return QStringLiteral("sit");
    case Act::loading: return QStringLiteral("loading");
    case Act::sleep: return QStringLiteral("sleep");
    case Act::wake: return QStringLiteral("wake");
    case Act::leftPaw: return QStringLiteral("leftPaw");
    case Act::rightPaw: return QStringLiteral("rightPaw");
    case Act::bothPaws: return QStringLiteral("bothPaws");
    case Act::drag: return QStringLiteral("drag");
    case Act::fall: return QStringLiteral("fall");
    case Act::purr: return QStringLiteral("purr");
    case Act::stretch: return QStringLiteral("stretch");
    case Act::meow: return QStringLiteral("meow");
    case Act::roll: return QStringLiteral("roll");
    case Act::play: return QStringLiteral("play");
    }
    return QStringLiteral("idle");
}

QString actLabel(Act a)
{
    return Lang::L(QStringLiteral("move.") + actName(a));
}

std::optional<float> actDuration(Act a)
{
    switch (a) {
    case Act::leftPaw:
    case Act::rightPaw: return 0.42f;
    case Act::bothPaws: return 0.5f;
    case Act::fall: return 2.6f;
    case Act::purr: return 2;
    case Act::stretch: return 1.3f;
    case Act::wake: return 0.9f;
    case Act::meow: return 1.1f;
    default: return std::nullopt;
    }
}

Pose restPose()
{
    Pose p;
    p.hip = V3(-17, 0, 33);
    p.chest = V3(11, 0, 34);
    p.head = V3(23, 0, 58);
    p.fl = V3(13, 7, 5);
    p.fr = V3(13, -7, 5);
    p.hl = V3(-20, 7.5f, 5);
    p.hr = V3(-20, -7.5f, 5);
    p.tailBase = V3(-11, 0, 7);
    p.headPitch = 0.24f;
    p.tailUp = 0.98f;
    p.tailCurl = 0.135f;
    p.hipR = 14.5f;
    p.chestR = 13.5f;
    p.eyeOpen = 1;
    p.tailWave = 0.1f;
    return p;
}

namespace {
V3 all(float x) { return V3(x, x, x); }

const Pose &speedPose()
{
    static const Pose p = [] {
        Pose s;
        s.hip = all(1); s.chest = all(1); s.head = all(0.82f);
        s.fl = all(1.5f); s.fr = all(1.5f); s.hl = all(1.5f); s.hr = all(1.5f); s.tailBase = all(1);
        s.headYaw = 0.8f; s.headPitch = 0.8f; s.headRoll = 0.7f; s.earBack = 0.95f;
        s.tailUp = 0.55f; s.tailCurl = 0.42f; s.tailSide = 0.5f; s.tailSideCurl = 0.4f;
        s.rollX = 0.8f; s.rollY = 0.8f; s.lift = 1; s.hipR = 1; s.chestR = 1;
        s.eyeOpen = 2; s.mouth = 1.4f; s.tuck = 1.2f; s.squash = 0.9f; s.tailWave = 0.6f;
        return s;
    }();
    return p;
}

const Pose &calmPose()
{
    static const Pose p = [] {
        Pose s;
        s.hip = all(0.68f); s.chest = all(0.68f); s.head = all(0.55f);
        s.fl = all(1); s.fr = all(1); s.hl = all(1); s.hr = all(1); s.tailBase = all(1);
        s.headYaw = 0.6f; s.headPitch = 0.5f; s.headRoll = 0.5f; s.earBack = 0.35f;
        s.tailUp = 0.75f; s.tailCurl = 0.7f; s.tailSide = 0.5f; s.tailSideCurl = 0.55f;
        s.rollX = 0.8f; s.rollY = 1; s.lift = 0.8f; s.hipR = 0.6f; s.chestR = 0.6f;
        s.eyeOpen = 1; s.mouth = 0.7f; s.tuck = 1; s.squash = 0.34f; s.tailWave = 1;
        return s;
    }();
    return p;
}
} // namespace

void springPose(Pose &a, Pose &v, const Pose &goal, float rate, float dt)
{
    const int steps = std::max(1, int(std::ceil(dt * 240)));
    const float h = dt / steps;
    const Pose &speed = speedPose();
    const Pose &calm = calmPose();
    float *x = reinterpret_cast<float *>(&a);
    float *u = reinterpret_cast<float *>(&v);
    const float *g = reinterpret_cast<const float *>(&goal);
    const float *s = reinterpret_cast<const float *>(&speed);
    const float *c = reinterpret_cast<const float *>(&calm);
    const int count = int(sizeof(Pose) / sizeof(float));
    for (int i = 0; i < count; ++i) {
        const float w = rate * s[i];
        for (int n = 0; n < steps; ++n) {
            u[i] = (u[i] + w * w * h * (g[i] - x[i])) / (1 + 2 * c[i] * w * h);
            x[i] += u[i] * h;
        }
    }
}

Animator::Animator() : pose(restPose()) {}

bool Animator::finished() const
{
    const auto d = actDuration(act);
    return d && t >= *d;
}

void Animator::play(Act a, bool restart)
{
    if (a == act && !restart)
        return;
    if ((act == Act::run && (a == Act::idle || a == Act::walk)) || act == Act::roll)
        motion.squash -= 2.6f;
    else if (a == Act::run)
        motion.squash -= 1.6f;
    else if (a == Act::sit || a == Act::sleep)
        motion.squash -= 1.4f;
    else if (a == Act::meow || a == Act::purr)
        motion.squash += 1.8f;
    else if (a == Act::bothPaws)
        motion.squash += 2.4f;
    else if (a == Act::stretch || a == Act::wake)
        motion.squash += 1;
    act = a;
    t = 0;
    if (a == Act::roll)
        rollAngle = 0;
    if (a == Act::play)
        toy = pickToy(toys);
}

void Animator::seek(float x)
{
    t = x;
    toyTime = x;
    toyShow = act == Act::play ? 1 : 0;
    time = x;
    phase = x * gait;
    rollAngle = x * rollSpeed;
    pose = target();
    motion = Pose{};
}

void Animator::step(float dt)
{
    time += dt;
    if (held && (act == Act::leftPaw || act == Act::rightPaw || act == Act::bothPaws) && t > 0.16f)
        t = 0.16f;
    else
        t += dt;
    if (const auto d = actDuration(act); d && t > *d)
        t = *d;
    if (act == Act::play)
        toyTime = t;
    toyShow += ((act == Act::play ? 1 : 0) - toyShow) * (1 - float(std::exp(-(act == Act::play ? 9 : 16) * dt)));
    phase = frac(phase + gait * dt);
    if (act == Act::roll)
        rollAngle += rollSpeed * dt;
    if (time > blinkAt + 0.16f)
        blinkAt = time + float(randomd(1.8, 4.5));
    if (time > twitchAt + 0.25f)
        twitchAt = time + float(randomd(2.5, 6));
    float rate = 19;
    switch (act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: rate = 46; break;
    case Act::walk: case Act::run: case Act::drag: case Act::roll: rate = 34; break;
    case Act::sleep: case Act::sit: case Act::loading: rate = 11; break;
    case Act::play: rate = 24; break;
    default: break;
    }
    if (act != Act::roll && absf(pose.rollY) > PI) {
        pose.rollY = wrapAngle(pose.rollY);
        motion.rollY = 0;
    }
    const Pose goal = target();
    springPose(pose, motion, goal, rate, minf(dt, 0.05f));
    if (act == Act::roll) {
        pose.rollY = goal.rollY;
        motion.rollY = 0;
    }
    pose.squash = clampf(pose.squash, -0.22f, 0.2f);
    pose.eyeOpen = clamp01(pose.eyeOpen);
    pose.mouth = maxf(0, pose.mouth);
    pose.tuck = clamp01(pose.tuck);
    pose.earBack = clampf(pose.earBack, -0.15f, 1);
    if (act != Act::roll) {
        pose.tailUp = maxf(-0.35f, pose.tailUp);
        pose.tailCurl = maxf(-0.12f, pose.tailCurl);
    }
}

EyeMode Animator::eyes() const
{
    switch (act) {
    case Act::sleep: return t > 0.8f ? EyeMode::closed : EyeMode::open;
    case Act::purr: case Act::meow: return EyeMode::happy;
    case Act::fall: return EyeMode::dizzy;
    case Act::play: return toyHappy(toy, t) ? EyeMode::happy : EyeMode::open;
    case Act::wake: return t < 0.55f ? EyeMode::closed : EyeMode::open;
    case Act::stretch: return t > 0.35f && t < 0.95f ? EyeMode::closed : EyeMode::open;
    default: return EyeMode::open;
    }
}

float Animator::spin() const
{
    if (act == Act::purr)
        return smooth(t / 2) * 2 * PI;
    if (act == Act::fall)
        return smooth(t / 0.8f) * 4 * PI;
    return 0;
}

float Animator::viewSide() const
{
    return cosf(heading) <= 0 ? 1 : -1;
}

V3 Animator::foot(float p, float amp, float lift) const
{
    p = frac(p);
    if (p < 0.55f)
        return V3(amp * (1 - 2 * p / 0.55f), 0, 0);
    const float q = (p - 0.55f) / 0.45f;
    return V3(amp * (-1 + 2 * smooth(q)), 0, lift * sinf(PI * q));
}

Pose Animator::target() const
{
    Pose p = restPose();
    const float breathe = sinf(time * 2.4f);
    switch (act) {
    case Act::idle: case Act::purr: case Act::meow: case Act::leftPaw: case Act::rightPaw: case Act::bothPaws:
        p.head.z += breathe * 0.7f;
        p.chest.z += breathe * 0.4f;
        p.tailUp += sinf(time * 1.7f) * 0.14f;
        p.tailCurl += sinf(time * 1.7f - 0.9f) * 0.1f;
        p.tailSide = sinf(time * 1.1f) * 0.3f;
        break;
    case Act::walk: walk(p); break;
    case Act::run: run(p); break;
    case Act::sit: sit(p); break;
    case Act::play: toyPose(toy, p, t); break;
    case Act::loading:
        sit(p);
        p.headRoll = sinf(time * 2.6f) * 0.2f;
        p.head.y = -sinf(time * 2.6f) * 2.5f;
        break;
    case Act::sleep:
        if (t < 0.45f)
            sit(p);
        else
            loaf(p);
        break;
    case Act::wake:
        if (t < 0.12f)
            loaf(p);
        else if (t < 0.65f)
            bow(p);
        break;
    case Act::stretch:
        if (t < 1.1f) {
            bow(p);
            p.tailUp += sinf(time * 6) * 0.1f;
        }
        break;
    case Act::drag: {
        walk(p);
        const V3 hl = p.hl, hr = p.hr;
        bow(p);
        p.hl = hl;
        p.hr = hr;
        p.hip = V3(-13, 0, 35);
        p.chest = V3(15, 0, 24);
        p.head = V3(25, 0, 41);
        p.fl = V3(32, 5, 7);
        p.fr = V3(32, -5, 7);
        break;
    }
    case Act::roll:
        p.hip = V3(-6, 0, 21);
        p.chest = V3(6, 0, 23);
        p.head = V3(9, 0, 27);
        p.hipR = 18.5f;
        p.chestR = 18;
        p.fl = V3(12, 5, 11);
        p.fr = V3(12, -5, 11);
        p.hl = V3(3, 7, 7);
        p.hr = V3(3, -7, 7);
        p.headPitch = -0.7f;
        p.earBack = 0.8f;
        p.tuck = 1;
        p.tailBase = V3(-13, 0, -4);
        p.tailUp = -1.2f;
        p.tailCurl = 0.62f;
        p.tailWave = 0;
        p.rollY = rollAngle;
        break;
    case Act::fall:
        p.tailUp = 0.5f;
        if (t < 0.8f) {
            run(p);
            p.head.z += 4;
        } else if (t < 2.15f) {
            const float k = sinf(time * 9) * 1.5f;
            p.rollX = PI * 0.9f;
            p.lift = 2;
            p.hip = V3(-16, 0, 33);
            p.chest = V3(12, 0, 34);
            p.head = V3(34, 0, 37);
            p.headPitch = -0.85f;
            p.headYaw = 0.35f * viewSide();
            p.fl = V3(14 + k, 8, 1);
            p.fr = V3(10 - k, -8, 1);
            p.hl = V3(-20 - k, 8, 1);
            p.hr = V3(-16 + k, -8, 1);
            p.tailUp = 0;
            p.tailCurl = 0.02f;
        } else {
            loaf(p);
            p.head.z += 8;
        }
        break;
    default: break;
    }

    switch (act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: {
        const bool both = act == Act::bothPaws;
        const float hit = 0.07f;
        if (t < hit) {
            const V3 up(25, 0, 32);
            p.squash = 0.07f;
            if (both) {
                p.lift = 9;
                p.fl = up + V3(4, 6, -6);
                p.fr = up + V3(4, -6, -6);
                p.chest.z += 6;
                p.head += V3(0, 0, 5);
            } else {
                p.chest += V3(0, 0, 4);
                p.head += V3(-2, 0, 4);
                if (act == Act::leftPaw)
                    p.fl = up + V3(0, 7, 0);
                else
                    p.fr = up + V3(0, -7, 0);
            }
        } else if (t < 0.3f) {
            p.chest = V3(16, 0, 26);
            p.head = V3(28, 0, 45);
            p.headPitch = 0.05f;
            if (both || act == Act::leftPaw)
                p.fl = V3(32, 4, 5);
            if (both || act == Act::rightPaw)
                p.fr = V3(32, -4, 5);
            p.tailUp = 1.5f;
            p.squash = both ? -0.12f : -0.07f;
        }
        break;
    }
    case Act::meow: {
        const float k = smooth(t / 0.12f) * (1 - smooth((t - 0.8f) / 0.25f));
        p.squash = 0.07f * k;
        p.headPitch = 0.24f + 0.3f * k;
        p.head.z += 3 * k;
        p.mouth = k;
        p.earBack = 0.35f * k;
        break;
    }
    case Act::purr: {
        p.head.y = sinf(time * 40) * 0.5f;
        p.hip.y = -sinf(time * 40) * 0.5f;
        p.headPitch = 0.22f;
        const float f = phase;
        p.fl += foot(f, 3, 4);
        p.hr += foot(f, 3, 4);
        p.fr += foot(f + 0.5f, 3, 4);
        p.hl += foot(f + 0.5f, 3, 4);
        break;
    }
    default: break;
    }

    const float look = wrapAngle(-PI / 2 - heading);
    switch (act) {
    case Act::sit: case Act::loading: case Act::sleep:
        p.headYaw = maxf(-0.5f, minf(0.5f, look));
        p.tailSide *= viewSide();
        p.tailSideCurl *= viewSide();
        break;
    case Act::idle:
        p.headYaw = maxf(-0.25f, minf(0.25f, look));
        break;
    default: break;
    }
    if (act == Act::idle || act == Act::walk || act == Act::run) {
        const float lean = push * 6, bend = maxf(-1, minf(1, turnRate * 0.09f));
        p.chest.x -= lean * 0.4f;
        p.head.x -= lean;
        p.head.z -= absf(lean) * 0.3f;
        p.hip.z -= maxf(0, -lean) * 0.6f;
        p.earBack += maxf(0, push) * 0.5f;
        p.tailUp -= push * 0.12f;
        p.tailSide -= bend * 0.8f;
        p.tailSideCurl -= bend * 0.05f;
        p.headYaw += bend * 0.35f;
        p.headRoll -= bend * 0.16f;
        p.head.y += bend * 3;
        p.hip.y -= bend * 2;
    }
    if (act == Act::idle || act == Act::sit || act == Act::walk || act == Act::loading || act == Act::play) {
        if (time > blinkAt)
            p.eyeOpen = 0;
        if (time > twitchAt)
            p.earBack += 0.3f;
    }
    return p;
}

void Animator::walk(Pose &p) const
{
    const float a = 11, w = phase * 2 * PI;
    p.fl += foot(phase, a, 8);
    p.hr += foot(phase + 0.08f, a, 7);
    p.fr += foot(phase + 0.5f, a, 8);
    p.hl += foot(phase + 0.58f, a, 7);
    const float bob = sinf(w * 2) * 1.6f;
    p.hip.z += bob;
    p.chest.z -= bob * 0.6f;
    p.head.z -= bob * 0.5f;
    p.head.x += sinf(w * 2 + 0.6f) * 0.9f;
    p.hip.y = sinf(w) * 1.2f;
    p.chest.y = -sinf(w) * 1;
    p.tailUp = 0.95f + sinf(w * 2) * 0.07f;
    p.tailSide = sinf(w) * 0.32f;
    p.tailCurl = 0.15f;
    p.tailWave = 0.14f;
    p.squash = sinf(w * 2 + 0.5f) * 0.022f;
    p.headRoll = sinf(w) * 0.045f;
}

void Animator::run(Pose &p) const
{
    const float w = phase * 2 * PI, s = sinf(w), c = cosf(w);
    p.hip = V3(-18 - s * 4, 0, 29 + c * 4);
    p.chest = V3(12 + s * 4, 0, 30 - c * 3);
    p.head = V3(27 + s * 3, 0, 50 - c * 2.5f);
    p.lift = maxf(0, s) * 7;
    p.fl = V3(14 + s * 20, 6, 5 + maxf(0, c) * 9);
    p.fr = V3(14 + sinf(w - 0.5f) * 20, -6, 5 + maxf(0, cosf(w - 0.5f)) * 9);
    p.hl = V3(-17 - s * 19, 6.5f, 5 + maxf(0, -c) * 7);
    p.hr = V3(-17 - sinf(w - 0.4f) * 19, -6.5f, 5 + maxf(0, -cosf(w - 0.4f)) * 7);
    p.squash = s * 0.05f;
    p.tailUp = 0.6f + c * 0.2f;
    p.tailCurl = 0.07f + s * 0.05f;
    p.tailWave = 0.16f;
    p.earBack = 0.35f;
    p.hipR = 13.5f;
    p.chestR = 12.5f;
}

void Animator::sit(Pose &p) const
{
    const float b = sinf(time * 2.1f);
    p.hip = V3(-8, 0, 17);
    p.chest = V3(4, 0, 38 + b * 0.5f);
    p.head = V3(9, 0, 63 + b * 0.8f);
    p.hipR = 18.5f + b * 0.2f;
    p.chestR = 14.5f;
    p.fl = V3(12, 5, 5);
    p.fr = V3(12, -5, 5);
    p.hl = V3(5, 11, 5);
    p.hr = V3(5, -11, 5);
    p.tailBase = V3(-13, 0, -10);
    p.tailUp = -0.1f;
    p.tailCurl = 0.07f + maxf(0, sinf(time * 1.3f)) * 0.09f;
    p.tailSide = 0.85f + sinf(time * 0.9f) * 0.12f;
    p.tailSideCurl = 0.25f + sinf(time * 0.9f - 0.8f) * 0.07f;
    p.tailWave = 0;
}

void Animator::loaf(Pose &p) const
{
    const float b = sinf(time * 1.6f);
    p.hip = V3(-12, 0, 15 + b * 0.5f);
    p.chest = V3(6, 0, 14);
    p.head = V3(17, 3, 20 + b * 0.5f);
    p.hipR = 16 + b * 0.5f;
    p.chestR = 14;
    p.fl = V3(14, 7, 5);
    p.fr = V3(14, -7, 5);
    p.hl = V3(-6, 11, 5);
    p.hr = V3(-6, -11, 5);
    p.headPitch = 0.1f;
    p.headRoll = 0.13f;
    p.tailBase = V3(-13, 0, -9);
    p.tailUp = 0;
    p.tailCurl = 0;
    p.tailSide = 1;
    p.tailSideCurl = 0.42f;
    p.tailWave = 0;
}

void Animator::bow(Pose &p) const
{
    p.hip = V3(-14, 0, 37);
    p.chest = V3(15, 0, 19);
    p.head = V3(24, 0, 34);
    p.headPitch = 0.2f;
    p.fl = V3(35, 6, 5);
    p.fr = V3(35, -6, 5);
    p.tailUp = 1.2f;
    p.tailCurl = 0.1f;
}

}
