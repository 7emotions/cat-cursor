#pragma once

#include "model.h"
#include "sounds.h"
#include "x11.h"

#include <QMenu>
#include <QObject>
#include <QSystemTrayIcon>

#include <memory>

class Session;
class Studio;

class App : public QObject
{
    Q_OBJECT
public:
    explicit App(QObject *parent = nullptr);
    ~App() override;

    bool start(QString *error, bool showStudio);
    Model &model() { return m_model; }

public Q_SLOTS:
    void toggle();
    void showSettings();

private:
    void apply();
    void startSession(QString *error);
    void stopSession();
    void refreshTray();

    Model m_model;
    Sounds m_sounds;
    X11Backend m_x11;
    std::unique_ptr<Session> m_session;
    Studio *m_studio = nullptr;
    QSystemTrayIcon m_tray;
    QMenu m_menu;
};
