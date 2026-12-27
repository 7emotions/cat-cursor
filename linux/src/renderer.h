#pragma once

#include "rig.h"

#include <QImage>
#include <QOpenGLFunctions_3_3_Core>

#include <memory>

class QOffscreenSurface;
class QOpenGLContext;
class QOpenGLShaderProgram;

class Renderer
{
public:
    Renderer();
    ~Renderer();

    bool init(QString *error);
    void draw(const cat::RigFrame &frame, QImage &target, float scale, float ox = 0, float oy = 0);

private:
    bool makeCurrent();
    bool ensureProgram(QString *error);
    bool ensureBuffer(int w, int h);

    std::unique_ptr<QOpenGLContext> m_context;
    std::unique_ptr<QOffscreenSurface> m_surface;
    QOpenGLFunctions_3_3_Core *m_gl = nullptr;
    QOpenGLShaderProgram *m_program = nullptr;
    unsigned m_vao = 0, m_uboU = 0, m_uboP = 0, m_fbo = 0, m_tex = 0;
    int m_w = 0, m_h = 0;
    bool m_tried = false, m_ready = false;
};
