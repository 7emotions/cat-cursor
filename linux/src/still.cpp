#include "still.h"

#include "effects.h"
#include "lang.h"
#include <QFileInfo>
#include "paths.h"
#include "toydraw.h"

#include <QDir>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainterPath>
#include <QPixmap>

#include <cmath>

Renderer &sharedRenderer()
{
    static Renderer *renderer = new Renderer();
    return *renderer;
}

namespace {
constexpr int kStickerN = 360;

QImage makeSticker(const cat::Style &s)
{
    QImage base(kStickerN, kStickerN, QImage::Format_ARGB32_Premultiplied);
    base.fill(Qt::transparent);
    bool done = false;
    if (!s.imageFile.isEmpty()) {
        const QImage source(storeFolder() + u'/' + QFileInfo(s.imageFile).fileName());
        if (!source.isNull()) {
            QPainter q(&base);
            q.setRenderHint(QPainter::SmoothPixmapTransform, true);
            const QSize target = source.size().scaled(300, 300, Qt::KeepAspectRatio);
            q.drawImage(QRectF((kStickerN - target.width()) / 2.0, (kStickerN - target.height()) / 2.0, target.width(), target.height()), source);
            done = true;
        }
    }
    if (!done) {
        QPainter q(&base);
        q.setRenderHint(QPainter::Antialiasing, true);
        q.setRenderHint(QPainter::TextAntialiasing, true);
        QFont f;
        f.setFamilies({QStringLiteral("Noto Color Emoji"), QStringLiteral("Segoe UI Emoji"), QStringLiteral("Apple Color Emoji"), Lang::interfaceFont()});
        f.setPixelSize(230);
        q.setFont(f);
        q.setPen(Qt::white);
        const QString text = s.emoji.isEmpty() ? QStringLiteral("\U0001F43E") : s.emoji;
        q.drawText(QRectF(0, 0, kStickerN, kStickerN), Qt::AlignCenter, text);
    }
    QImage out(kStickerN, kStickerN, QImage::Format_ARGB32_Premultiplied);
    out.fill(Qt::transparent);
    {
        QImage tinted = base;
        const QColor edge = cat::rgb(s.outline);
        for (int y = 0; y < tinted.height(); ++y) {
            auto *line = reinterpret_cast<QRgb *>(tinted.scanLine(y));
            for (int x = 0; x < tinted.width(); ++x)
                line[x] = qPremultiply(qRgba(edge.red(), edge.green(), edge.blue(), qAlpha(line[x])));
        }
        QPainter g(&out);
        const float width = 10 * s.outlineWidth;
        for (int i = 0; i < 32; ++i) {
            const double q = i / 32.0 * 2 * cat::PI;
            g.drawImage(QPointF(std::cos(q) * width, std::sin(q) * width), tinted);
        }
        g.drawImage(0, 0, base);
    }
    return out;
}

QHash<QString, QImage> &stickerCache()
{
    static QHash<QString, QImage> cache;
    return cache;
}

const QImage &stickerFor(const cat::Style &s)
{
    const QString k = s.emoji + u'|' + s.imageFile + u'|' + s.outline + u'|' + QString::number(double(s.outlineWidth), 'f', 3);
    auto &cache = stickerCache();
    auto it = cache.find(k);
    if (it == cache.end()) {
        if (cache.size() > 30)
            cache.clear();
        it = cache.insert(k, makeSticker(s));
    }
    return it.value();
}

void putSticker(QPainter &g, const cat::Style &s, float x, float y, float w, float h)
{
    g.save();
    g.translate(x, y + h);
    g.scale(1, -1);
    g.setRenderHint(QPainter::SmoothPixmapTransform, true);
    g.drawImage(QRectF(0, 0, w, h), stickerFor(s));
    g.restore();
}

void drawSticker(QPainter &g, const cat::Animator &a, const cat::Style &s)
{
    using cat::Act;
    const double t = a.t, T = a.time, w = a.phase * 2 * cat::PI;
    const double left = cat::cosf(a.heading) <= 0 ? 1 : -1;
    double x = 0, y = 0, rot = 0, sx = 1, sy = 1;
    switch (a.act) {
    case Act::walk: case Act::drag:
        y = std::abs(std::sin(w)) * 9; rot = std::sin(w) * 0.12;
        sy = 1 + std::sin(w * 2) * 0.05; sx = 2 - sy; break;
    case Act::run:
        y = std::abs(std::sin(w)) * 16; rot = left * 0.2 + std::sin(w) * 0.08;
        sy = 1 + std::abs(std::sin(w)) * 0.1; sx = 2 - sy; break;
    case Act::leftPaw: case Act::rightPaw: case Act::bothPaws: {
        const double k = t < 0.07 ? t / 0.07 : std::max(0.0, 1 - (t - 0.07) / 0.3);
        sy = 1 - 0.25 * k; sx = 1 + 0.2 * k; rot = left * 0.18 * k; break;
    }
    case Act::fall:
        rot = t < 0.8 ? t / 0.8 * 4 * cat::PI : cat::PI * 0.5 * left * std::min(1.0, std::max(0.0, (2.6 - t) * 3));
        y = t < 0.8 ? 8 : 0; break;
    case Act::purr:
        rot = std::sin(T * 12) * 0.12; x = std::sin(T * 40) * 0.8; break;
    case Act::roll: rot = a.rollAngle * left; break;
    case Act::sleep: {
        const double k = std::min(1.0, t * 2);
        sy = 1 - 0.28 * k + std::sin(T * 1.6) * 0.03; sx = 1 + 0.14 * k; break;
    }
    case Act::meow:
        sy = 1 + std::sin(std::min(1.0, t) * cat::PI) * 0.14; sx = 2 - sy; break;
    case Act::stretch: case Act::wake:
        sx = 1 + std::sin(std::min(1.0, t) * cat::PI) * 0.22; sy = 2 - sx; break;
    case Act::loading: rot = std::sin(T * 3) * 0.15; break;
    case Act::play:
        rot = left * 0.08 + std::sin(T * 8) * 0.1; y = std::abs(std::sin(T * 4)) * 7;
        sy = 1 + std::sin(T * 8) * 0.05; sx = 2 - sy; break;
    default:
        sy = 1 + std::sin(T * 2.4) * 0.025; sx = 2 - sy; break;
    }
    const float D = 78;
    const bool spin = a.act == Act::roll || a.act == Act::fall;
    const float foot = spin ? 0.5f : (s.imageFile.isEmpty() ? 0.2f : 0.08f);
    g.setPen(Qt::NoPen);
    g.setBrush(QColor(0, 0, 0, 33));
    g.drawEllipse(QRectF(122 - 28 * sx, 50, 60 * sx, 16));
    g.save();
    g.translate(120 + x, 58 + y + (spin ? D * 0.42 : 0));
    g.rotate(rot * 57.29578);
    g.scale(sx, sy);
    putSticker(g, s, -D / 2, -D * foot, D, D);
    g.restore();
}
}

