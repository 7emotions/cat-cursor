#pragma once

#include "pose.h"
#include "style.h"

#include <QObject>
#include <QTimer>

#include <functional>
#include <vector>

struct Settings {
    QString selected = QStringLiteral("midnight"), language, look = QStringLiteral("yarn"), toy = QStringLiteral("yarn");
    bool enabled = true, hidePointer = true, showDot = true, hideTyping = true, naps = true, sounds = true;
    double size = 72, opacity = 1, soundVolume = 0.5;
};

class Model : public QObject
{
    Q_OBJECT
public:
    explicit Model(QObject *parent = nullptr);

    const Settings &settings() const { return m_set; }
    void change(const std::function<void(Settings &)> &fn);
    const cat::Style &current() const { return m_now; }
    std::vector<cat::Style> all() const;
    const std::vector<cat::Style> &custom() const { return m_custom; }
    bool red() const { return m_set.look != QStringLiteral("parts"); }

    void select(const QString &id);
    void edit(const std::function<void(cat::Style &)> &fn);
    void add(const cat::Style &s);
    void duplicate();
    void remove(const cat::Style &s);
    void speak(const QString &id);
    void usePicture(const QString &file);
    void toggle(bool on);

    void sound(cat::Act act);
    std::function<void(cat::Act)> onSound;

    void saveSoon();
    void save();

    bool atLogin() const;
    bool setAtLogin(bool on);

    static QString copyName(const QString &name);
    static QString newId();

Q_SIGNALS:
    void changed();
    void toggled();
    void spoke();

private:
    const cat::Style *find(const QString &id) const;
    void touch();

    Settings m_set;
    std::vector<cat::Style> m_custom;
    cat::Style m_now;
    QTimer m_saving;
    bool m_loaded = false;
};
