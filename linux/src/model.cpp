#include "model.h"

#include "lang.h"
#include "paths.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <algorithm>

namespace {
QString settingsPath() { return storeFolder() + QStringLiteral("/settings.json"); }
QString stylesPath() { return storeFolder() + QStringLiteral("/styles.json"); }

QString autostartFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart/catcursor.desktop");
}

QString execLine()
{
    QString path = QCoreApplication::applicationFilePath();
    path.replace(u'\\', QStringLiteral("\\\\\\\\"));
    for (const QChar c : {QChar(u'"'), QChar(u'`'), QChar(u'$')})
        path.replace(c, QStringLiteral("\\\\") + c);
    path.replace(u'%', QStringLiteral("%%"));
    return QStringLiteral("Exec=\"") + path + u'"';
}

QJsonObject settingsToJson(const Settings &s)
{
    QJsonObject o;
    o[QStringLiteral("selected")] = s.selected;
    o[QStringLiteral("language")] = s.language;
    o[QStringLiteral("look")] = s.look;
    o[QStringLiteral("toy")] = s.toy;
    o[QStringLiteral("enabled")] = s.enabled;
    o[QStringLiteral("hidePointer")] = s.hidePointer;
    o[QStringLiteral("showDot")] = s.showDot;
    o[QStringLiteral("hideTyping")] = s.hideTyping;
    o[QStringLiteral("naps")] = s.naps;
    o[QStringLiteral("sounds")] = s.sounds;
    o[QStringLiteral("size")] = s.size;
    o[QStringLiteral("opacity")] = s.opacity;
    o[QStringLiteral("soundVolume")] = s.soundVolume;
    return o;
}

void readSettings(const QJsonObject &o, Settings &s)
{
    s.selected = o.value(QStringLiteral("selected")).toString(s.selected);
    s.language = o.value(QStringLiteral("language")).toString(s.language);
    s.look = o.value(QStringLiteral("look")).toString(s.look);
    s.toy = o.value(QStringLiteral("toy")).toString(s.toy);
    s.enabled = o.value(QStringLiteral("enabled")).toBool(s.enabled);
    s.hidePointer = o.value(QStringLiteral("hidePointer")).toBool(s.hidePointer);
    s.showDot = o.value(QStringLiteral("showDot")).toBool(s.showDot);
    s.hideTyping = o.value(QStringLiteral("hideTyping")).toBool(s.hideTyping);
    s.naps = o.value(QStringLiteral("naps")).toBool(s.naps);
    s.sounds = o.value(QStringLiteral("sounds")).toBool(s.sounds);
    s.size = std::clamp(o.value(QStringLiteral("size")).toDouble(s.size), 36.0, 150.0);
    s.opacity = std::clamp(o.value(QStringLiteral("opacity")).toDouble(s.opacity), 0.3, 1.0);
    s.soundVolume = std::clamp(o.value(QStringLiteral("soundVolume")).toDouble(s.soundVolume), 0.05, 1.0);
}

bool writeJson(const QString &path, const QJsonDocument &doc)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(doc.toJson(QJsonDocument::Indented));
    return file.commit();
}
} // namespace

Model::Model(QObject *parent) : QObject(parent)
{
    QDir().mkpath(storeFolder());
    QFile file(settingsPath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject())
            readSettings(doc.object(), m_set);
    }
    Lang::reload();
    Lang::use(m_set.language);
    QFile styles(stylesPath());
    if (styles.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(styles.readAll());
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array())
                if (v.isObject())
                    m_custom.push_back(cat::fromJson(v.toObject()));
        }
    }
    const cat::Style *found = find(m_set.selected);
    m_now = found ? *found : cat::builtins().front();
    m_loaded = true;
    m_saving.setSingleShot(true);
    m_saving.setInterval(400);
    connect(&m_saving, &QTimer::timeout, this, &Model::save);
}

const cat::Style *Model::find(const QString &id) const
{
    for (const cat::Style &s : m_custom)
        if (s.id == id)
            return &s;
    for (const cat::Style &s : cat::builtins())
        if (s.id == id)
            return &s;
    return nullptr;
}

std::vector<cat::Style> Model::all() const
{
    std::vector<cat::Style> out;
    const auto &b = cat::builtins();
    out.insert(out.end(), b.begin(), b.end());
    out.insert(out.end(), m_custom.begin(), m_custom.end());
    return out;
}

