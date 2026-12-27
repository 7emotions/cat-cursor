#pragma once

#include "pose.h"

#include <QImage>
#include <QPainter>

void drawToys(QPainter &g, const cat::Animator &a);
void paintToy(QPainter &g, cat::Plaything toy, float t);
QImage toyPicture(cat::Plaything toy, int px);
QImage yarnImage(int px, double spin, bool red);
