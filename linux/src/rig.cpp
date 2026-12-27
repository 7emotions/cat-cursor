#include "rig.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

namespace cat {

namespace {
constexpr float camS = 0.42f, camC = 0.9075f;

class Builder
{
public:
    Builder(const Pose &pose, float heading)
        : m_pose(pose), ch(cosf(heading)), sh(sinf(heading)), cx(cosf(pose.rollX)), sx(sinf(pose.rollX)),
          cy(cosf(pose.rollY)), sy(sinf(pose.rollY)),
          rolling(absf(pose.rollX) > 0.01f || absf(pose.rollY) > 0.01f)
    {
    }

    RigFrame run(const Style &s, EyeMode eyes, float spinner, float time, float shadow)
    {
        const Pose &pose = m_pose;
        const V3 axis = (pose.chest - pose.hip).unit();
        const V3 dorsal = (V3(-axis.z, 0, axis.x) + V3(0, 0, 0.001f)).unit();
        const float hr = pose.hipR * s.chub, cr = pose.chestR * s.chub;
        add(pose.hip, hr, pose.chest, cr, Part::body, 0, dorsal);

        const float cyaw = cosf(pose.headYaw), syaw = sinf(pose.headYaw);
        const float cp = cosf(pose.headPitch), sp = sinf(pose.headPitch);
        const float cr2 = cosf(pose.headRoll), sr = sinf(pose.headRoll);
        F = V3(cyaw * cp, syaw * cp, sp);
        const V3 L0(-syaw, cyaw, 0), U0 = V3::cross(F, L0);
        L = L0 * cr2 + U0 * sr;
        U = U0 * cr2 - L0 * sr;
        hs = s.head * 1.1f;
        const V3 neckEnd = V3::mix(pose.chest, pose.head, 0.6f);
        add(pose.chest, cr * 0.92f, neckEnd, 13 * hs, Part::neck, 9, dorsal);
        const float R = 19 * hs;
        add(H(-1.5f, 0, 2), 18 * hs, H(3, 0, -3), 16 * hs, Part::head, 8, U);
        const bool fox = s.animal == Animal::fox;
        if (fox || s.animal == Animal::dog)
            add(H(8, 0, -6), 10 * hs, H(fox ? 23 : 19, 0, -7), (fox ? 3.2f : 7) * hs, Part::muzzle, 5, U);
        if (s.animal == Animal::bear)
            add(H(8, 0, -6), 9 * hs, H(15, 0, -6), 7 * hs, Part::muzzle, 3, U);

        const float e = s.ears, back = pose.earBack;
        for (const float side : {1.0f, -1.0f}) {
            if (s.animal == Animal::bunny) {
                const float flop = 0.12f + back * 0.7f;
                const V3 mid = H(-3 - 18 * flop, side * 9, 12 + 22 * e);
                const V3 tip = H(-4 - 46 * flop, side * (11 + 6 * flop), 10 + 46 * e * (1 - flop * 0.5f));
                add(H(-1, side * 7, 11), 6, mid, 7.2f, Part::ear, 5, F, 0, 0.5f, side);
                add(mid, 7.2f, tip, 3.6f, Part::ear, 3, F, 0.5f, 1, side);
            } else if (s.animal == Animal::bear) {
                add(H(-2, side * 12, 12), 7 * e, H(-3 - 4 * back, side * 14, 17), 7 * e, Part::ear, 2, F, 0, 1, side);
            } else if (s.animal == Animal::dog) {
                add(H(-2, side * 13, 12), 6, H(-3 - 6 * back, side * 20, 6), 7.5f * e, Part::ear, 3, F, 0, 0.5f, side);
                add(H(-3 - 6 * back, side * 20, 6), 7.5f * e, H(-2 - 12 * back, side * 21, 6 - 15 * e), 6 * e, Part::ear, 2, F, 0.5f, 1, side);
            } else {
                const float tall = (24 - 6 * back) * e * (1 - pose.tuck * 0.55f);
                const V3 mid = H(-2.5f - 4 * back, side * (11 + 2 * back), 9 + tall * 0.5f);
                const V3 tip = H(-4 - 11 * back, side * (13 + 6 * back), 9 + tall);
                add(H(-2, side * 9, 7), 10.5f, mid, 6.9f, Part::ear, 6, F, 0, 0.5f, side);
                add(mid, 6.9f, tip, 1.5f + pose.tuck * 3, Part::ear, 5, F, 0.5f, 1, side);
            }
        }

        leg(pose.chest + V3(0, 6, -3), pose.fl, true);
        leg(pose.chest + V3(0, -6, -3), pose.fr, true);
        leg(pose.hip + V3(-1, 7, -3), pose.hl, false);
        leg(pose.hip + V3(-1, -7, -3), pose.hr, false);

        V3 tp = pose.hip + pose.tailBase;
        float el = pose.tailUp, sd = pose.tailSide;
        std::vector<V2> tail{flat(pose.hip), flat(tp)};
        if (s.animal == Animal::bunny || s.animal == Animal::bear) {
            const V3 n = pose.hip + V3(-hr * 0.95f, 0, 4);
            add(n, 7 * s.tail, n + V3(-1, 0, 1), 7 * s.tail, s.animal == Animal::bunny ? Part::white : Part::tail, 1);
        } else {
            const int n = 18;
            const float seg = 60 * s.tail * (1 - pose.tuck * 0.55f) / n;
            auto Rad = [&](float t) {
                return 5.2f - 2.2f * t + (s.fluff - 1) * 4.2f * sinf(PI * minf(1, 0.12f + t * 0.86f)) + (t == 0 ? 0.8f : 0);
            };
            for (int i = 0; i < n; ++i) {
                V3 q = tp + V3(-cosf(el) * cosf(sd), cosf(el) * sinf(sd), sinf(el)) * seg;
                if (!rolling)
                    q.z = maxf(q.z, 4.5f);
                const float t0 = float(i) / n, t1 = float(i + 1) / n;
                add(tp, Rad(t0), q, Rad(t1), Part::tail, i == 0 ? 7 : 1.5f, V3(-1, 0, 0), t0, t1);
                tp = q;
                tail.push_back(flat(q));
                const float w = float(i) / (n - 1), share = 7.0f / n * (0.55f + 0.9f * w);
                el += pose.tailCurl * 1.16f * share;
                sd += (pose.tailSideCurl + pose.tailWave * sinf(time * 3.2f - w * 3.4f)) * share;
            }
        }

        if (s.accessory == Accessory::collar || s.accessory == Accessory::bow) {
            const V3 n = V3::mix(pose.chest, pose.head, 0.42f);
            const V3 f = (pose.head - pose.chest).unit();
            const V3 fw = (V3(f.z, 0, -f.x) + V3(0.001f, 0, 0)).unit();
            const float r = 12.6f * maxf(s.chub, hs);
            V3 prev = n + fw * (r * 0.9f);
            for (int i = 1; i <= 10; ++i) {
                const float a = float(i) / 10.0f * 2 * PI;
                const V3 q = n + (fw * (cosf(a) * 0.9f) + V3(0, 1, 0) * sinf(a)) * r;
                add(prev, 2.6f, q, 2.6f, Part::acc, 0);
                prev = q;
            }
            const V3 c = n + fw * (r + 2.5f) - f;
            if (s.accessory == Accessory::collar) {
                add(c - f * 2.5f, 4, c - f * 3, 4, Part::white, 0);
            } else {
                for (const float y : {1.0f, -1.0f})
                    add(c + V3(0, y, 0), 1.6f, c + V3(0, y * 8.5f, 0) + f * 0.5f, 5, Part::acc, 0);
                add(c + fw * 2, 2.6f, c + fw * 2, 2.5f, Part::white, 0);
            }
        } else if (s.accessory == Accessory::santa) {
            const float tilt = sinf(time * 2) * 2;
            V3 prev = H(1, 12.5f, 14.5f);
            for (int i = 1; i <= 10; ++i) {
                const float a = float(i) / 10.0f * 2 * PI;
                const V3 q = H(1 + 10 * -sinf(a), 12.5f * cosf(a), 14.5f);
                add(prev, 3.6f, q, 3.6f, Part::white, 0);
                prev = q;
            }
            add(H(0, 0, 17), 11.5f, H(-5, 4, 33), 5.5f, Part::acc, 0);
            add(H(-5, 4, 33), 5.5f, H(-12, 14 + tilt, 34), 2.6f, Part::acc, 1);
            add(H(-13, 18 + tilt, 30), 4.8f, H(-13, 18 + tilt, 30.1f), 4.8f, Part::white, 0);
        }

        const V3 hc = proj(world(H(1.2f, 0, 0)));
        const V4 fur = vec(s.fur);
        const float lum = fur.x * 0.3f + fur.y * 0.59f + fur.z * 0.11f;
        auto Line = [lum](float x) { return lum < 0.25f ? x + (1 - x) * 0.26f : x * 0.72f; };
        out.u.headC = V4(hc, R);
        out.u.headF = V4(viewDir(F), 0);
        out.u.headL = V4(viewDir(L), 0);
        out.u.headU = V4(viewDir(U), 0);
        out.u.fur = fur;
        out.u.fur2 = vec(s.fur2);
        out.u.eye = vec(s.eye);
        out.u.pupil = vec(s.pupil);
        out.u.outline = vec(s.outline);
        out.u.inner = vec(s.inner);
        out.u.acc = vec(s.accessoryColor);
        out.u.lineC = V4(Line(fur.x), Line(fur.y), Line(fur.z), 1);
        out.u.p1 = V4(float(int(s.pattern)), 3.4f * s.outlineWidth, float(int(eyes)), pose.eyeOpen);
        out.u.p2 = V4(pose.mouth, spinner, s.nose ? 1 : 0, s.eyeSize);
        out.u.p3 = V4(0.17f * shadow, s.pupilSize, float(int(s.animal)), 0);
        out.u.view.z = float(out.prims.size());
        out.u.view.w = time;
        out.head = V2(hc.x, hc.y);
        out.earTop = V2(hc.x, maxf(flat(H(-4, 13, 38)).y, flat(H(-4, -13, 38)).y));
        out.paw = flat(V3::mix(pose.fl, pose.fr, clamp01((pose.fr.x - pose.fl.x) / 12 + 0.5f)) + V3(5, 0, -4));
        out.bones.push_back(tail);
        out.bones.push_back({flat(pose.hip), flat(V3::mix(pose.hip, pose.chest, 0.5f)), flat(pose.chest), flat(neckEnd), flat(pose.head)});
        out.bones.push_back({flat(pose.head), flat(H(-2, 9, 14)), flat(H(-4, 13, 36))});
        out.bones.push_back({flat(pose.head), flat(H(-2, -9, 14)), flat(H(-4, -13, 36))});
        return out;
    }

private:
    V3 rot(V3 v) const
    {
        if (!rolling)
            return v;
        const V3 a(v.x * cy + v.z * sy, v.y, -v.x * sy + v.z * cy);
        return V3(a.x, a.y * cx - a.z * sx, a.y * sx + a.z * cx);
    }

