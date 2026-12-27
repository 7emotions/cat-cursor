#include "x11.h"

#include <QDateTime>
#include <QProcess>
#include <QStringList>

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/scrnsaver.h>

#include <cstring>

namespace {
Display *disp(void *p) { return static_cast<Display *>(p); }

Atom atom(Display *dpy, const char *name)
{
    return XInternAtom(dpy, name, False);
}

bool hasAtom(Display *dpy, Window w, const char *property, const char *wanted)
{
    Atom actual = None;
    int format = 0;
    unsigned long count = 0, after = 0;
    unsigned char *data = nullptr;
    if (XGetWindowProperty(dpy, w, atom(dpy, property), 0, 64, False, XA_ATOM, &actual, &format, &count, &after, &data) != Success || !data)
        return false;
    const Atom target = atom(dpy, wanted);
    bool found = false;
    const auto *atoms = reinterpret_cast<Atom *>(data);
    for (unsigned long i = 0; i < count; ++i)
        if (atoms[i] == target)
            found = true;
    XFree(data);
    return found;
}
}

X11Backend::X11Backend(QObject *parent) : QObject(parent) {}

X11Backend::~X11Backend()
{
    if (!m_dpy)
        return;
    if (m_keycode)
        XUngrabKey(disp(m_dpy), m_keycode, AnyModifier, DefaultRootWindow(disp(m_dpy)));
    delete m_notifier;
    if (m_xssInfo)
        XFree(m_xssInfo);
    XCloseDisplay(disp(m_dpy));
}

bool X11Backend::start(QString *error)
{
    m_dpy = XOpenDisplay(nullptr);
    if (!m_dpy) {
        if (error)
            *error = QStringLiteral("X11 display is not available.");
        return false;
    }
    Display *dpy = disp(m_dpy);
    const Window root = DefaultRootWindow(dpy);

    int opcode = 0, event = 0, err = 0, major = 2, minor = 1;
    if (XQueryExtension(dpy, "XInputExtension", &opcode, &event, &err) && XIQueryVersion(dpy, &major, &minor) == Success) {
        m_xiOpcode = opcode;
        unsigned char mask[XIMaskLen(XI_LASTEVENT)] = {};
        XISetMask(mask, XI_RawButtonPress);
        XISetMask(mask, XI_RawButtonRelease);
        XIEventMask em{};
        em.deviceid = XIAllMasterDevices;
        em.mask_len = sizeof(mask);
        em.mask = mask;
        XISelectEvents(dpy, root, &em, 1);
    }

    XSelectInput(dpy, root, KeyPressMask | StructureNotifyMask);
    const KeyCode code = XKeysymToKeycode(dpy, XK_c);
    if (code) {
        m_keycode = int(code);
        const int base = ControlMask | Mod1Mask | ShiftMask;
        for (const int extra : {0, Mod2Mask, LockMask, Mod2Mask | LockMask})
            XGrabKey(dpy, int(code), base | extra, root, True, GrabModeAsync, GrabModeAsync);
    }

    int xssEvent = 0, xssErr = 0;
    m_hasXss = XScreenSaverQueryExtension(dpy, &xssEvent, &xssErr);
    if (m_hasXss)
        m_xssInfo = XScreenSaverAllocInfo();

    m_notifier = new QSocketNotifier(ConnectionNumber(dpy), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &X11Backend::process);
    refreshLeftHanded();
    refreshState();
    return true;
}

void X11Backend::refreshLeftHanded()
{
    QProcess p;
    p.start(QStringLiteral("gsettings"), {QStringLiteral("get"), QStringLiteral("org.gnome.desktop.peripherals.mouse"), QStringLiteral("left-handed")});
    if (p.waitForFinished(2000) && p.exitCode() == 0)
        m_leftHanded = QString::fromUtf8(p.readAllStandardOutput()).trimmed() == QStringLiteral("true");
}

