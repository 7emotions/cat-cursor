#include "effects.h"

#include "lang.h"
#include "toydraw.h"

#include <QFont>
#include <QFontMetricsF>
#include <QPainterPath>

#include <cmath>

namespace effects {

namespace {
const QColor kWhite = cat::rgb(QStringLiteral("FAFAF7"));

QColor grey(double w, double k)
{
    const int v = int(w * 255);
    return fade(QColor(v, v, v), k);
}

QFont bubbleFont(float pixelSize, const QString &text)
{
    QFont f;
    QStringList families;
    bool cjk = false;
    for (const QChar c : text) {
        const ushort u = c.unicode();
        if ((u >= 0x2E80 && u < 0xA000) || (u >= 0xAC00 && u < 0xD7B0) || (u >= 0xFF00 && u < 0xFFEF)) {
            cjk = true;
            break;
        }
    }
    if (cjk)
        families << Lang::interfaceFont();
    families << QStringLiteral("Comic Sans MS") << QStringLiteral("Comic Neue") << QStringLiteral("Noto Sans")
             << QStringLiteral("DejaVu Sans");
    f.setFamilies(families);
    f.setBold(true);
    f.setPixelSize(std::max(1, int(std::lround(pixelSize))));
    return f;
}

float textWidth(const QString &s, float size)
{
    QPainterPath path;
    path.addText(0, 0, bubbleFont(size, s), s);
    return float(path.boundingRect().width());
}

void drawText(QPainter &g, const QString &s, float x, float y, float size, const QColor &c, const QColor *halo, float tilt)
{
    if (s.isEmpty() || c.alpha() == 0)
        return;
    QPainterPath path;
    path.addText(0, 0, bubbleFont(size, s), s);
    const QRectF b = path.boundingRect();
    g.save();
    g.translate(x, y);
    g.rotate(double(tilt) * 57.29578);
    g.scale(1, -1);
    g.translate(-b.x() - b.width() / 2, -b.y() - b.height() / 2);
    if (halo) {
        QPen pen = roundPen(fade(*halo, c.alphaF() * 0.9), size * 0.2f);
        g.setPen(pen);
        g.setBrush(Qt::NoBrush);
        g.drawPath(path);
    }
    g.setPen(Qt::NoPen);
    g.setBrush(c);
    g.drawPath(path);
    g.restore();
}

void oval(QPainter &g, const QRectF &r, float w, double al)
{
    g.setPen(Qt::NoPen);
    g.setBrush(fade(Qt::white, al));
    g.drawEllipse(r);
    g.setPen(roundPen(grey(0.04, al), w));
    g.setBrush(Qt::NoBrush);
    g.drawEllipse(r);
    if (r.width() > 30) {
        QRectF q = r;
        q.adjust(0.6, 1, -0.6, -1);
        q.translate(1.1, -0.8);
        g.setPen(roundPen(grey(0.04, al), w * 0.55f));
        g.drawEllipse(q);
    }
}

void shape(QPainter &g, const QPainterPath &p, const QColor &c, const QColor &halo)
{
    g.setPen(roundPen(halo, 2.4f));
    g.setBrush(Qt::NoBrush);
    g.drawPath(p);
    g.setPen(Qt::NoPen);
    g.setBrush(c);
    g.drawPath(p);
}

void heart(QPainter &g, float x, float y, float r, const QColor &c, const QColor &halo)
{
    auto Q = [&](float a, float b) { return QPointF(x + a * r, y + b * r); };
    QPainterPath p;
    p.moveTo(Q(0, -0.9f));
    p.cubicTo(Q(-1.5f, 0.1f), Q(-0.8f, 1.25f), Q(0, 0.5f));
    p.cubicTo(Q(0.8f, 1.25f), Q(1.5f, 0.1f), Q(0, -0.9f));
    p.closeSubpath();
    shape(g, p, c, halo);
}

void star(QPainter &g, float x, float y, float r, const QColor &c, const QColor &halo)
{
    QPainterPath p;
    for (int i = 0; i < 10; ++i) {
        const double q = i / 10.0 * 2 * cat::PI + cat::PI / 2;
        const float k = i % 2 == 0 ? r : r * 0.48f;
        const QPointF pt(x + cat::cosf(float(q)) * k, y + cat::sinf(float(q)) * k);
        if (i == 0)
            p.moveTo(pt);
        else
            p.lineTo(pt);
    }
    p.closeSubpath();
    shape(g, p, c, halo);
}

void line(QPainter &g, const QPointF *pts, int n, const QColor &c, float w, const QColor *halo)
{
    if (halo) {
        g.setPen(roundPen(*halo, w + 2.4f));
        g.drawPolyline(pts, n);
    }
    g.setPen(roundPen(c, w));
    g.drawPolyline(pts, n);
}
}

QColor fade(QColor c, double k)
{
    c.setAlpha(int(c.alpha() * cat::clampf(float(k), 0, 1)));
    return c;
}

QPen roundPen(const QColor &c, float w)
{
    QPen p(c, double(w));
    p.setCapStyle(Qt::RoundCap);
    p.setJoinStyle(Qt::RoundJoin);
    return p;
}

bool active(const cat::Animator &a)
{
    using cat::Act;
    return a.toyShow > 0.02f || a.act == Act::leftPaw || a.act == Act::rightPaw || a.act == Act::bothPaws ||
           a.act == Act::sleep || a.act == Act::meow || a.act == Act::purr || a.act == Act::fall;
}

void setup(QPainter &g, int h, float scale, float ox, float oy)
{
    g.setRenderHint(QPainter::Antialiasing, true);
    g.setRenderHint(QPainter::SmoothPixmapTransform, true);
    g.resetTransform();
    g.translate(-double(ox) * scale, double(h) + double(oy) * scale);
    g.scale(double(scale), -double(scale));
}

void draw(QPainter &g, const cat::Animator &a, const cat::RigFrame &f, const cat::Style &s, bool bones)
{
    using cat::Act;
    const float t = a.t, hx = f.head.x, hy = f.head.y, top = f.earTop.y;
    const QColor accent = cat::rgb(s.accent);
    if (a.toyShow > 0.02f)
        drawToys(g, a);
    switch (a.act) {
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: {
        const float k = (t - 0.09f) / 0.3f;
        if (k <= 0 || k >= 1)
            break;
        const double way = std::atan2(double(cat::sinf(a.heading) * 0.42), double(cat::cosf(a.heading)));
        for (int i = -2; i <= 2; ++i) {
            const double q = way + i * 0.5;
            const float r0 = 9 + 7 * k, r1 = r0 + 7 * (1 - k * 0.6f);
            const float ux = float(std::cos(q)), uy = float(std::sin(q)) * 0.75f;
            const QPointF pts[2] = {QPointF(f.paw.x + ux * r0, f.paw.y + uy * r0),
                                    QPointF(f.paw.x + ux * r1, f.paw.y + uy * r1)};
            const QColor halo = fade(kWhite, 0.8 * (1 - k));
            line(g, pts, 2, grey(0.1, 1 - k), 1.7f, &halo);
        }
        break;
    }
    case Act::sleep:
        if (t > 1.2f) {
            for (int i = 0; i < 3; ++i) {
                const float k = std::fmod((t - 1.2f) / 2.7f + i / 3.0f, 1.0f);
                drawText(g, QStringLiteral("Z"), hx + 12 + 17 * k + cat::sinf(k * 7) * 2, top + 2 + 36 * k, 9 + 9 * k,
                         grey(0.15, std::min(1.0f, k * 6) * (1 - k)), &kWhite, 0.15f);
            }
        }
        break;
    case Act::meow: {
        const float pop = std::min(1.0f, t / 0.13f), fadeOut = std::max(0.0f, (t - 0.88f) / 0.22f);
        const float size = (0.62f + 0.5f * a.loudness) * (pop < 1 ? pop * 1.12f : 1) * (1 - fadeOut * 0.35f);
        const double al = 1 - fadeOut;
        if (size <= 0.05f)
            break;
        const float left = cat::cosf(a.heading) > 0.2f ? 1 : -1;
        const float w = std::max(60.0f, textWidth(cat::says(s), 23) + 28), half = w / 2 * size;
        const float x = std::min(std::max(hx + left * 26, half + 4), cat::Rig::CanvasW - half - 4);
        const float y = std::min(top + 24, cat::Rig::CanvasH - 21);
        g.save();
        g.translate(x, y);
        g.scale(size, size);
        for (const auto &d : {std::pair{float(-left * 14), -24.0f}, std::pair{float(-left * 18), -32.0f}}) {
            const float r = d.second == -24.0f ? 4.2f : 2.6f;
            oval(g, QRectF(d.first - r, d.second - r * 0.85f, 2 * r, 1.7f * r), 2, al);
        }
        g.rotate(double(cat::sinf(t * 18) * 0.02f + 0.02f) * 57.3);
        oval(g, QRectF(-w / 2, -17, w, 34), 3, al);
        drawText(g, cat::says(s), 0, 0, 23, grey(0.04, al), nullptr, 0.03f);
        g.restore();
        break;
    }
    case Act::purr: {
        for (int i = 0; i < 4; ++i) {
            const float k = t / 1.5f - i * 0.16f;
            if (k <= 0 || k >= 1)
                continue;
            const float px = hx + (i % 2 == 0 ? 1 : -1) * (17 + i * 4) + cat::sinf(k * 8) * 2;
            heart(g, px, top - 8 + 34 * k, 5.5f + i % 3 * 1.6f, fade(accent, 1 - k * k), fade(kWhite, 1 - k * k));
        }
        const float v = cat::sinf(t * 45);
        for (const int side : {-1, 1}) {
            for (int i = 0; i < 2; ++i) {
                const float x = 120 + side * ((i == 0 ? 46 : 51) + v), c = x + side * 10 / 3.0f;
                QPainterPath p;
                p.moveTo(x, 82);
                p.cubicTo(c, 89.3f, c, 96.7f, x, 104);
                g.setPen(roundPen(grey(0.45, i == 0 ? 0.75 : 0.35), 1.6f));
                g.setBrush(Qt::NoBrush);
                g.drawPath(p);
            }
        }
        break;
    }
    case Act::fall:
        if (t > 0.8f) {
            const double al = std::min(1.0, (t - 0.8) * 5) * std::min(1.0, std::max(0.0, (2.6 - t) * 4));
            for (int i = 0; i < 5; ++i) {
                const double q = i / 5.0 * 2 * cat::PI + t * 4;
                star(g, hx + float(std::cos(q)) * 23, hy + 27 + float(std::sin(q)) * 7, 4.2f - cat::sinf(float(q)),
                     fade(accent, al), fade(kWhite, al));
            }
        }
        break;
    default: break;
    }
    if (!bones)
        return;
    static const char *cols[] = {"E8536B", "4FB3E0", "E8536B", "4FB3E0", "9A6BE8", "E5B437", "62D08C", "62D08C"};
    for (size_t i = 0; i < f.bones.size(); ++i) {
        const QColor col = cat::rgb(QString::fromLatin1(cols[i % 8]));
        const auto &bone = f.bones[i];
        QVector<QPointF> pts;
        for (const auto &p : bone)
            pts << QPointF(p.x, p.y);
        g.setPen(roundPen(col, 1.3f));
        g.setBrush(Qt::NoBrush);
        g.drawPolyline(pts.constData(), pts.size());
        g.setPen(QPen(col, 0.7f));
        for (const auto &q : pts) {
            g.setBrush(Qt::white);
            g.drawEllipse(q, 1.5, 1.5);
            g.setBrush(Qt::NoBrush);
            g.drawEllipse(q, 1.5, 1.5);
        }
    }
}

}
