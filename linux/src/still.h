#pragma once

#include "pose.h"
#include "renderer.h"
#include "style.h"

#include <QImage>
#include <QRectF>

#include <functional>

Renderer &sharedRenderer();

class Still
{
public:
    static void live(QImage &to, const cat::Animator &a, const cat::Style &s, float scale, float ox, float oy,
                     bool bones, Renderer &renderer);
    static QImage image(const cat::Style &s, cat::Act act = cat::Act::idle, float t = 0, float heading = -2.3f,
                        float scale = 2, const QRectF &crop = QRectF(), float shadow = 1, bool bones = false,
                        const std::function<void(cat::Pose &)> &tweak = {});
    static QImage head(const cat::Style &s, int px);
    static QImage badge(const cat::Style &s, int px);
    static QImage appIcon(const cat::Style &s, int px);
    static QImage thumb(const cat::Style &s, int px);
    static bool writeIcons(const QString &folder, QString *error);
    static bool writeSheet(const QString &path, QString *error);
};