void X11Backend::refreshState()
{
    Display *dpy = disp(m_dpy);
    const Window root = DefaultRootWindow(dpy);
    Atom actual = None;
    int format = 0;
    unsigned long count = 0, after = 0;
    unsigned char *data = nullptr;
    Window active = 0;
    if (XGetWindowProperty(dpy, root, atom(dpy, "_NET_ACTIVE_WINDOW"), 0, 1, False, XA_WINDOW, &actual, &format, &count, &after, &data) == Success && data) {
        active = *reinterpret_cast<Window *>(data);
        XFree(data);
    }
    bool full = false;
    if (active && active != root) {
        const bool desktop = hasAtom(dpy, active, "_NET_WM_WINDOW_TYPE", "_NET_WM_WINDOW_TYPE_DESKTOP");
        full = !desktop && hasAtom(dpy, active, "_NET_WM_STATE", "_NET_WM_STATE_FULLSCREEN");
    }
    m_fullscreen = full;
}

unsigned long X11Backend::idleMs()
{
    if (!m_hasXss || !m_xssInfo)
        return 0;
    Display *dpy = disp(m_dpy);
    XScreenSaverQueryInfo(dpy, DefaultRootWindow(dpy), static_cast<XScreenSaverInfo *>(m_xssInfo));
    return static_cast<XScreenSaverInfo *>(m_xssInfo)->idle;
}

void X11Backend::raiseWindow(quintptr id)
{
    if (!m_dpy || !id)
        return;
    Display *dpy = disp(m_dpy);
    XRaiseWindow(dpy, Window(id));
    XFlush(dpy);
}

void X11Backend::process()
{
    Display *dpy = disp(m_dpy);
    while (XPending(dpy)) {
        XEvent ev{};
        XNextEvent(dpy, &ev);
        if (ev.type == GenericEvent && ev.xcookie.extension == m_xiOpcode) {
            if (XGetEventData(dpy, &ev.xcookie)) {
                if (ev.xcookie.evtype == XI_RawButtonPress || ev.xcookie.evtype == XI_RawButtonRelease) {
                    const auto *raw = static_cast<const XIRawEvent *>(ev.xcookie.data);
                    handleButton(raw->detail, ev.xcookie.evtype == XI_RawButtonPress);
                }
                XFreeEventData(dpy, &ev.xcookie);
            }
        } else if (ev.type == KeyPress && m_keycode && ev.xkey.keycode == m_keycode) {
            const int mods = ev.xkey.state & ~(LockMask | Mod2Mask);
            if (mods == (ControlMask | Mod1Mask | ShiftMask)) {
                const qint64 now = QDateTime::currentMSecsSinceEpoch();
                if (now - m_lastShortcut > 250) {
                    m_lastShortcut = now;
                    Q_EMIT shortcut();
                }
            }
        }
    }
}

void X11Backend::handleButton(int detail, bool press)
{
    if (detail == 4 || detail == 5 || detail == 6 || detail == 7) {
        if (press)
            m_scroll += (detail == 4 || detail == 7) ? 1.0 : -1.0;
        return;
    }
    if (detail < 1 || detail > 3)
        return;
    int idx = detail == 1 ? 0 : (detail == 2 ? 1 : 2);
    if (m_leftHanded && detail != 2)
        idx = idx == 0 ? 2 : 0;
    if (press) {
        if (!m_held[idx]) {
            m_held[idx] = true;
            ++m_clicks[idx];
        }
    } else {
        m_held[idx] = false;
    }
}

X11Backend::Buttons X11Backend::takeButtons()
{
    Buttons b;
    b.left = m_held[0];
    b.middle = m_held[1];
    b.right = m_held[2];
    b.leftClicks = m_clicks[0];
    b.middleClicks = m_clicks[1];
    b.rightClicks = m_clicks[2];
    b.scroll = m_scroll;
    m_clicks[0] = m_clicks[1] = m_clicks[2] = 0;
    m_scroll = 0;
    return b;
}
