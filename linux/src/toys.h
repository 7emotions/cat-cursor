#pragma once

#include "maths.h"

#include <QString>

namespace cat {

enum class Plaything { none, any, yarn, mouse, feather, fish };

struct Spot {
    V3 p;
    float turn = 0;
    bool back = false;
};

Plaything readToy(const QString &s);
QString toyName(Plaything p);
Plaything pickToy(Plaything p);
Spot toyAt(Plaything toy, float t);
void toyPose(Plaything toy, struct Pose &p, float t);
bool toyHappy(Plaything toy, float t);

}
