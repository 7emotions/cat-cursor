#pragma once

#include <QImage>
#include <QList>
#include <QOpenGLWindow>
#include <QRectF>

class QScreen;
class QOpenGLShaderProgram;
class QOpenGLFunctions_3_3_Core;

class Overlay : public QOpenGLWindow
{
    Q_OBJECT
public:
    struct Sprite {
        QImage image;
        QRectF rect;
        float opacity = 1;
    };

    explicit Overlay(QScreen *screen);
    ~Overlay() override;

    void setSprites(const QList<Sprite> &sprites);
    void raiseAbove();

protected:
    void initializeGL() override;
    void paintGL() override;
    void showEvent(QShowEvent *event) override;

private:
    QScreen *m_screen = nullptr;
    QList<Sprite> m_sprites;
    QOpenGLShaderProgram *m_program = nullptr;
    QOpenGLFunctions_3_3_Core *m_gl = nullptr;
    unsigned m_vao = 0, m_tex = 0;
    void *m_dpy = nullptr;
    bool m_ready = false;
};
