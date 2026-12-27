#include "toydraw.h"

#include "effects.h"
#include "style.h"

#include <QPainterPath>
#include <QVector>

#include <cmath>

namespace {

QPainterPath ovalPath(float x, float y, float rx, float ry)
{
    QPainterPath p;
    p.addEllipse(QRectF(x - rx, y - ry, 2 * rx, 2 * ry));
    return p;
}

void bowTo(QPainterPath &p, QPointF a, QPointF b, QPointF c)
{
    p.cubicTo(QPointF(a.x() + (b.x() - a.x()) * 2 / 3, a.y() + (b.y() - a.y()) * 2 / 3),
              QPointF(c.x() + (b.x() - c.x()) * 2 / 3, c.y() + (b.y() - c.y()) * 2 / 3), c);
}

QPainterPath arc(float ax, float ay, float bx, float by, float cx, float cy)
{
    QPainterPath p;
    p.moveTo(ax, ay);
    bowTo(p, QPointF(ax, ay), QPointF(bx, by), QPointF(cx, cy));
    return p;
}

QPainterPath curve(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy)
{
    QPainterPath p;
    p.moveTo(ax, ay);
    p.cubicTo(bx, by, cx, cy, dx, dy);
    return p;
}

struct Paint {
    QPainter &g;
    QVector<QPainterPath> paths;

    void edge(const QVector<QPainterPath> &list)
    {
        g.setPen(effects::roundPen(cat::rgb(QStringLiteral("FAFAF7")), 3.6f));
        g.setBrush(Qt::NoBrush);
        for (const auto &p : list)
            g.drawPath(p);
    }
    void fill(const QPainterPath &p, const QString &hex)
    {
        g.setPen(effects::roundPen(QColor(0, 0, 0, 56), 0.7f));
        g.setBrush(cat::rgb(hex));
        g.drawPath(p);
    }
    void line(const QPainterPath &p, const QString &hex, float w, double al = 1)
    {
        g.setPen(effects::roundPen(cat::rgb(hex, al), w));
        g.setBrush(Qt::NoBrush);
        g.drawPath(p);
    }
};

} // namespace

