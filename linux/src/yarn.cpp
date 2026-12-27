#include "yarn.h"

#include "maths.h"
#include "toydraw.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double kRadius = 17;
}

bool Yarn::moving() const
{
    return m_present && (m_grabbed || cat::hypotd(m_vx, m_vy) > 3);
}

void Yarn::toss(QPointF p, double scale)
{
    m_s = scale;
    m_present = true;
    m_gone = false;
    m_grabbed = false;
    m_x = m_lx = p.x();
    m_y = m_ly = p.y();
    m_vx = cat::randomd(380, 620) * (cat::randomd(0, 1) < 0.5 ? 1 : -1) * m_s;
    m_vy = cat::randomd(-300, 300) * m_s;
    m_spin = 0;
}

void Yarn::remove()
{
    m_present = false;
    m_grabbed = false;
    m_gone = false;
    m_vx = m_vy = 0;
}

void Yarn::tryGrab(QPointF p)
{
    if (!m_present)
        return;
    const double dx = p.x() - m_x, dy = p.y() - m_y;
    if (cat::hypotd(dx, dy) < kRadius * m_s + 4)
        m_grabbed = true;
}

void Yarn::step(double dt, QPointF p, bool held, bool rightClick, double scale, const QList<QRectF> &areas)
{
    if (!m_present)
        return;
    if (m_gone) {
        remove();
        return;
    }
    m_s = scale;
    const double r = kRadius * m_s;
    const double px = (p.x() - m_lx) / dt, py = (p.y() - m_ly) / dt;
    m_lx = p.x();
    m_ly = p.y();
    if (rightClick && cat::hypotd(p.x() - m_x, p.y() - m_y) < r + 8) {
        m_gone = true;
        return;
    }
    if (m_grabbed) {
        if (held) {
            m_vx += (px - m_vx) * 0.35;
            m_vy += (py - m_vy) * 0.35;
            m_spin += (p.x() - m_x) / r;
            m_x = p.x();
            m_y = p.y();
        } else {
            m_grabbed = false;
            const double speed = cat::hypotd(m_vx, m_vy), top = 1600 * m_s;
            if (speed > top) {
                m_vx *= top / speed;
                m_vy *= top / speed;
            }
        }
    } else {
        const double ox = m_x - p.x(), oy = m_y - p.y(), d = cat::hypotd(ox, oy), sp = cat::hypotd(px, py);
        if (!held && d < r + 4 && sp > 420 * m_s) {
            const double n = std::max(d, 1.0), push = std::min(700 * m_s, sp * 0.45);
            m_vx = ox / n * push * 0.4 + px / sp * push;
            m_vy = oy / n * push * 0.4 + py / sp * push;
        }
        m_x += m_vx * dt;
        m_y += m_vy * dt;
        m_spin += m_vx * dt / r;
        const double f = std::exp(-1.5 * dt);
        m_vx *= f;
        m_vy *= f;
        if (cat::hypotd(m_vx, m_vy) < 3)
            m_vx = m_vy = 0;
        if (!areas.isEmpty()) {
            QRectF area = areas.first();
            double best = 1e18;
            for (const QRectF &a : areas) {
                if (a.contains(m_x, m_y)) {
                    area = a;
                    best = 0;
                    break;
                }
                const double cx = std::clamp(m_x, a.left(), a.right()), cy = std::clamp(m_y, a.top(), a.bottom());
                const double d2 = (cx - m_x) * (cx - m_x) + (cy - m_y) * (cy - m_y);
                if (d2 < best) {
                    best = d2;
                    area = a;
                }
            }
            if (m_x < area.left() + r) { m_x = area.left() + r; m_vx = std::abs(m_vx) * 0.7; }
            if (m_x > area.right() - r) { m_x = area.right() - r; m_vx = -std::abs(m_vx) * 0.7; }
            if (m_y < area.top() + r) { m_y = area.top() + r; m_vy = std::abs(m_vy) * 0.7; }
            if (m_y > area.bottom() - r) { m_y = area.bottom() - r; m_vy = -std::abs(m_vy) * 0.7; }
        }
    }
}

QImage Yarn::image(bool red) const
{
    const int n = int(64 * m_s);
    return yarnImage(n, m_spin, red);
}
