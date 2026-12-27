#pragma once

#include "maths.h"

#include <QColor>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <vector>

namespace cat {

enum class Animal { cat, fox, bunny, bear, dog, picture };
enum class Pattern { solid, tabby, tuxedo, patches, points, spots };
enum class Accessory { none, collar, bow, santa };

struct Style {
    QString id = QStringLiteral("midnight");
    QString name = QStringLiteral("Midnight");
    Animal animal = Animal::cat;
    Pattern pattern = Pattern::solid;
    QString fur = QStringLiteral("050505"), fur2 = QStringLiteral("2A2A2A");
    QString eye = QStringLiteral("E5B437"), pupil = QStringLiteral("050505");
    float pupilSize = 0.68f, eyeSize = 1;
    QString outline = QStringLiteral("FAFAF7");
    float outlineWidth = 1;
    QString inner = QStringLiteral("161616");
    bool nose = false;
    QString accent = QStringLiteral("E5B437");
    Accessory accessory = Accessory::none;
    QString accessoryColor = QStringLiteral("D8392F");
    float chub = 1, head = 1, ears = 1, tail = 1, fluff = 1;
    QString word = QStringLiteral("MEOW!");
    QString emoji = QStringLiteral("\U0001F438");
    QString imageFile;
};

const std::vector<Style> &builtins();
QString animalName(Animal a);
QString patternName(Pattern p);
QString accessoryName(Accessory a);
QStringList animalLabels();
QStringList patternLabels();
QStringList accessoryLabels();
QString wordFor(Animal a);
QString title(const Style &s);
QString says(const Style &s);
bool isBuiltin(const Style &s);
QString key(const Style &s);
QJsonObject toJson(const Style &s);
Style fromJson(const QJsonObject &o);
Style surprise();
QColor rgb(const QString &hex, double alpha = 1);
V4 vec(const QString &hex);
QString hex(int r, int g, int b);

}