void paintToy(QPainter &g, cat::Plaything toy, float t)
{
    Paint p{g, {}};
    using cat::Plaything;
    switch (toy) {
    case Plaything::mouse: {
        const float wag = cat::sinf(t * 14) * 3, w = 1.2f + cat::absf(cat::cosf(t * 9)) * 3.4f;
        const auto tail = curve(-10, -2, -15, -5, -18, 5 - wag, -23, 1 + wag);
        QPainterPath body;
        body.moveTo(13, -2);
        bowTo(body, QPointF(13, -2), QPointF(8, 11), QPointF(-11, 12));
        bowTo(body, QPointF(-11, 12), QPointF(-11, -4), QPointF(-11, -4));
        body.closeSubpath();
        QPainterPath body2;
        body2.moveTo(-11, -4);
        bowTo(body2, QPointF(-11, -4), QPointF(-9, -6), QPointF(10, -6));
        bowTo(body2, QPointF(10, -6), QPointF(13, -2), QPointF(13, -2));
        body2.closeSubpath();
        QPainterPath key;
        key.moveTo(-3, 6);
        key.lineTo(-3, 10);
        key.addEllipse(QRectF(-3 - w, 10, w, 4.4f));
        key.addEllipse(QRectF(-3, 10, w, 4.4f));
        const auto ear = ovalPath(3.5f, 6, 3.6f, 3.8f);
        p.edge({tail, body, body2, ear, key});
        p.line(tail, QStringLiteral("E58B98"), 1.8f);
        p.line(key, QStringLiteral("D9A02B"), 1.7f);
        p.fill(body, QStringLiteral("9AA6B5"));
        p.fill(body2, QStringLiteral("9AA6B5"));
        p.fill(ear, QStringLiteral("B9C3CF"));
        p.fill(ovalPath(3.7f, 5.8f, 2, 2.2f), QStringLiteral("F0A9B4"));
        p.fill(ovalPath(8, 1.6f, 1.2f, 1.4f), QStringLiteral("1D1D1F"));
        p.fill(ovalPath(13, -1.6f, 1.4f, 1.3f), QStringLiteral("E58B98"));
        break;
    }
    case Plaything::feather: {
        const float f = cat::sinf(t * 11) * 0.06f;
        const float turns[3] = {-0.62f - f, 0.62f + f, 0};
        QVector<QPainterPath> leaves;
        for (int i = 0; i < 3; ++i) {
            const float n = i == 2 ? 19 : 15;
            QPainterPath p;
            p.moveTo(0, 0);
            bowTo(p, QPointF(0, 0), QPointF(-6.5f, -n * 0.35f), QPointF(-4, -n * 0.9f));
            bowTo(p, QPointF(-4, -n * 0.9f), QPointF(0, -n), QPointF(0, -n));
            bowTo(p, QPointF(0, -n), QPointF(4, -n * 0.9f), QPointF(6.5f, -n * 0.35f));
            bowTo(p, QPointF(6.5f, -n * 0.35f), QPointF(0, 0), QPointF(0, 0));
            p.closeSubpath();
            QTransform tr;
            tr.rotate(turns[i] * 57.29578);
            leaves << tr.map(p);
        }
        const auto bead = ovalPath(0, 0, 2.8f, 2.8f);
        QVector<QPainterPath> all = leaves;
        all << bead;
        p.edge(all);
        const char *cols[] = {"37A6A0", "F0A33A", "E0567A"};
        for (int i = 0; i < 3; ++i)
            p.fill(leaves[i], QString::fromLatin1(cols[i]));
        for (const float q : turns) {
            QPainterPath lp;
            lp.moveTo(0, 0);
            lp.lineTo(cat::sinf(q) * 11, -cat::cosf(q) * 11);
            p.line(lp, QStringLiteral("FFFFFF"), 0.9f, 0.7);
        }
        p.fill(bead, QStringLiteral("7A4B2E"));
        break;
    }
    case Plaything::fish: {
        const float w = cat::sinf(t * 13) * 2;
        QPainterPath fin;
        fin.moveTo(-8, 0);
        fin.lineTo(-16.5f, 6.5f + w);
        bowTo(fin, QPointF(-16.5f, 6.5f + w), QPointF(-12.5f, w), QPointF(-16.5f, -6.5f + w));
        fin.closeSubpath();
        QPainterPath body;
        body.moveTo(14, 0);
        bowTo(body, QPointF(14, 0), QPointF(8, 10.5f), QPointF(-4, 9));
        bowTo(body, QPointF(-4, 9), QPointF(-10, 0), QPointF(-10, 0));
        bowTo(body, QPointF(-10, 0), QPointF(-4, -9), QPointF(8, -10.5f));
        bowTo(body, QPointF(8, -10.5f), QPointF(14, 0), QPointF(14, 0));
        body.closeSubpath();
        p.edge({fin, body});
        p.fill(fin, QStringLiteral("F08A4B"));
        p.fill(body, QStringLiteral("4FA9D8"));
        for (const float x : {-4.5f, -0.5f, 3.5f})
            p.line(arc(x, 4.6f, x + 2.6f, 0, x, -4.6f), QStringLiteral("FFFFFF"), 1.2f, 0.75);
        QPainterPath eye;
        eye.moveTo(7.6f, 3);
        eye.lineTo(10, 0.6f);
        eye.moveTo(10, 3);
        eye.lineTo(7.6f, 0.6f);
        p.line(eye, QStringLiteral("1D1D1F"), 1.1f);
        break;
    }
    default: {
        const QString k = QStringLiteral("E5B437");
        const auto o = ovalPath(0, 0, 8.5f, 8.5f);
        const auto end = curve(6, -6, 10, -11, 12, -1, 17, -5);
        p.edge({o, end});
        p.line(end, k, 1.5f);
        p.fill(o, k);
        g.save();
        g.setClipPath(o, Qt::IntersectClip);
        for (const auto &q : {arc(-2, -8, -6, -1, -1, 8), arc(2, -8, -1, -1, 4, 7)})
            p.line(q, QStringLiteral("000000"), 1, 0.25);
        for (const auto &q : {arc(-8, 3, 1, 8, 8, 1), arc(-8, -1, 1, 4, 8, -2), arc(-7, -5, 1, 0, 7, -5)})
            p.line(q, QStringLiteral("FFFFFF"), 1, 0.6);
        g.restore();
        break;
    }
    }
}

void drawToys(QPainter &g, const cat::Animator &a)
{
    const auto s = cat::toyAt(a.toy, a.toyTime);
    const float h = a.heading, k = a.toyShow;
    auto on = [&](const cat::V3 &v) {
        return QPointF(120 + v.x * cat::cosf(h) - v.y * cat::sinf(h),
                       58 + (v.x * cat::sinf(h) + v.y * cat::cosf(h)) * 0.42f + v.z * 0.9075f);
    };
    const QPointF p = on(s.p), low = on(cat::V3(s.p.x, s.p.y, 0));
    const float far = std::max(0.4f, 1 - s.p.z / 90), w = a.toy == cat::Plaything::fish ? 26 : 19;
    g.setPen(Qt::NoPen);
    g.setBrush(QColor(0, 0, 0, int(cat::clamp01(0.15f * k * far) * 255)));
    g.drawEllipse(QRectF(low.x() - w / 2 * far + 2, low.y() - 4, w * far, 6.5f * far));
    if (a.toy == cat::Plaything::feather) {
        const QPointF top(120 + (p.x() - 120) * 0.45f, cat::Rig::CanvasH - 4);
        auto Q = [&](float q) { return QPointF(p.x() + (top.x() - p.x()) * q * q, p.y() + (top.y() - p.y()) * q); };
        for (int i = 0; i < 14; ++i) {
            g.setPen(effects::roundPen(cat::rgb(QStringLiteral("8A6A5A"), cat::clamp01((1 - i / 14.0f) * 0.9f * k)), 1.3f));
            g.drawLine(Q(i / 14.0f), Q((i + 1) / 14.0f));
        }
    }
    if (k < 0.02f)
        return;
    g.save();
    g.translate(p);
    g.scale(double(k * (s.back ? -1 : 1)), double(k));
    g.rotate(double(s.turn * (cat::cosf(h) <= 0 ? -1 : 1)) * 57.29578);
    paintToy(g, a.toy, a.toyTime);
    g.restore();
}