void Still::live(QImage &to, const cat::Animator &a, const cat::Style &s, float scale, float ox, float oy,
                 bool bones, Renderer &renderer)
{
    const bool pic = s.animal == cat::Animal::picture;
    const cat::RigFrame frame = cat::Rig::build(a.pose, s, a.heading + a.spin(), a.eyes(),
                                                a.act == cat::Act::loading ? cat::frac(a.time * 1.1f) : -1, a.time);
    if (pic)
        to.fill(Qt::transparent);
    else
        renderer.draw(frame, to, scale, ox, oy);
    if (!pic && !bones && !effects::active(a))
        return;
    QPainter g(&to);
    effects::setup(g, to.height(), scale, ox, oy);
    if (pic)
        drawSticker(g, a, s);
    effects::draw(g, a, frame, s, bones && !pic);
}

QImage Still::image(const cat::Style &s, cat::Act act, float t, float heading, float scale, const QRectF &crop,
                    float shadow, bool bones, const std::function<void(cat::Pose &)> &tweak)
{
    const QRectF r = crop.isNull() ? QRectF(0, 0, cat::Rig::CanvasW, cat::Rig::CanvasH) : crop;
    const int w = std::max(1, int(r.width() * scale)), h = std::max(1, int(r.height() * scale));
    QImage to(w, h, QImage::Format_ARGB32_Premultiplied);
    to.fill(Qt::transparent);
    cat::Animator a;
    a.heading = heading;
    if (act == cat::Act::walk)
        a.gait = 1.6f;
    else if (act == cat::Act::run)
        a.gait = 2.6f;
    a.play(act);
    a.seek(t);
    if (s.animal == cat::Animal::picture) {
        QPainter g(&to);
        effects::setup(g, h, scale, float(r.x()), float(r.y()));
        putSticker(g, s, 60, 46, 120, 120);
        return to;
    }
    cat::Pose pose = a.pose;
    if (tweak)
        tweak(pose);
    const cat::RigFrame frame = cat::Rig::build(pose, s, heading + a.spin(), a.eyes(),
                                                act == cat::Act::loading ? cat::frac(t) : -1, t, shadow);
    sharedRenderer().draw(frame, to, scale, float(r.x()), float(r.y()));
    QPainter g(&to);
    effects::setup(g, h, scale, float(r.x()), float(r.y()));
    effects::draw(g, a, frame, s, bones);
    return to;
}

