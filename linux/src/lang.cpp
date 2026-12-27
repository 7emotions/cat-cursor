#include "lang.h"

#include "paths.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

#include <algorithm>

namespace {

QString clean(const QString &s)
{
    QString out;
    out.reserve(s.size());
    for (const QChar c : s)
        if (c.category() != QChar::Other_Control)
            out.append(c);
    out = out.trimmed();
    return out.size() > 40 ? out.left(40) : out;
}

QSet<QString> placeholders(const QString &s)
{
    QSet<QString> set;
    static const QRegularExpression re(QStringLiteral("\\{[a-z]+\\}"));
    auto it = re.globalMatch(s);
    while (it.hasNext())
        set.insert(it.next().captured(0));
    return set;
}

QString baseKey(const QString &k)
{
    if (k.endsWith(QStringLiteral(".mac")))
        return k.left(k.size() - 4);
    if (k.endsWith(QStringLiteral(".windows")))
        return k.left(k.size() - 8);
    return k;
}

bool readLanguage(const QByteArray &bytes, const QString &id, const QString &file,
                  const QHash<QString, QString> *english, Lang::Language *out)
{
    if (bytes.size() > 1000000)
        return false;
    QJsonParseError error{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QJsonObject root = doc.object();
    Lang::Language l;
    l.id = id;
    l.file = file;
    l.name = clean(root.value(QStringLiteral("language")).toString());
    l.code = clean(root.value(QStringLiteral("code")).toString());
    l.author = clean(root.value(QStringLiteral("author")).toString());
    const QJsonObject texts = root.value(QStringLiteral("texts")).toObject();
    for (auto it = texts.constBegin(); it != texts.constEnd(); ++it) {
        if (!it.value().isString())
            continue;
        const QString text = it.value().toString();
        if (english) {
            const QString original = english->value(it.key(), english->value(baseKey(it.key())));
            if (original.isNull() || text.trimmed().isEmpty() || text.size() > 600)
                continue;
            const QSet<QString> need = placeholders(original), have = placeholders(text);
            bool complete = true;
            for (const QString &slot : need)
                if (!have.contains(slot))
                    complete = false;
            if (!complete)
                continue;
        }
        l.texts.insert(it.key(), text);
    }
    if (l.name.isEmpty() || l.texts.isEmpty())
        return false;
    *out = l;
    return true;
}

QString plainCode(QString s)
{
    s.replace(u'_', u'-');
    s = s.toLower();
    if (s != QStringLiteral("zh") && !s.startsWith(QStringLiteral("zh-")))
        return s;
    if (s.contains(QStringLiteral("hant")) || (!s.contains(QStringLiteral("hans")) && (s.endsWith(QStringLiteral("-tw")) || s.endsWith(QStringLiteral("-hk")) || s.endsWith(QStringLiteral("-mo")))))
        return QStringLiteral("zh-hant");
    return QStringLiteral("zh-hans");
}

QString rootCode(const QString &s)
{
    return s.startsWith(QStringLiteral("zh")) ? s : s.section(u'-', 0, 0);
}

QString shipped(const QString &id)
{
    QFile file(QStringLiteral(":/lang/") + id + QStringLiteral(".json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

} // namespace

namespace {
QList<Lang::Language> &allRef()
{
    static QList<Lang::Language> list;
    return list;
}
Lang::Language &nowRef()
{
    static Lang::Language current;
    return current;
}
bool loaded = false;
} // namespace

const Lang::Language &Lang::english()
{
    static const Language en = [] {
        Language l;
        readLanguage(shipped(QStringLiteral("en")).toUtf8(), QStringLiteral("en"), QString(), nullptr, &l);
        return l;
    }();
    return en;
}

void Lang::reload()
{
    QList<Language> list;
    const Language &en = english();
    const QStringList shippedIds = {QStringLiteral("es"), QStringLiteral("fr"), QStringLiteral("ja"), QStringLiteral("zh-Hans")};
    for (const QString &id : shippedIds) {
        Language l;
        if (readLanguage(shipped(id).toUtf8(), id, QString(), &en.texts, &l))
            list.append(l);
    }
    const QDir folder(storeFolder() + QStringLiteral("/Languages"));
    if (folder.exists()) {
        const QStringList files = folder.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
        for (const QString &name : files) {
            QFile f(folder.filePath(name));
            if (!f.open(QIODevice::ReadOnly))
                continue;
            Language l;
            if (readLanguage(f.readAll(), QStringLiteral("added/") + name, f.fileName(), &en.texts, &l))
                list.append(l);
        }
    }
    std::sort(list.begin(), list.end(), [](const Language &a, const Language &b) {
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });
    allRef() = list;
    nowRef() = en;
    loaded = true;
}

const QList<Lang::Language> &Lang::all()
{
    if (!loaded)
        reload();
    return allRef();
}

const Lang::Language &Lang::now()
{
    if (!loaded)
        reload();
    return nowRef();
}

const Lang::Language *findLanguage(const QString &id)
{
    for (const Lang::Language &l : Lang::all())
        if (l.id == id)
            return &l;
    return nullptr;
}

QString Lang::match(const QStringList &wanted)
{
    for (const QString &raw : wanted) {
        const QString w = plainCode(raw);
        if (w.isEmpty())
            continue;
        for (const Language &l : all())
            if (plainCode(l.code) == w)
                return l.id;
        for (const Language &l : all())
            if (!l.code.isEmpty() && rootCode(plainCode(l.code)) == rootCode(w))
                return l.id;
    }
    return QString();
}

void Lang::use(const QString &id)
{
    if (!loaded)
        reload();
    if (!id.isEmpty()) {
        for (const Language &l : all())
            if (l.id == id) {
                nowRef() = l;
                return;
            }
    }
    const QStringList ui = QLocale::system().uiLanguages();
    const QString hit = match(ui);
    if (!hit.isEmpty()) {
        for (const Language &l : all())
            if (l.id == hit) {
                nowRef() = l;
                return;
            }
    }
    nowRef() = english();
}

QString Lang::L(const QString &key, const QStringList &fill)
{
    if (!loaded)
        reload();
    const auto &n = nowRef().texts;
    const auto &e = english().texts;
    QString s;
    if (n.contains(key + QStringLiteral(".windows")))
        s = n.value(key + QStringLiteral(".windows"));
    else if (n.contains(key))
        s = n.value(key);
    else if (e.contains(key + QStringLiteral(".windows")))
        s = e.value(key + QStringLiteral(".windows"));
    else if (e.contains(key))
        s = e.value(key);
    else
        return key;
    if (fill.isEmpty())
        return s;
    static const QRegularExpression re(QStringLiteral("\\{([a-z]+)\\}"));
    QString out;
    int last = 0;
    auto it = re.globalMatch(s);
    while (it.hasNext()) {
        const auto m = it.next();
        out += s.mid(last, m.capturedStart() - last);
        const QString name = m.captured(1);
        QString value = m.captured(0);
        for (int i = 0; i + 1 < fill.size(); i += 2)
            if (fill[i] == name)
                value = fill[i + 1];
        out += value;
        last = m.capturedEnd();
    }
    out += s.mid(last);
    return out;
}

QString Lang::templateText()
{
    QString text = shipped(QStringLiteral("en"));
    text.replace(QStringLiteral("\"language\": \"English\""), QStringLiteral("\"language\": \"My language\""));
    text.replace(QStringLiteral("\"code\": \"en\""), QStringLiteral("\"code\": \"\""));
    text.replace(QStringLiteral("\"author\": \"brocketdesign\""), QStringLiteral("\"author\": \"\""));
    return text;
}

bool Lang::addFile(const QString &path, QString *id, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 1000000) {
        if (error)
            *error = L(QStringLiteral("language.badJson"));
        return false;
    }
    Language l;
    if (!readLanguage(file.readAll(), QString(), QString(), &english().texts, &l)) {
        if (error)
            *error = L(QStringLiteral("language.badJson"));
        return false;
    }
    auto cleanPart = [](const QString &s) {
        QString r;
        for (const QChar c : s)
            if (c.isLetterOrNumber() || c == u'-')
                r.append(c);
        return r;
    };
    const QString name = QStringList{cleanPart(l.code.isEmpty() ? l.name : l.code), cleanPart(l.author)}
                             .join(QStringLiteral("-"));
    const QString fileName = (name.isEmpty() ? QStringLiteral("language") : name) + QStringLiteral(".json");
    const QString folder = storeFolder() + QStringLiteral("/Languages");
    QDir().mkpath(folder);
    QFile out(folder + u'/' + fileName);
    if (!out.open(QIODevice::WriteOnly)) {
        if (error)
            *error = out.errorString();
        return false;
    }
    out.write(file.readAll());
    out.close();
    reload();
    if (id)
        *id = QStringLiteral("added/") + fileName;
    return true;
}

bool Lang::removeAdded(const Language &language)
{
    if (language.file.isEmpty())
        return false;
    QFile::copy(language.file, language.file + QStringLiteral(".removed"));
    const bool ok = QFile::remove(language.file);
    reload();
    return ok;
}

QString Lang::interfaceFont()
{
    const QString code = now().code;
    if (code.startsWith(QStringLiteral("zh")))
        return code.contains(QStringLiteral("Hant")) || code.contains(QStringLiteral("hant"))
            ? QStringLiteral("Noto Sans CJK TC")
            : QStringLiteral("Noto Sans CJK SC");
    if (code.startsWith(QStringLiteral("ja")))
        return QStringLiteral("Noto Sans CJK JP");
    if (code.startsWith(QStringLiteral("ko")))
        return QStringLiteral("Noto Sans CJK KR");
    return QStringLiteral("Noto Sans");
}

QString Lang::bubbleFont()
{
    return QStringLiteral("Comic Sans MS");
}