QImage toyPicture(cat::Plaything toy, int px)
{
    QImage image(px, px, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter g(&image);
    g.setRenderHint(QPainter::Antialiasing, true);
    const float scale = px / 38.0f;
    g.translate(0, px);
    g.scale(scale, -scale);
    using cat::Plaything;
    if (toy == Plaything::any) {
        static const Plaything real[] = {Plaything::yarn, Plaything::mouse, Plaything::feather, Plaything::fish};
        for (int i = 0; i < 4; ++i) {
            g.save();
            g.translate(i % 2 == 0 ? 10.3f : 27.7f, i < 2 ? 28 : 9.5f);
            g.scale(0.52, 0.52);
            if (real[i] == Plaything::feather)
                g.translate(0, 9);
            paintToy(g, real[i], 0.1f);
            g.restore();
        }
    } else if (toy == Plaything::none) {
        g.setPen(effects::roundPen(QColor(0, 0, 0, 90), 1.7f));
        g.setBrush(Qt::NoBrush);
        g.drawEllipse(QPointF(19, 19), 9.1, 9.1);
        g.drawLine(QPointF(12.6f, 12.6f), QPointF(25.4f, 25.4f));
    } else {
        g.translate(19 + (toy == Plaything::mouse ? 3 : 0), 19 + (toy == Plaything::feather ? 9 : (toy == Plaything::mouse ? -3 : 0)));
        g.scale(1.05, 1.05);
        paintToy(g, toy, 0.1f);
    }
    g.end();
    return image;
}

QImage yarnImage(int px, double spin, bool red)
{
    QImage image(px, px, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter g(&image);
    g.setRenderHint(QPainter::Antialiasing, true);
    const double s = px / 64.0;
    g.scale(s, s);
    const QColor gold = cat::rgb(red ? QStringLiteral("C23A54") : QStringLiteral("E5B437"));
    const QColor dark = cat::rgb(red ? QStringLiteral("8E2239") : QStringLiteral("B98A1E"));
    g.setPen(Qt::NoPen);
    g.setBrush(QColor(0, 0, 0, 36));
    g.drawEllipse(QPointF(37, 16.5), 17, 5.5);
    const QPainterPath threadCurve = curve(38, 18, 48, 8, 52, 22, 61, 15);
    g.setPen(effects::roundPen(Qt::white, 4.6f));
    g.setBrush(Qt::NoBrush);
    g.drawPath(threadCurve);
    g.setPen(Qt::NoPen);
    g.setBrush(Qt::white);
    g.drawEllipse(QPointF(32, 32), 17.8, 17.8);
    g.setPen(effects::roundPen(gold, 2));
    g.setBrush(Qt::NoBrush);
    g.drawPath(threadCurve);
    g.setPen(Qt::NoPen);
    g.setBrush(gold);
    g.drawEllipse(QPointF(32, 32), 16, 16);
    g.save();
    QPainterPath clip;
    clip.addEllipse(QPointF(32, 32), 15.6, 15.6);
    g.setClipPath(clip);
    const std::pair<float, int> turns[] = {{0.5f, 5}, {-1.0f, 4}, {2.2f, 4}};
    for (const auto &[turn, lines] : turns) {
        g.save();
        g.translate(32, 32);
        g.rotate(double(turn - spin) * 57.29578);
        g.setPen(effects::roundPen(dark, 1.1f));
        for (int i = 0; i < lines; ++i) {
            const float q = 3 + i * 3.2f;
            QPainterPath p;
            p.moveTo(-16, q - 5);
            p.cubicTo(-16 / 3.0f, q + 3, 16 * 0.23f, q + 3.7f, 16 * 0.7f, q - 3);
            g.setBrush(Qt::NoBrush);
            g.drawPath(p);
        }
        g.restore();
    }
    g.restore();
    g.end();
    return image;
}