QImage Still::head(const cat::Style &s, int px)
{
    const float side = s.animal == cat::Animal::bunny ? 106 : 78;
    if (s.animal == cat::Animal::picture) {
        QImage b(px, px, QImage::Format_ARGB32_Premultiplied);
        b.fill(Qt::transparent);
        QPainter g(&b);
        g.setRenderHint(QPainter::SmoothPixmapTransform, true);
        g.drawImage(QRectF(0, 0, px, px), stickerFor(s));
        return b;
    }
    return image(s, cat::Act::sit, 0, -1.75f, px / side + 0.0001f,
                 QRectF(120 - side / 2, 92, side, side), 0, false, [](cat::Pose &p) {
                     p.headPitch = 0.3f;
                     p.headRoll = 0.1f;
                     p.eyeOpen = 1;
                     p.earBack = 0;
                 });
}

QImage Still::badge(const cat::Style &s, int px)
{
    QImage b(px, px, QImage::Format_ARGB32_Premultiplied);
    b.fill(Qt::transparent);
    QPainter g(&b);
    g.setRenderHint(QPainter::Antialiasing, true);
    g.setRenderHint(QPainter::SmoothPixmapTransform, true);
    g.setPen(Qt::NoPen);
    g.setBrush(cat::rgb(QStringLiteral("D9566D")));
    g.drawEllipse(QRectF(0, 0, px, px));
    const float side = s.animal == cat::Animal::bunny ? 124 : 96, y = s.animal == cat::Animal::bunny ? 78 : 74;
    QPainterPath clip;
    clip.addEllipse(QRectF(0, 0, px, px));
    g.setClipPath(clip);
    if (s.animal == cat::Animal::picture) {
        g.drawImage(QRectF(px * 0.12, px * 0.12, px * 0.76, px * 0.76), stickerFor(s));
    } else {
        const QImage headImg = image(s, cat::Act::sit, 0, -1.75f, px / side + 0.0001f,
                                     QRectF(120 - side / 2, y, side, side), 0, false, [](cat::Pose &p) {
                                         p.headPitch = 0.3f; p.headRoll = 0.1f; p.eyeOpen = 1; p.earBack = 0;
                                         p.tailSide = 0; p.tailUp = 0;
                                     });
        g.drawImage(0, 0, headImg);
    }
    return b;
}

QImage Still::appIcon(const cat::Style &s, int px)
{
    QImage b(px, px, QImage::Format_ARGB32_Premultiplied);
    b.fill(Qt::transparent);
    QPainter g(&b);
    g.setRenderHint(QPainter::Antialiasing, true);
    g.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const float m = px * 0.02f, w = px - 2 * m, r = w * 0.45f;
    QPainterPath path;
    path.addRoundedRect(QRectF(m, m, w, w), r, r);
    QLinearGradient grad(0, 0, 0, px);
    grad.setColorAt(0, cat::rgb(QStringLiteral("DE5F76")));
    grad.setColorAt(1, cat::rgb(QStringLiteral("A92C46")));
    g.fillPath(path, grad);
    g.setClipPath(path);
    if (s.animal == cat::Animal::picture) {
        g.drawImage(QRectF(px * 0.13, px * 0.13, px * 0.74, px * 0.74), stickerFor(s));
    } else {
        const float side = s.animal == cat::Animal::bunny ? 132 : 95;
        const QImage headImg = image(s, cat::Act::sit, 0, -1.85f, px / side + 0.0001f,
                                     QRectF(120 - side / 2, 80, side, side), 0, false, [](cat::Pose &p) {
                                         p.headRoll = 0.1f; p.headPitch = 0.3f; p.tailSide = 0; p.tailUp = 0;
                                         p.eyeOpen = 1; p.earBack = 0;
                                     });
        g.drawImage(0, 0, headImg);
    }
    return b;
}

