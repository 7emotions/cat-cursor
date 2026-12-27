#version 330 core
struct Prim { vec4 a, b, sh, up, info; };
struct U { vec4 view, headC, headF, headL, headU, fur, fur2, eye, pupil, outline, lineC, inner, acc, p1, p2, p3; };
layout(std140) uniform C0 { U u; };
layout(std140) uniform C1 { Prim pr[100]; };
out vec4 fragColor;

float cross2(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }
float cone(vec2 p, vec2 a, vec2 b, float ra, float rb) {
    vec2 ba = b - a; float l2 = dot(ba, ba), dr = ra - rb;
    if (l2 <= dr * dr + 1e-4) return min(length(p - a) - ra, length(p - b) - rb);
    float l = sqrt(l2); vec2 d = ba / l, q = p - a; vec2 w = vec2(abs(cross2(d, q)), dot(d, q));
    float s = dr / l, c = sqrt(1.0 - s * s), k = dot(w, vec2(-s, c));
    if (k < 0.0) return length(w) - ra;
    if (k > c * l) return length(w - vec2(0.0, l)) - rb;
    return dot(w, vec2(c, s)) - ra;
}
float smin(float a, float b, float k) { if (k < 0.01) return min(a, b); float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
float cover(float d, float aa) { return clamp(0.5 - d / aa, 0.0, 1.0); }
float hash(vec2 p) { return fract(sin(dot(p, vec2(41.3, 289.1))) * 43758.5); }

vec4 shade(vec2 at) {
    float s = u.view.x, aa = 1.3 / s;
    vec2 p = at / s;
    int n = int(u.view.z);
    float D = 1e3, best = -1e4, nearest = 1e3, S = 1e3, dh = 1e3, headZ = -1e4, dl = 1e3, legZ = -1e4;
    float dEar = 1e3, dEar2 = 1e3, contact = 1e3; int win = 0, near = 0; float wt = 0.0, nt = 0.0; vec3 nrm = vec3(0.0, 0.0, 1.0);
    for (int i = 0; i < n; i++) {
        Prim q = pr[i];
        float d = cone(p, q.a.xy, q.b.xy, q.a.w, q.b.w);
        D = smin(D, d, q.up.w);
        vec2 ba = q.b.xy - q.a.xy; float t = clamp(dot(p - q.a.xy, ba) / max(dot(ba, ba), 1e-3), 0.0, 1.0);
        float r = mix(q.a.w, q.b.w, t), z = mix(q.a.z, q.b.z, t);
        int part = int(q.info.x);
        if (d < nearest) { nearest = d; near = i; nt = t; }
        if (d < 0.0) {
            vec2 off = p - mix(q.a.xy, q.b.xy, t); float h = sqrt(max(r * r - dot(off, off), 0.0));
            float zz = z + h;
            if (zz > best) { best = zz; win = i; wt = t; nrm = vec3(off, h) / r; }
        }
        if (part == 2) { if (d < dh) { dh = d; headZ = z; } }
        if ((part == 4 || part == 6) && d > 0.0 && d < dl) { dl = d; legZ = z; }
        if (part == 8) { if (q.info.w > 0.0) dEar = min(dEar, d); else dEar2 = min(dEar2, d); }
        vec2 gy = vec2(1.0, 2.1); float ds = cone(p * gy, q.sh.xy * gy, q.sh.zw * gy, q.a.w * 0.85, q.b.w * 0.85);
        S = smin(S, ds, 6.0); if (part == 7) contact = min(contact, ds);
    }
    if (best < -9e3) { win = near; wt = nt; }
    Prim w = pr[win];
    int part = int(w.info.x), pat = int(u.p1.x);
    float T = mix(w.info.y, w.info.z, wt), dorsal = dot(nrm, w.up.xyz);
    vec3 vF = u.headF.xyz, vL = u.headL.xyz, vU = u.headU.xyz;
    vec2 hq = (p - u.headC.xy) / u.headC.w; float hh = 1.0 - dot(hq, hq);
    vec3 hv = vec3(hq, sqrt(max(hh, 0.0)));
    float f = dot(hv, vF), l = dot(hv, vL), uu = dot(hv, vU);
    bool isHead = part == 2 || part == 12;

    vec3 col = u.fur.rgb; float m = 0.0;
    if (part <= 9 || part == 12) {
        if (pat == 1) {
            float wv = 0.04 * sin(dorsal * 5.0);
            if (part == 0 || part == 1) { float b = abs(fract((T + (part == 1 ? 0.1 : 0.0) + wv) * 3.4) - 0.5) * 2.0; m = smoothstep(0.0, 0.12, b - mix(1.02, 0.60, clamp(dorsal * 0.75 + 0.55, 0.0, 1.0))); }
            else if (part == 9) { float b = abs(fract(T * 5.5) - 0.5) * 2.0; m = smoothstep(0.0, 0.15, b - 0.5); }
            else if (part >= 3 && part <= 6) { float b = abs(fract(T * 4.0 + 0.2) - 0.5) * 2.0; m = smoothstep(0.0, 0.15, b - 0.72) * step(0.2, T); }
            else if (part == 2 && hh > 0.0) {
                float a = max(0.0, 1.0 - smoothstep(0.35, 0.95, uu));
                for (int k = -1; k <= 1; k++) { float len = k == 0 ? 0.30 : 0.42; m = max(m, (1.0 - smoothstep(0.03, 0.065, abs(l - k * 0.2))) * smoothstep(len, len + 0.08, uu)); }
                if (abs(l) > 0.72) m = max(m, 1.0 - smoothstep(0.03, 0.06, min(abs(uu - 0.02), abs(uu + 0.24))));
            }
        } else if (pat == 2) {
            if (part == 0) m = smoothstep(0.12, 0.2, -dorsal - 0.1);
            if (part == 1) m = smoothstep(0.0, 0.1, -dorsal - 0.15);
            if (part == 7) m = 1.0;
            if (part == 4 || part == 6) m = smoothstep(0.72, 0.76, T);
            if (part == 9) m = smoothstep(0.74, 0.76, T);
            if (part == 2 && hh > 0.0 && f > 0.0) m = max(smoothstep(0.0, 0.06, 0.50 - length(vec2(l * 0.95, uu + 0.52))), smoothstep(0.0, 0.03, 0.10 - abs(l) - max(0.0, uu) * 0.12) * step(uu, 0.7) * step(-0.5, uu) * (u.p3.z == 1.0 ? 0.0 : 1.0));
            if (part == 12) m = step(dorsal, 0.25);
        } else if (pat == 3) {
            if (part == 0) m = step(0.42, sin(T * 6.5 + 1.2) * 0.7 + dorsal * 0.75);
            if (part == 2 && hh > 0.0) m = step(0.0, l * 1.1 + uu * 0.55 - 0.28 + 0.06 * sin(uu * 9.0));
            if (part == 8) m = w.info.w > 0.0 ? 1.0 : 0.0;
            if (part == 9) m = step(0.35, T);
            if (part == 5) m = step(T, 0.3);
            if (u.p3.z == 4.0 && part == 8) m = 1.0;
        } else if (pat == 4) {
            if (part >= 7 && part <= 9) m = 1.0;
            if (part == 4 || part == 6) m = smoothstep(0.45, 1.0, T);
            if (part == 2 && hh > 0.0) m = 1.0 - smoothstep(0.45, 0.95, length(vec2(l, uu + 0.22)) + (f < 0.0 ? 1.0 : 0.0));
            if (part == 12) m = 1.0;
        } else if (pat == 5) {
            vec2 g = part == 2 ? vec2(l, uu) * 2.6 + 7.0 : vec2(T * 4.0 + part * 3.1, dorsal * 2.1 + 9.0);
            vec2 c = floor(g), o = fract(g) - 0.5; float r = hash(c);
            m = r > 0.3 ? 1.0 - smoothstep(0.2, 0.28, length(o - (r - 0.5) * 0.3)) : 0.0;
            if (part == 2 && f > 0.3 && uu < 0.25) m = 0.0;
            if (part == 7) m = 0.0;
        }
        col = mix(col, u.fur2.rgb, clamp(m, 0.0, 1.0));
        if (u.p3.z == 1.0 && part == 7) col = u.inner.rgb;
        if (u.p3.z == 3.0 && part == 12) col = u.fur2.rgb;
        if (part == 8 && u.p3.z != 4.0) {
            float d = w.info.w > 0.0 ? dEar : dEar2, low = u.p3.z == 3.0 ? 1.0 : smoothstep(0.12, 0.5, T);
            col = mix(col, u.inner.rgb, cover(d + 2.9, aa * 2.0) * smoothstep(0.15, 0.4, vF.z) * low);
        }
    } else if (part == 10) col = u.acc.rgb * mix(0.86, 1.0, clamp(nrm.y + 0.7, 0.0, 1.0));
    else if (part == 11) col = vec3(0.985, 0.98, 0.96) * mix(0.9, 1.0, clamp(nrm.y + 0.8, 0.0, 1.0));
    if (part == 11 && u.p2.z < 5.0 && u.p3.w == 1.0) col = vec3(0.95, 0.75, 0.25) * mix(0.8, 1.05, clamp(nrm.y + 0.7, 0.0, 1.0));

    col *= mix(vec3(0.945, 0.925, 0.90), vec3(1.0), smoothstep(-3.0, -0.6, (p.y - u.headC.y) / u.headC.w));

    if (!isHead && part != 8 && part < 10 && headZ > best && dh > 0.0) col = mix(col, u.lineC.rgb, cover(abs(dh - 0.5) - 0.3, aa) * 0.85 * smoothstep(0.12, 0.4, vF.z) * smoothstep(-0.35, 0.75, dot(normalize(p - u.headC.xy), normalize(vec2(-vF.x, -0.45)))));
    if (part < 8 && !isHead && legZ + 2.0 > best && dl < 2.0) col = mix(col, u.lineC.rgb, cover(abs(dl - 0.4) - 0.25, aa) * 0.55);

    if (isHead && hh > 0.0 && f > 0.0) {
        float es = 0.245 * u.p2.w, ex = 0.43;
        vec2 e = vec2(abs(l) - ex, uu - 0.03) / es; float fw = max(aa / u.headC.w / es * 1.1 / max(0.3, abs(f)), 0.02);
        if (abs(l) < 1.0) {
            int mode = int(u.p1.z); float open = u.p1.w;
            if (mode == 0 && open < 0.25) mode = 2;
            if (mode == 0) {
                vec2 g = vec2(e.x, e.y / mix(0.4, 1.0, open)); float r = length(g);
                col = mix(col, u.eye.rgb, cover(r - 1.0, fw));
                col = mix(col, u.pupil.rgb, cover(r - u.p3.y, fw));
                float gl = u.p3.y > 0.8 ? 0.24 : 0.15;
                col = mix(col, vec3(1.0), cover(length(g - vec2(-0.24, 0.30)) - gl, fw));
            } else if (mode == 3) {
                float r = length(e), a = atan(e.y, e.x) / 6.28318 * (l > 0.0 ? 1.0 : -1.0);
                float sp = abs(fract(r * 2.1 - a - u.view.w * 1.5) - 0.5) * 2.0;
                col = mix(col, u.eye.rgb, cover(r - 1.05, fw) * smoothstep(0.35, 0.6, sp));
            } else {
                float sg = mode == 1 ? 1.0 : -1.0; vec2 g = vec2(e.x, e.y * sg + 0.45);
                float arc = max(abs(length(g) - 1.0) - 0.17, -(g.y - 0.25));
                vec3 ec = dot(abs(u.eye.rgb - u.fur.rgb), vec3(1.0)) > 0.5 && u.p3.y < 0.8 ? u.eye.rgb : u.pupil.rgb;
                if (dot(abs(ec - u.fur.rgb), vec3(1.0)) < 0.3) ec = u.eye.rgb;
                col = mix(col, ec, cover(arc, fw));
            }
        }
        float fa = aa / u.headC.w * 1.2;
        if (u.p2.x > 0.03) {
            float k = u.p2.x; vec2 g = vec2(l, uu + 0.42);
            float mth = max(length(g / vec2(0.20, 0.30 * k)) - 1.0, (g.y - 0.12 * k) / 0.2) * 0.2;
            col = mix(col, vec3(0.66, 0.13, 0.18), cover(mth, fa));
            col = mix(col, vec3(0.95, 0.50, 0.52), cover(max(mth, (length((g + vec2(0.0, 0.22 * k)) / vec2(0.13, 0.12)) - 1.0) * 0.12), fa));
            float tooth = max(abs(abs(l) - 0.09) - 0.035 * clamp((g.y + 0.02) / (0.12 * k), 0.0, 1.0), -g.y - 0.02);
            col = mix(col, vec3(1.0), cover(max(tooth, mth), fa) * step(0.4, k));
        }
        if (u.p2.y >= 0.0) {
            vec2 g = vec2(l, uu - 0.52); float r = length(g), a = atan(g.x, g.y) / 6.28318;
            float cell = floor(a * 8.0 + 0.5), ca = cell / 8.0 * 6.28318; vec2 c = vec2(sin(ca), cos(ca)) * 0.155;
            float on = fract(cell / 8.0 - u.p2.y);
            vec3 sc = dot(u.fur.rgb, vec3(0.33)) > 0.5 ? vec3(0.1) : vec3(1.0);
            col = mix(col, sc, cover(length(g - c) - 0.036, fa) * mix(0.15, 1.0, on * on) * step(r, 0.3));
        }
    }
    if ((u.p2.z > 0.0 || u.p3.z == 1.0 || u.p3.z == 4.0) && isHead && vF.z > -0.25) {
        float reach = u.p3.z == 1.0 ? 1.34 : (u.p3.z == 4.0 ? 1.36 : (u.p3.z == 3.0 ? 1.12 : 0.97));
        vec2 c = u.headC.xy + (vF.xy * reach - vU.xy * (reach > 1.05 ? 0.24 : 0.26)) * u.headC.w;
        vec2 g = (p - c) / u.headC.w; vec3 nc = reach > 1.05 ? vec3(0.1, 0.07, 0.07) : vec3(0.93, 0.50, 0.55);
        float w2 = (reach > 1.05 ? 0.15 : 0.085) * max(0.55, abs(vF.z)), h2 = reach > 1.05 ? 0.11 : 0.06;
        col = mix(col, nc, cover((length(g / vec2(w2, h2)) - 1.0) * h2, aa / u.headC.w));
    }

    float inside = cover(D, aa), ow = u.p1.y, rim = cover(D - ow, aa);
    float shadow = u.p3.x * (0.85 * smoothstep(9.0, -12.0, S) + 0.75 * smoothstep(8.0, -5.0, contact));
    float halo = 0.10 * smoothstep(ow + 3.5, ow, D);
    vec4 c = vec4(0.0, 0.0, 0.0, max(shadow, halo));
    c = c * (1.0 - rim) + vec4(u.outline.rgb, 1.0) * rim;
    c = c * (1.0 - inside) + vec4(col, 1.0) * inside;
    return c;
}

void main() {
    vec4 c = shade(gl_FragCoord.xy);
    vec3 e = fwidth(c.rgb);
    if (max(e.x, max(e.y, e.z)) < 0.06) {
        fragColor = c;
        return;
    }
    fragColor = (shade(gl_FragCoord.xy + vec2(-0.125, -0.375)) + shade(gl_FragCoord.xy + vec2(0.375, -0.125)) +
                 shade(gl_FragCoord.xy + vec2(-0.375, 0.125)) + shade(gl_FragCoord.xy + vec2(0.125, 0.375))) * 0.25;
}
