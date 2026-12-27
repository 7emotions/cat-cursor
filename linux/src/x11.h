#pragma once

#include <QObject>
#include <QPointF>
#include <QSocketNotifier>

class X11Backend : public QObject
{
    Q_OBJECT
public:
    struct Buttons {
        bool left = false, right = false, middle = false;
        int leftClicks = 0, rightClicks = 0, middleClicks = 0;
        double scroll = 0;
    };

    explicit X11Backend(QObject *parent = nullptr);
    ~X11Backend() override;

    bool start(QString *error);
    Buttons takeButtons();
    void refreshState();
    void refreshLeftHanded();
    bool fullscreen() const { return m_fullscreen; }
    unsigned long idleMs();
    bool idleMsAvailable() const { return m_hasXss; }
    void raiseWindow(quintptr id);

Q_SIGNALS:
    void shortcut();

private:
    void process();
    void handleButton(int detail, bool press);

    void *m_dpy = nullptr;
    QSocketNotifier *m_notifier = nullptr;
    void *m_xssInfo = nullptr;
    int m_xiOpcode = -1;
    int m_keycode = 0;
    bool m_hasXss = false;
    bool m_fullscreen = false;
    bool m_leftHanded = false;
    bool m_held[3] = {false, false, false};
    int m_clicks[3] = {0, 0, 0};
    double m_scroll = 0;
    qint64 m_lastShortcut = 0;
};