QImage Still::thumb(const cat::Style &s, int px)
{
    if (s.animal == cat::Animal::picture)
        return image(s, cat::Act::idle, 0, -2.2f, px / 136.0f + 0.0001f, QRectF(52, 40, 136, 136));
    return image(s, cat::Act::idle, 0, -2.2f, px / 142.0f + 0.0001f, QRectF(52, 38, 142, 142));
}

bool Still::writeIcons(const QString &folder, QString *error)
{
    const QImage icon = appIcon(cat::builtins()[0], 256);
    for (const int n : {16, 24, 32, 48, 64, 128, 256}) {
        const QString dir = folder + QStringLiteral("/%1x%1/apps").arg(n);
        if (!QDir().mkpath(dir)) {
            if (error)
                *error = QStringLiteral("Could not create ") + dir;
            return false;
        }
        const QImage scaled = icon.scaled(n, n, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        if (!scaled.save(dir + QStringLiteral("/catcursor.png"), "PNG")) {
            if (error)
                *error = QStringLiteral("Could not write icon into ") + dir;
            return false;
        }
    }
    return true;
}

bool Still::writeSheet(const QString &path, QString *error)
{
    struct Row { cat::Act a; float t[4]; };
    const Row acts[] = {
        {cat::Act::idle, {0, 0.6f, 1.2f, 1.7f}}, {cat::Act::walk, {0, 0.15f, 0.3f, 0.45f}},
        {cat::Act::run, {0, 0.1f, 0.2f, 0.3f}}, {cat::Act::sit, {0, 0.8f, 1.6f, 2.4f}},
        {cat::Act::loading, {0, 0.4f, 0.9f, 1.3f}}, {cat::Act::sleep, {0.6f, 1.5f, 2.4f, 3.3f}},
        {cat::Act::leftPaw, {0.03f, 0.12f, 0.2f, 0.4f}}, {cat::Act::rightPaw, {0.03f, 0.12f, 0.2f, 0.4f}},
        {cat::Act::bothPaws, {0.03f, 0.12f, 0.2f, 0.4f}}, {cat::Act::fall, {0.2f, 0.5f, 1.4f, 2.4f}},
        {cat::Act::purr, {0.2f, 0.7f, 1.0f, 1.5f}}, {cat::Act::stretch, {0.1f, 0.3f, 0.6f, 1.0f}},
        {cat::Act::meow, {0.08f, 0.3f, 0.6f, 1.0f}}, {cat::Act::roll, {0, 0.3f, 0.7f, 1.0f}},
        {cat::Act::drag, {0, 0.2f, 0.4f, 0.6f}}, {cat::Act::wake, {0.05f, 0.3f, 0.5f, 0.8f}},
    };
    const int cw = 200, ch = 184;
    QImage sheet(cw * 8, ch * 13, QImage::Format_ARGB32_Premultiplied);
    sheet.fill(cat::rgb(QStringLiteral("E8E8E8")));
    QPainter g(&sheet);
    g.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const auto &B = cat::builtins();
    int row = 0;
    for (const Row &r : acts) {
        for (int k = 0; k < 4; ++k) {
            const QImage img = image(B[0], r.a, r.t[k], -2.3f, 1);
            g.drawImage(QRectF((row % 2 * 4 + k) * cw, (row / 2) * ch, cw, ch), img);
        }
        ++row;
    }
    for (int k = 0; k < 8; ++k)
        g.drawImage(QRectF(k * cw, 8 * ch, cw, ch), image(B[0], cat::Act::walk, 0.2f, k * cat::PI / 4, 1));
    for (int k = 0; k < 8; ++k)
        g.drawImage(QRectF(k * cw, 9 * ch, cw, ch), image(B[1], cat::Act::walk, 0.2f, k * cat::PI / 4, 1));
    for (size_t k = 0; k < B.size(); ++k)
        g.drawImage(QRectF(int(k % 8) * cw, (10 + int(k / 8)) * ch, cw, ch), image(B[k], k < 8 ? cat::Act::idle : cat::Act::sit, 0, -2.3f, 1));
    g.end();
    if (!sheet.save(path, "PNG")) {
        if (error)
            *error = QStringLiteral("Could not write ") + path;
        return false;
    }
    return true;
}