    V3 world(V3 q) const
    {
        constexpr float pivot = 23;
        q.z -= pivot;
        q = rot(q);
        q.z += pivot;
        q.x *= 1 - m_pose.squash * 0.5f;
        q.y *= 1 - m_pose.squash * 0.5f;
        q.z = q.z * (1 + m_pose.squash) + m_pose.lift;
        return V3(q.x * ch - q.y * sh, q.x * sh + q.y * ch, q.z);
    }

    V3 viewDir(V3 d) const
    {
        const V3 q = rot(d);
        const V3 w(q.x * ch - q.y * sh, q.x * sh + q.y * ch, q.z);
        return V3(w.x, w.y * camS + w.z * camC, -w.y * camC + w.z * camS);
    }

    static V3 proj(V3 w) { return V3(w.x + Rig::OriginX, w.y * camS + w.z * camC + Rig::OriginY, -w.y * camC + w.z * camS); }
    static V2 ground(V3 w) { return V2(w.x + w.z * 0.24f + Rig::OriginX, (w.y - w.z * 0.02f) * camS + Rig::OriginY - 1); }
    V2 flat(V3 p) const
    {
        const V3 q = proj(world(p));
        return V2(q.x, q.y);
    }
    V3 H(float f, float l, float u) const { return m_pose.head + (F * f + L * l + U * u) * hs; }

