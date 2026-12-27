#include "toys.h"

#include "pose.h"

#include <cmath>

namespace cat {

namespace {
void bat(float t, float &side, float &q, bool &high)
{
    const float c = t / 0.75f;
    const int n = int(c);
    side = n % 2 == 0 ? 1 : -1;
    q = frac(c);
    high = n % 5 == 4;
}

void crouch(Pose &p)
{
    p.hip = V3(-11, 0, 18);
    p.chest = V3(6, 0, 30);
    p.head = V3(17, 0, 50);
    p.hipR = 18;
    p.chestR = 14;
    p.headPitch = -0.22f;
    p.fl = V3(19, 7, 5);
    p.fr = V3(19, -7, 5);
    p.hl = V3(-1, 11, 5);
    p.hr = V3(-1, -11, 5);
}
} // namespace

Plaything readToy(const QString &s)
{
    if (s == QStringLiteral("any")) return Plaything::any;
    if (s == QStringLiteral("yarn")) return Plaything::yarn;
    if (s == QStringLiteral("mouse")) return Plaything::mouse;
    if (s == QStringLiteral("feather")) return Plaything::feather;
    if (s == QStringLiteral("fish")) return Plaything::fish;
    if (s == QStringLiteral("none")) return Plaything::none;
    return Plaything::yarn;
}

QString toyName(Plaything p)
{
    switch (p) {
    case Plaything::none: return QStringLiteral("none");
    case Plaything::any: return QStringLiteral("any");
    case Plaything::yarn: return QStringLiteral("yarn");
    case Plaything::mouse: return QStringLiteral("mouse");
    case Plaything::feather: return QStringLiteral("feather");
    case Plaything::fish: return QStringLiteral("fish");
    }
    return QStringLiteral("yarn");
}

Plaything pickToy(Plaything p)
{
    if (p == Plaything::any) {
        static const Plaything real[] = {Plaything::yarn, Plaything::mouse, Plaything::feather, Plaything::fish};
        return real[std::min(3, int(randomd(0, 4)))];
    }
    return p == Plaything::none ? Plaything::yarn : p;
}

Spot toyAt(Plaything toy, float t)
{
    Spot s;
    switch (toy) {
    case Plaything::mouse: {
        const float u = std::fmod(t, 5.6f);
        const float g = 2 * PI * smooth(u / 2.8f);
        s.p = V3(48 + 7 * sinf(2 * g), 22 * sinf(g), 5);
        s.back = u < 2.8f && cosf(g) < 0;
        if (u > 3.1f && u < 4.6f) {
            s.p.y = sinf(t * 42) * 0.7f;
            s.turn = sinf(t * 31) * 0.05f;
        }
        break;
    }
    case Plaything::feather:
        s.p = V3(37 + 3 * sinf(t * 2.3f), 15 * sinf(t * 1.9f), 47 + 9 * sinf(t * 3.1f));
        s.turn = 0.45f * sinf(t * 1.9f + 1.2f) + 0.12f * sinf(t * 9);
        break;
    case Plaything::fish: {
        const float u = std::fmod(t, 6.4f);
        const V3 floor(42, 0, 6), held(-1, 0, 53);
        if (u < 2.1f) {
            const float q = frac(u / 0.7f), hop = 4 * q * (1 - q);
            s.p = floor + V3(0, 0, 13 * hop);
            s.turn = sinf(q * 2 * PI) * 0.5f;
        } else if (u < 5.4f) {
            const float k = smooth((u - 2.1f) / 0.4f);
            s.p = V3::mix(floor, held, k) + V3(0, sinf(t * 15) * 0.8f * k, sinf(t * 15) * 1.2f * k + 10 * sinf(k * PI));
            s.turn = k * (0.25f + sinf(t * 15) * 0.09f);
        } else {
            const float k = smooth((u - 5.4f) / 0.5f);
            s.p = V3::mix(held, floor, k) + V3(0, 0, 10 * sinf(k * PI));
            s.turn = (1 - k) * 0.25f;
        }
        break;
    }
    default: {
        float a = 1, q = 0;
        bool high = false;
        bat(t, a, q, high);
        const float e = 1 - (1 - q) * (1 - q);
        s.p = V3(42, a * 12 * (1 - 2 * e), 8.5f + (high ? 34 : 4) * 4 * q * (1 - q));
        s.turn = -s.p.y / 8.5f;
        break;
    }
    }
    return s;
}

void toyPose(Plaything toy, Pose &p, float t)
{
    const Spot at = toyAt(toy, t);
    const float y = at.p.y, z = at.p.z;
    p.tailBase = V3(-13, 0, -4);
    p.tailUp = 0.35f;
    p.tailCurl = 0.1f;
    p.tailSide = sinf(t * 5) * 0.6f;
    p.tailSideCurl = sinf(t * 5 - 0.9f) * 0.12f;
    switch (toy) {
    case Plaything::mouse: {
        const float u = std::fmod(t, 5.6f);
        p.tailBase = V3(-11, 0, 5);
        p.tailUp = 1;
        if (u < 2.8f) {
            const float w = u > 1.7f ? 1 : 0.3f;
            p.hip = V3(-15, sinf(t * 17) * 2.6f * w, 33);
            p.chest = V3(9, 0, 20);
            p.head = V3(20, y * 0.22f, 35);
            p.headPitch = -0.12f;
            p.headYaw = y * 0.034f;
            p.fl = V3(25, 6, 5);
            p.fr = V3(25, -6, 5);
            p.tailSide = sinf(t * 9) * 0.5f;
        } else if (u < 3.1f) {
            p.lift = 15 * sinf((u - 2.8f) / 0.3f * PI);
            p.squash = 0.07f;
            p.hip = V3(-10, 0, 35);
            p.chest = V3(15, 0, 33);
            p.head = V3(28, 0, 49);
            p.headPitch = -0.25f;
            p.fl = V3(36, 6, 20);
            p.fr = V3(36, -6, 20);
        } else if (u < 4.6f) {
            const float b = sinf(t * 12) * 1.3f;
            p.hip = V3(-13, 0, 36);
            p.chest = V3(15, 0, 21);
            p.head = V3(25, 0, 38 + b);
            p.headPitch = -0.3f + b * 0.04f;
            p.headRoll = sinf(t * 6) * 0.12f;
            p.fl = V3(42, 6, 7);
            p.fr = V3(42, -6, 7);
            p.squash = u < 3.25f ? -0.1f : 0;
            p.tailSide = sinf(t * 11) * 0.5f;
        } else {
            p.hip = V3(-14, 0, 28);
            p.chest = V3(6, 0, 29);
            p.head = V3(17, 0, 51);
            p.headRoll = 0.2f;
            p.headPitch = -0.1f;
            p.fl = V3(24, 7, 5);
            p.fr = V3(20, -7, 5);
        }
        break;
    }
    case Plaything::feather: {
        const float c = t / 0.7f, q = frac(c);
        const bool jump = int(c) % 4 == 3, left = y > 0;
        p.hip = V3(-9, 0, 18);
        p.chest = V3(3, 0, 38);
        p.head = V3(9, y * 0.18f, 63);
        p.hipR = 18;
        p.chestR = 14;
        p.fl = V3(13, 6, 5);
        p.fr = V3(13, -6, 5);
        p.hl = V3(3, 11, 5);
        p.hr = V3(3, -11, 5);
        p.headYaw = y * 0.03f;
        p.headPitch = 0.1f + (z - 47) * 0.02f;
        p.headRoll = y * 0.01f;
        if (jump && q < 0.6f) {
            const float k = sinf(q / 0.6f * PI);
            p.lift = 9 * k;
            p.hip.z += 8 * k;
            p.squash = 0.06f * k;
            p.fl = V3(31, y + 5, z - 8);
            p.fr = V3(31, y - 5, z - 8);
        } else {
            const V3 to = q < 0.45f ? V3(30, y, z - 6 + 6 * cosf(q / 0.45f * PI)) : V3(23, left ? 8 : -8, 27);
            if (left)
                p.fl = to;
            else
                p.fr = to;
        }
        break;
    }
    case Plaything::fish: {
        const float u = std::fmod(t, 6.4f);
        if (u < 2.1f) {
            const float q = frac(u / 0.7f);
            const bool left = int(u / 0.7f) % 2 == 0;
            crouch(p);
            p.head.z += (z - 6) * 0.35f;
            p.headPitch = -0.3f + (z - 6) * 0.025f;
            const V3 paw = q < 0.25f ? V3(38, left ? 3 : -3, 9)
                                     : V3(28, left ? 7 : -7, 5 + 14 * smooth((q - 0.6f) / 0.3f));
            if (left)
                p.fl = paw;
            else
                p.fr = paw;
        } else if (u < 5.4f) {
            const float k = sinf(t * 15) * 6;
            p.rollX = PI * 0.92f;
            p.lift = 2;
            p.hip = V3(-16, 0, 33);
            p.chest = V3(12, 0, 34);
            p.head = V3(31, 0, 33);
            p.headPitch = -0.6f;
            p.headYaw = 0.3f;
            p.fl = V3(13, 9, -4);
            p.fr = V3(13, -9, -4);
            p.hl = V3(-15 + k, 7, -2);
            p.hr = V3(-15 - k, -7, -2);
            p.tailUp = 0;
            p.tailCurl = 0.03f;
            p.tailBase = V3(-13, 0, 0);
        } else {
            crouch(p);
        }
        break;
    }
    default: {
        float a = 1, q = 0;
        bool high = false;
        bat(t, a, q, high);
        crouch(p);
        p.head.y = y * 0.3f;
        p.headYaw = y * 0.035f;
        p.headRoll = -y * 0.008f;
        if (high) {
            p.head.z += (z - 8) * 0.3f;
            p.headPitch += (z - 8) * 0.022f;
        }
        const V3 hit(36, a * (12 - 10 * minf(1, q / 0.25f)), 11);
        const V3 wait(30, -a * 13, 7 + 11 * smooth((q - 0.45f) / 0.3f));
        if (q < 0.35f) {
            if (a > 0)
                p.fl = hit;
            else
                p.fr = hit;
        }
        if (q > 0.45f) {
            if (a > 0)
                p.fr = wait;
            else
                p.fl = wait;
        }
        break;
    }
    }
}

bool toyHappy(Plaything toy, float t)
{
    if (toy == Plaything::mouse) {
        const float u = std::fmod(t, 5.6f);
        return u > 3.2f && u < 4.6f;
    }
    if (toy == Plaything::fish) {
        const float u = std::fmod(t, 6.4f);
        return u > 2.6f && u < 5.3f;
    }
    return false;
}

}
