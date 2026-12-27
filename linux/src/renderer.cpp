#include "renderer.h"

#include <QFile>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVersionFunctionsFactory>
#include <QSurfaceFormat>

#include <algorithm>
#include <cstring>

namespace {
std::vector<cat::Prim> shifted;
}

Renderer::Renderer() = default;
Renderer::~Renderer()
{
    if (m_context && m_context->makeCurrent(m_surface.get())) {
        if (m_gl) {
            if (m_fbo) m_gl->glDeleteFramebuffers(1, &m_fbo);
            if (m_tex) m_gl->glDeleteTextures(1, &m_tex);
            if (m_uboU) m_gl->glDeleteBuffers(1, &m_uboU);
            if (m_uboP) m_gl->glDeleteBuffers(1, &m_uboP);
            if (m_vao) m_gl->glDeleteVertexArrays(1, &m_vao);
        }
        m_context->doneCurrent();
    }
    delete m_program;
}

bool Renderer::makeCurrent()
{
    if (!m_context || !m_surface)
        return false;
    return m_context->makeCurrent(m_surface.get());
}

bool Renderer::init(QString *error)
{
    if (m_ready)
        return true;
    if (m_tried && !m_ready) {
        if (error)
            *error = QStringLiteral("OpenGL context could not be created");
        return false;
    }
    m_tried = true;
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setAlphaBufferSize(8);
    m_context = std::make_unique<QOpenGLContext>();
    m_context->setFormat(format);
    if (!m_context->create()) {
        if (error) *error = QStringLiteral("OpenGL 3.3 context could not be created");
        return false;
    }
    m_surface = std::make_unique<QOffscreenSurface>();
    m_surface->setFormat(format);
    m_surface->create();
    if (!m_surface->isValid() || !m_context->makeCurrent(m_surface.get())) {
        if (error) *error = QStringLiteral("Offscreen OpenGL surface could not be created");
        return false;
    }
    m_gl = QOpenGLVersionFunctionsFactory::get<QOpenGLFunctions_3_3_Core>(m_context.get());
    if (!m_gl) {
        if (error) *error = QStringLiteral("OpenGL 3.3 functions are not available");
        return false;
    }
    m_gl->initializeOpenGLFunctions();
    if (!ensureProgram(error))
        return false;
    const GLuint pid = GLuint(m_program->programId());
    m_gl->glUseProgram(pid);
    const GLuint blockU = m_gl->glGetUniformBlockIndex(pid, "C0");
    const GLuint blockP = m_gl->glGetUniformBlockIndex(pid, "C1");
    if (blockU != GL_INVALID_INDEX)
        m_gl->glUniformBlockBinding(pid, blockU, 0);
    if (blockP != GL_INVALID_INDEX)
        m_gl->glUniformBlockBinding(pid, blockP, 1);
    m_gl->glUseProgram(0);
    m_gl->glGenVertexArrays(1, &m_vao);
    m_gl->glGenBuffers(1, &m_uboU);
    m_gl->glGenBuffers(1, &m_uboP);
    m_gl->glBindVertexArray(m_vao);
    m_gl->glBindBuffer(GL_UNIFORM_BUFFER, m_uboU);
    m_gl->glBufferData(GL_UNIFORM_BUFFER, sizeof(cat::Uniforms), nullptr, GL_DYNAMIC_DRAW);
    m_gl->glBindBuffer(GL_UNIFORM_BUFFER, m_uboP);
    m_gl->glBufferData(GL_UNIFORM_BUFFER, sizeof(cat::Prim) * 100, nullptr, GL_DYNAMIC_DRAW);
    m_gl->glBindBufferBase(GL_UNIFORM_BUFFER, 0, m_uboU);
    m_gl->glBindBufferBase(GL_UNIFORM_BUFFER, 1, m_uboP);
    m_context->doneCurrent();
    m_ready = true;
    return true;
}