    void add(V3 a, float ra, V3 b, float rb, Part part, float k, std::optional<V3> up = std::nullopt,
             float t0 = 0, float t1 = 1, float side = 0)
    {
        const V3 wa = world(a), wb = world(b);
        const V2 ga = ground(wa), gb = ground(wb);
        const V3 u = up.value_or(V3(0, 0, 1));
        out.prims.push_back(Prim{V4(proj(wa), ra), V4(proj(wb), rb), V4(ga.x, ga.y, gb.x, gb.y),
                                 V4(viewDir(u), k), V4(float(int(part)), t0, t1, side)});
    }

    void leg(V3 root, V3 paw, bool front)
    {
        const V3 knee = V3::mix(root, paw, 0.52f) + V3(front ? -2 : 4, 0, 0);
        const V3 footPos = paw + V3(3.2f, 0, 0);
        add(root, front ? 8 : 9.4f, knee, 6.7f, front ? Part::foreleg : Part::hindleg, 6, std::nullopt, 0, 0.5f);
        add(knee, 6.7f, paw, 6, front ? Part::forelow : Part::hindlow, 4, std::nullopt, 0.5f, 1);
        add(paw, 6.2f, footPos, 6, Part::paw, 2);
        out.bones.push_back({flat(root), flat(knee), flat(paw), flat(footPos)});
    }

    const Pose &m_pose;
    float ch, sh, cx, sx, cy, sy;
    bool rolling;
    V3 F, L, U;
    float hs = 1;
    RigFrame out;
};
} // namespace

RigFrame Rig::build(const Pose &pose, const Style &s, float heading, EyeMode eyes, float spinner, float time, float shadow)
{
    Builder b(pose, heading);
    return b.run(s, eyes, spinner, time, shadow);
}

}
