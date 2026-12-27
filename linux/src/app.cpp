#include "app.h"

#include "lang.h"
#include "session.h"
#include "still.h"
#include "studio.h"

#include <QActionGroup>
#include <QApplication>
#include <QIcon>
#include <QPixmap>
#include <QTimer>

#include <cstdio>

App::App(QObject *parent) : QObject(parent)
{
    m_model.onSound = [this](cat::Act a) { m_sounds.play(a, m_model.current().animal); };
    m_sounds.setVolume(m_model.settings().soundVolume);

    connect(&m_model, &Model::changed, this, &App::apply);
    connect(&m_model, &Model::toggled, this, &App::apply);
    connect(&m_x11, &X11Backend::shortcut, this, &App::toggle);
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            showSettings();
    });
}

App::~App()
{
    stopSession();
    m_tray.hide();
    delete m_studio;
}

bool App::start(QString *error, bool showStudio)
{
    if (!m_x11.start(error))
        return false;
    m_tray.setToolTip(QStringLiteral("Cat Cursor"));
    m_tray.setContextMenu(&m_menu);
    refreshTray();
    m_tray.show();
    if (m_model.settings().enabled)
        startSession(error);
    if (showStudio)
        QTimer::singleShot(120, this, &App::showSettings);
    return true;
}

void App::toggle()
{
    m_model.toggle(!m_model.settings().enabled);
}

void App::startSession(QString *error)
{
    if (m_session)
        return;
    auto session = std::make_unique<Session>(&m_model, &m_x11, &m_sounds);
    connect(session.get(), &Session::yarnChanged, this, &App::refreshTray);
    session->setStyle(m_model.current());
    if (!session->start(error)) {
        return;
    }
    session->configure();
    m_session = std::move(session);
    refreshTray();
}

void App::stopSession()
{
    if (m_session) {
        m_session.reset();
        refreshTray();
    }
}

void App::apply()
{
    const Settings &set = m_model.settings();
    m_sounds.setVolume(set.soundVolume);
    if (set.enabled) {
        if (!m_session) {
            QString error;
            startSession(&error);
            if (!error.isEmpty())
                std::fprintf(stderr, "%s\n", qPrintable(error));
        }
        if (m_session)
            m_session->configure();
    } else {
        stopSession();
    }
    refreshTray();
}

void App::refreshTray()
{
    m_menu.clear();
    auto *power = m_menu.addAction(m_model.settings().enabled ? Lang::L(QStringLiteral("menu.off")) : Lang::L(QStringLiteral("menu.on")),
                                   this, &App::toggle);
    power->setShortcut(QKeySequence(QStringLiteral("Ctrl+Alt+Shift+C")));
    power->setShortcutContext(Qt::WidgetShortcut);
    m_menu.addSeparator();

    QMenu *styles = m_menu.addMenu(Lang::L(QStringLiteral("menu.style")));
    auto *group = new QActionGroup(styles);
    for (const cat::Style &s : m_model.all()) {
        QAction *a = styles->addAction(QIcon(QPixmap::fromImage(Still::head(s, 32))), cat::title(s));
        a->setCheckable(true);
        a->setChecked(s.id == m_model.settings().selected);
        group->addAction(a);
        const QString id = s.id;
        connect(a, &QAction::triggered, this, [this, id] { m_model.select(id); });
    }

    QAction *yarn = m_menu.addAction(m_session && m_session->hasYarn() ? Lang::L(QStringLiteral("menu.yarnAway"))
                                                                      : Lang::L(QStringLiteral("menu.yarnThrow")),
                                    this, [this] {
                                        if (!m_session)
                                            return;
                                        if (m_session->hasYarn())
                                            m_session->putYarnAway();
                                        else
                                            m_session->throwYarn();
                                    });
    yarn->setEnabled(m_model.settings().enabled && m_session != nullptr);
    if (m_studio)
        m_studio->setYarnActive(m_session && m_session->hasYarn());
    QAction *sounds = m_menu.addAction(Lang::L(QStringLiteral("menu.sounds")));
    sounds->setCheckable(true);
    sounds->setChecked(m_model.settings().sounds);
    connect(sounds, &QAction::triggered, this, [this](bool on) {
        m_model.change([on](Settings &s) { s.sounds = on; });
        if (on)
            m_model.sound(cat::Act::meow);
    });
    m_menu.addSeparator();
    m_menu.addAction(Lang::L(QStringLiteral("menu.customize")), this, &App::showSettings);
    m_menu.addAction(Lang::L(QStringLiteral("menu.quit")), qApp, &QCoreApplication::quit);

    m_tray.setIcon(QIcon(QPixmap::fromImage(Still::head(m_model.current(), 64))));
}

void App::showSettings()
{
    if (!m_studio) {
        m_studio = new Studio(&m_model);
        m_studio->setAttribute(Qt::WA_DeleteOnClose);
        connect(m_studio, &QObject::destroyed, this, [this] { m_studio = nullptr; });
        connect(m_studio, &Studio::yarnToggled, this, [this] {
            if (!m_session)
                return;
            if (m_session->hasYarn())
                m_session->putYarnAway();
            else
                m_session->throwYarn();
            refreshTray();
        });
        connect(m_studio, &Studio::quitRequested, qApp, &QCoreApplication::quit);
        m_studio->setYarnActive(m_session && m_session->hasYarn());
    }
    if (m_studio->isMinimized())
        m_studio->showNormal();
    else
        m_studio->show();
    m_studio->raise();
    m_studio->activateWindow();
}