bool Renderer::ensureProgram(QString *error)
{
    auto read = [](const QString &path) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return QByteArray();
        return f.readAll();
    };
    const QByteArray vs = read(QStringLiteral(":/cat.vert"));
    const QByteArray fs = read(QStringLiteral(":/cat.frag"));
    if (vs.isEmpty() || fs.isEmpty()) {
        if (error) *error = QStringLiteral("Shader resources are missing");
        return false;
    }
    m_program = new QOpenGLShaderProgram();
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vs) ||
        !m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fs) ||
        !m_program->link()) {
        if (error) *error = m_program->log();
        delete m_program;
        m_program = nullptr;
        return false;
    }
    return true;
}

bool Renderer::ensureBuffer(int w, int h)
{
    if (m_fbo && w == m_w && h == m_h)
        return true;
    if (m_fbo) {
        m_gl->glDeleteFramebuffers(1, &m_fbo);
        m_fbo = 0;
    }
    if (m_tex) {
        m_gl->glDeleteTextures(1, &m_tex);
        m_tex = 0;
    }
    m_gl->glGenTextures(1, &m_tex);
    m_gl->glBindTexture(GL_TEXTURE_2D, m_tex);
    m_gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    m_gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m_gl->glGenFramebuffers(1, &m_fbo);
    m_gl->glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    m_gl->glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_tex, 0);
    if (m_gl->glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        return false;
    m_w = w;
    m_h = h;
    return true;
}

void Renderer::draw(const cat::RigFrame &frame, QImage &target, float scale, float ox, float oy)
{
    if (target.isNull())
        return;
    QString error;
    if (!m_ready && !init(&error))
        return;
    if (!makeCurrent())
        return;
    const int w = target.width(), h = target.height();
    if (!ensureBuffer(w, h))
        return;

    const int n = std::min<int>(100, int(frame.prims.size()));
    cat::Uniforms u = frame.u;
    u.view.x = scale;
    u.view.y = float(h);
    u.view.z = float(n);
    u.headC.x -= ox;
    u.headC.y -= oy;
    shifted.resize(size_t(n));
    for (int i = 0; i < n; ++i) {
        cat::Prim q = frame.prims[size_t(i)];
        q.a.x -= ox; q.a.y -= oy;
        q.b.x -= ox; q.b.y -= oy;
        q.sh.x -= ox; q.sh.y -= oy; q.sh.z -= ox; q.sh.w -= oy;
        shifted[size_t(i)] = q;
    }

    m_gl->glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    m_gl->glViewport(0, 0, w, h);
    m_gl->glDisable(GL_BLEND);
    m_gl->glDisable(GL_DEPTH_TEST);
    m_gl->glClearColor(0, 0, 0, 0);
    m_gl->glClear(GL_COLOR_BUFFER_BIT);

    m_gl->glBindBuffer(GL_UNIFORM_BUFFER, m_uboU);
    m_gl->glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(u), &u);
    m_gl->glBindBuffer(GL_UNIFORM_BUFFER, m_uboP);
    m_gl->glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(cat::Prim) * size_t(n), shifted.data());
    m_program->bind();
    m_gl->glBindVertexArray(m_vao);
    m_gl->glDrawArrays(GL_TRIANGLES, 0, 3);
    m_gl->glBindVertexArray(0);
    m_program->release();

    std::vector<unsigned char> pixels(size_t(w) * size_t(h) * 4);
    m_gl->glPixelStorei(GL_PACK_ALIGNMENT, 1);
    m_gl->glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    m_gl->glBindFramebuffer(GL_FRAMEBUFFER, 0);
    m_context->doneCurrent();

    QImage flipped(w, h, QImage::Format_RGBA8888_Premultiplied);
    const size_t row = size_t(w) * 4;
    for (int y = 0; y < h; ++y)
        std::memcpy(flipped.scanLine(y), pixels.data() + size_t(h - 1 - y) * row, row);
    target = std::move(flipped);
}