void Model::touch()
{
    const cat::Style *found = find(m_set.selected);
    m_now = found ? *found : cat::builtins().front();
    saveSoon();
    Q_EMIT changed();
}

void Model::change(const std::function<void(Settings &)> &fn)
{
    fn(m_set);
    m_set.size = std::clamp(m_set.size, 36.0, 150.0);
    m_set.opacity = std::clamp(m_set.opacity, 0.3, 1.0);
    m_set.soundVolume = std::clamp(m_set.soundVolume, 0.05, 1.0);
    saveSoon();
    Q_EMIT changed();
}

void Model::select(const QString &id)
{
    m_set.selected = id;
    touch();
}

void Model::edit(const std::function<void(cat::Style &)> &fn)
{
    const cat::Style old = m_now;
    cat::Style s = old;
    fn(s);
    if (cat::key(s) == cat::key(old))
        return;
    if (cat::isBuiltin(s)) {
        s.id = newId();
        if (s.name == old.name)
            s.name = Lang::L(QStringLiteral("edit.copyName"), {QStringLiteral("name"), cat::title(old)});
        m_custom.push_back(s);
        m_set.selected = s.id;
    } else {
        auto it = std::find_if(m_custom.begin(), m_custom.end(), [&](const cat::Style &x) { return x.id == s.id; });
        if (it == m_custom.end())
            return;
        *it = s;
    }
    touch();
}

QString Model::newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper();
}

QString Model::copyName(const QString &n)
{
    const QString pattern = Lang::L(QStringLiteral("edit.copyName"));
    const QStringList around = pattern.split(QStringLiteral("{name}"));
    const QString a = around.first(), b = around.last();
    if (!(a + b).isEmpty() && n.startsWith(a) && n.endsWith(b) && n.size() > a.size() + b.size())
        return n;
    return Lang::L(QStringLiteral("edit.copyName"), {QStringLiteral("name"), n});
}

void Model::add(const cat::Style &s)
{
    m_custom.push_back(s);
    m_set.selected = s.id;
    touch();
}

void Model::duplicate()
{
    cat::Style s = m_now;
    s.id = newId();
    s.name = copyName(cat::title(m_now));
    add(s);
}

void Model::remove(const cat::Style &s)
{
    m_custom.erase(std::remove_if(m_custom.begin(), m_custom.end(), [&](const cat::Style &x) { return x.id == s.id; }), m_custom.end());
    if (m_set.selected == s.id)
        m_set.selected = QStringLiteral("midnight");
    touch();
}

void Model::speak(const QString &id)
{
    m_set.language = id;
    Lang::use(id);
    saveSoon();
    Q_EMIT spoke();
    Q_EMIT changed();
}

void Model::usePicture(const QString &file)
{
    const QString name = newId() + QFileInfo(file).suffix().prepend(u'.');
    QFile::copy(file, storeFolder() + u'/' + name);
    edit([&](cat::Style &s) {
        s.animal = cat::Animal::picture;
        s.imageFile = name;
    });
}

void Model::toggle(bool on)
{
    if (m_set.enabled == on)
        return;
    m_set.enabled = on;
    saveSoon();
    Q_EMIT toggled();
}

void Model::sound(cat::Act act)
{
    if (m_set.sounds && onSound)
        onSound(act);
}

void Model::saveSoon()
{
    if (m_loaded)
        m_saving.start();
}

void Model::save()
{
    writeJson(settingsPath(), QJsonDocument(settingsToJson(m_set)));
    QJsonArray styles;
    for (const cat::Style &s : m_custom)
        styles.append(cat::toJson(s));
    writeJson(stylesPath(), QJsonDocument(styles));
}

bool Model::atLogin() const
{
    QFile file(autostartFile());
    return file.open(QIODevice::ReadOnly) && QString::fromUtf8(file.readAll()).split(u'\n').contains(execLine());
}

bool Model::setAtLogin(bool on)
{
    if (!on)
        return !QFile::exists(autostartFile()) || QFile::remove(autostartFile());
    QDir().mkpath(QFileInfo(autostartFile()).path());
    QFile file(autostartFile());
    const QByteArray text = QStringLiteral("[Desktop Entry]\nType=Application\nName=Cat Cursor\n"
                                          "Comment=A cat that follows the pointer\nIcon=catcursor\n%1\n")
                                .arg(execLine()).toUtf8();
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}
