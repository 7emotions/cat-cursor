#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

class Lang
{
public:
    struct Language {
        QString id, code, name, author, file;
        QHash<QString, QString> texts;
    };

    static const Language &english();
    static const QList<Language> &all();
    static void reload();
    static void use(const QString &id);
    static const Language &now();
    static QString match(const QStringList &wanted);
    static QString L(const QString &key, const QStringList &fill = {});
    static QString templateText();
    static bool addFile(const QString &path, QString *id, QString *error);
    static bool removeAdded(const Language &language);
    static QString interfaceFont();
    static QString bubbleFont();
};
