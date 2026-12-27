#include "overlay.h"

#include <QOpenGLContext>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVersionFunctionsFactory>
#include <QScreen>
#include <QShowEvent>

#include <X11/Xlib.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/shape.h>

#include <cmath>

namespace {
const char *kVert = R"(#version 330 core
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)";
const char *kFrag = R"(#version 330 core
uniform sampler2D uTex;
uniform vec2 uOrigin;
uniform vec2 uSize;
out vec4 fragColor;
void main() {
    vec2 p = gl_FragCoord.xy;
    if (p.x < uOrigin.x || p.y < uOrigin.y || p.x >= uOrigin.x + uSize.x || p.y >= uOrigin.y + uSize.y)
        discard;
    vec2 uv = (p - uOrigin) / uSize;
    uv.y = 1.0 - uv.y;
    fragColor = texture(uTex, uv);
}
)";
}

Overlay::Overlay(QScreen *screen) : m_screen(screen)
{
    setScreen(screen);
    setFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowTransparentForInput |
             Qt::WindowDoesNotAcceptFocus | Qt::X11BypassWindowManagerHint);
    setGeometry(screen->geometry());
    m_dpy = XOpenDisplay(nullptr);
    show();
}

Overlay::~Overlay()
{
    if (m_program) {
        makeCurrent();
        delete m_program;
        m_program = nullptr;
        doneCurrent();
    }
    if (m_dpy)
        XCloseDisplay(static_cast<Display *>(m_dpy));
}

void Overlay::showEvent(QShowEvent *event)
{
    QOpenGLWindow::showEvent(event);
    if (m_dpy) {
        Display *dpy = static_cast<Display *>(m_dpy);
        const XID win = XID(winId());
        const XserverRegion empty = XFixesCreateRegion(dpy, nullptr, 0);
        XFixesSetWindowShapeRegion(dpy, win, ShapeInput, 0, 0, empty);
        XFixesDestroyRegion(dpy, empty);
        XRaiseWindow(dpy, win);
        XFlush(dpy);
    }
}

void Overlay::raiseAbove()
{
    if (!m_dpy)
        return;
    Display *dpy = static_cast<Display *>(m_dpy);
    XRaiseWindow(dpy, XID(winId()));
    XFlush(dpy);
}

void Overlay::initializeGL()
{
    m_gl = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(context());
    if (!m_gl)
        return;
    m_gl->initializeOpenGLFunctions();
    m_program = new QOpenGLShaderProgram(this);
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, kVert) ||
        !m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, kFrag) ||
        !m_program->link())
        return;
    m_gl->glGenVertexArrays(1, &m_vao);
    m_gl->glGenTextures(1, &m_tex);
    m_ready = true;
}

void Overlay::setSprites(const QList<Sprite> &sprites)
{
    m_sprites = sprites;
    if (isVisible())
        update();
}

void Overlay::paintGL()
{
    if (!m_gl || !m_ready || !m_screen)
        return;
    const qreal dpr = devicePixelRatio();
    const int fw = int(std::lround(width() * dpr)), fh = int(std::lround(height() * dpr));
    m_gl->glViewport(0, 0, fw, fh);
    m_gl->glDisable(GL_DEPTH_TEST);
    m_gl->glClearColor(0, 0, 0, 0);
    m_gl->glClear(GL_COLOR_BUFFER_BIT);
    m_gl->glEnable(GL_BLEND);
    m_gl->glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    const QRectF screenRect = m_screen->geometry();
    m_program->bind();
    m_gl->glBindVertexArray(m_vao);
    m_gl->glActiveTexture(GL_TEXTURE0);
    m_gl->glBindTexture(GL_TEXTURE_2D, m_tex);
    m_program->setUniformValue(QStringLiteral("uTex").toUtf8().constData(), 0);
    for (const Sprite &s : m_sprites) {
        if (s.image.isNull())
            continue;
        const QRectF local = s.rect.translated(-screenRect.topLeft());
        const int x = int(std::lround(local.x() * dpr));
        const int yTop = int(std::lround(local.y() * dpr));
        const int w = s.image.width(), h = s.image.height();
        if (x + w <= 0 || yTop + h <= 0 || x >= fw || yTop >= fh)
            continue;
        const int oy = fh - (yTop + h);
        m_gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, s.image.constBits());
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        m_program->setUniformValue(QStringLiteral("uOrigin").toUtf8().constData(), float(x), float(oy));
        m_program->setUniformValue(QStringLiteral("uSize").toUtf8().constData(), float(w), float(h));
        m_gl->glDrawArrays(GL_TRIANGLES, 0, 3);
    }
    m_gl->glBindVertexArray(0);
    m_gl->glBindTexture(GL_TEXTURE_2D, 0);
    m_program->release();
    m_gl->glDisable(GL_BLEND);
}
