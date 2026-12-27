#pragma once

#include "pose.h"
#include "rig.h"
#include "style.h"

#include <QPainter>

namespace effects {

bool active(const cat::Animator &a);
void setup(QPainter &g, int h, float scale, float ox = 0, float oy = 0);
void draw(QPainter &g, const cat::Animator &a, const cat::RigFrame &f, const cat::Style &s, bool bones = false);

QColor fade(QColor c, double k);
QPen roundPen(const QColor &c, float w);

}
