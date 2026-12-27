#pragma once

#include <QImage>
#include <QList>
#include <QPointF>
#include <QRectF>

class Yarn
{
public:
    bool present() const { return m_present; }
    bool moving() const;
    bool grabbed() const { return m_grabbed; }

    void toss(QPointF physicalCursor, double scale);
    void remove();
    void tryGrab(QPointF physicalCursor);
    void step(double dt, QPointF physicalCursor, bool held, bool rightClick, double scale, const QList<QRectF> &areasPhysical);

    QPointF physicalPosition() const { return {m_x, m_y}; }
    double spin() const { return m_spin; }
    double scale() const { return m_s; }
    QImage image(bool red) const;

private:
    bool m_present = false, m_grabbed = false, m_gone = false;
    double m_x = 0, m_y = 0, m_vx = 0, m_vy = 0, m_spin = 0, m_lx = 0, m_ly = 0, m_s = 1;
};
