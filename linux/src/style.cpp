#include "style.h"

#include "lang.h"

#include <QJsonArray>
#include <QUuid>

#include <cmath>

namespace cat {

QString animalName(Animal a)
{
    switch (a) {
    case Animal::cat: return QStringLiteral("cat");
    case Animal::fox: return QStringLiteral("fox");
    case Animal::bunny: return QStringLiteral("bunny");
    case Animal::bear: return QStringLiteral("bear");
    case Animal::dog: return QStringLiteral("dog");
    case Animal::picture: return QStringLiteral("picture");
    }
    return QStringLiteral("cat");
}

QString patternName(Pattern p)
{
    switch (p) {
    case Pattern::solid: return QStringLiteral("solid");
    case Pattern::tabby: return QStringLiteral("tabby");
    case Pattern::tuxedo: return QStringLiteral("tuxedo");
    case Pattern::patches: return QStringLiteral("patches");
    case Pattern::points: return QStringLiteral("points");
    case Pattern::spots: return QStringLiteral("spots");
    }
    return QStringLiteral("solid");
}

QString accessoryName(Accessory a)
{
    switch (a) {
    case Accessory::none: return QStringLiteral("none");
    case Accessory::collar: return QStringLiteral("collar");
    case Accessory::bow: return QStringLiteral("bow");
    case Accessory::santa: return QStringLiteral("santa");
    }
    return QStringLiteral("none");
}

QStringList animalLabels()
{
    QStringList out;
    for (int i = 0; i <= int(Animal::picture); ++i)
        out << Lang::L(QStringLiteral("animal.") + animalName(Animal(i)));
    return out;
}

QStringList patternLabels()
{
    QStringList out;
    for (int i = 0; i <= int(Pattern::spots); ++i)
        out << Lang::L(QStringLiteral("pattern.") + patternName(Pattern(i)));
    return out;
}

QStringList accessoryLabels()
{
    QStringList out;
    for (int i = 0; i <= int(Accessory::santa); ++i)
        out << Lang::L(QStringLiteral("wear.") + accessoryName(Accessory(i)));
    return out;
}

QString wordFor(Animal a)
{
    switch (a) {
    case Animal::cat: return QStringLiteral("MEOW!");
    case Animal::fox: return QStringLiteral("YIP!");
    case Animal::bunny: return QStringLiteral("SQUEAK!");
    case Animal::bear: return QStringLiteral("ROAR!");
    case Animal::dog: return QStringLiteral("WOOF!");
    case Animal::picture: return QStringLiteral("RIBBIT!");
    }
    return QStringLiteral("MEOW!");
}

const std::vector<Style> &builtins()
{
    static const std::vector<Style> list = [] {
        std::vector<Style> v;
        v.push_back(Style{});

        Style s = Style{};
        s.id = QStringLiteral("marmalade"); s.name = QStringLiteral("Marmalade"); s.pattern = Pattern::tabby;
        s.fur = QStringLiteral("F08C2E"); s.fur2 = QStringLiteral("B9531A"); s.eye = QStringLiteral("FFFFFF");
        s.pupil = QStringLiteral("1A1210"); s.pupilSize = 0.84f; s.inner = QStringLiteral("F6B07A");
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("tuxedo"); s.name = QStringLiteral("Tuxedo"); s.pattern = Pattern::tuxedo;
        s.fur = QStringLiteral("17181C"); s.fur2 = QStringLiteral("FBFAF6"); s.eye = QStringLiteral("8CCB5E");
        s.pupil = QStringLiteral("0B0B0B"); s.pupilSize = 0.7f; s.outline = QStringLiteral("D9DCE3");
        s.inner = QStringLiteral("E9A7A7"); s.nose = true; s.accessory = Accessory::bow;
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("calico"); s.name = QStringLiteral("Calico"); s.pattern = Pattern::patches;
        s.fur = QStringLiteral("FBF5EA"); s.fur2 = QStringLiteral("E58A3A"); s.eye = QStringLiteral("5B9E6B");
        s.pupil = QStringLiteral("171310"); s.pupilSize = 0.74f; s.outline = QStringLiteral("C9BBA6");
        s.inner = QStringLiteral("F2B6AC"); s.nose = true;
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("siamese"); s.name = QStringLiteral("Siamese"); s.pattern = Pattern::points;
        s.fur = QStringLiteral("EFE2CC"); s.fur2 = QStringLiteral("4A382F"); s.eye = QStringLiteral("6FB6E8");
        s.pupil = QStringLiteral("14202B"); s.pupilSize = 0.62f; s.inner = QStringLiteral("6B5145");
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("smoke"); s.name = QStringLiteral("Smoke"); s.pattern = Pattern::tabby;
        s.fur = QStringLiteral("8E97A3"); s.fur2 = QStringLiteral("59626F"); s.eye = QStringLiteral("F2D24B");
        s.pupil = QStringLiteral("15181C"); s.pupilSize = 0.66f; s.inner = QStringLiteral("C8A3A6");
        s.nose = true; s.accessory = Accessory::collar; s.chub = 1.1f;
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("fox"); s.name = QStringLiteral("Fox"); s.animal = Animal::fox; s.pattern = Pattern::tuxedo;
        s.fur = QStringLiteral("E2642B"); s.fur2 = QStringLiteral("FFF6EA"); s.eye = QStringLiteral("2A1712");
        s.pupil = QStringLiteral("1A0E0A"); s.pupilSize = 0.9f; s.eyeSize = 0.85f; s.inner = QStringLiteral("3A2019");
        s.nose = true; s.ears = 1.05f; s.tail = 1.05f; s.fluff = 2.6f; s.word = QStringLiteral("YIP!");
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("bunny"); s.name = QStringLiteral("Bunny"); s.animal = Animal::bunny;
        s.fur = QStringLiteral("FFF9F3"); s.fur2 = QStringLiteral("F3DCD3"); s.eye = QStringLiteral("3A2B2B");
        s.pupil = QStringLiteral("241919"); s.pupilSize = 0.9f; s.outline = QStringLiteral("D9C6BF");
        s.inner = QStringLiteral("F6B8BE"); s.nose = true; s.accent = QStringLiteral("F08CA0");
        s.word = QStringLiteral("SQUEAK!");
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("bear"); s.name = QStringLiteral("Bear"); s.animal = Animal::bear;
        s.fur = QStringLiteral("8A5A3A"); s.fur2 = QStringLiteral("D9B48C"); s.eye = QStringLiteral("20130C");
        s.pupil = QStringLiteral("160C07"); s.pupilSize = 0.9f; s.eyeSize = 0.8f; s.inner = QStringLiteral("D9B48C");
        s.nose = true; s.chub = 1.18f; s.word = QStringLiteral("ROAR!");
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("puppy"); s.name = QStringLiteral("Puppy"); s.animal = Animal::dog; s.pattern = Pattern::patches;
        s.fur = QStringLiteral("FFF4E2"); s.fur2 = QStringLiteral("A86A3D"); s.eye = QStringLiteral("2A1B12");
        s.pupil = QStringLiteral("1B110B"); s.pupilSize = 0.9f; s.outline = QStringLiteral("CDB79C");
        s.inner = QStringLiteral("A86A3D"); s.nose = true; s.accessory = Accessory::collar;
        s.accessoryColor = QStringLiteral("3E8EDE"); s.word = QStringLiteral("WOOF!");
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("santa"); s.name = QStringLiteral("Santa Paws"); s.accessory = Accessory::santa;
        v.push_back(s);

        s = Style{};
        s.id = QStringLiteral("frog"); s.name = QStringLiteral("Emoji"); s.animal = Animal::picture;
        s.word = QStringLiteral("RIBBIT!");
        v.push_back(s);
        return v;
    }();
    return list;
}

bool isBuiltin(const Style &s)
{
    for (const Style &b : builtins())
        if (b.id == s.id)
            return true;
    return false;
}

QString title(const Style &s)
{
    for (const Style &b : builtins())
        if (b.id == s.id && b.name == s.name)
            return Lang::L(QStringLiteral("style.") + s.id);
    return s.name;
}

QString says(const Style &s)
{
    static const QHash<QString, QString> words = {
        {QStringLiteral("MEOW!"), QStringLiteral("meow")}, {QStringLiteral("YIP!"), QStringLiteral("yip")},
        {QStringLiteral("SQUEAK!"), QStringLiteral("squeak")}, {QStringLiteral("ROAR!"), QStringLiteral("roar")},
        {QStringLiteral("WOOF!"), QStringLiteral("woof")}, {QStringLiteral("HEY!"), QStringLiteral("hey")},
        {QStringLiteral("RIBBIT!"), QStringLiteral("ribbit")}, {QStringLiteral("ZAP!"), QStringLiteral("zap")},
        {QStringLiteral("FWOOSH!"), QStringLiteral("fwoosh")}, {QStringLiteral("BRRR!"), QStringLiteral("brrr")},
        {QStringLiteral("BOOM!"), QStringLiteral("boom")}, {QStringLiteral("POOF!"), QStringLiteral("poof")},
        {QStringLiteral("TA-DA!"), QStringLiteral("tada")},
    };
    const auto it = words.find(s.word);
    return it == words.end() ? s.word : Lang::L(QStringLiteral("word.") + it.value());
}

QString key(const Style &s)
{
    auto f = [](float v) { return QString::number(double(v), 'f', 5); };
    return QStringList{s.id, s.name, animalName(s.animal), patternName(s.pattern), s.fur, s.fur2, s.eye, s.pupil,
                       f(s.pupilSize), f(s.eyeSize), s.outline, f(s.outlineWidth), s.inner,
                       s.nose ? QStringLiteral("1") : QStringLiteral("0"), s.accent, accessoryName(s.accessory),
                       s.accessoryColor, f(s.chub), f(s.head), f(s.ears), f(s.tail), f(s.fluff), s.word, s.emoji,
                       s.imageFile}
        .join(u'|');
}

QJsonObject toJson(const Style &s)
{
    QJsonObject o;
    o[QStringLiteral("id")] = s.id;
    o[QStringLiteral("name")] = s.name;
    o[QStringLiteral("animal")] = animalName(s.animal);
    o[QStringLiteral("pattern")] = int(s.pattern);
    o[QStringLiteral("fur")] = s.fur;
    o[QStringLiteral("fur2")] = s.fur2;
    o[QStringLiteral("eye")] = s.eye;
    o[QStringLiteral("pupil")] = s.pupil;
    o[QStringLiteral("pupilSize")] = double(s.pupilSize);
    o[QStringLiteral("eyeSize")] = double(s.eyeSize);
    o[QStringLiteral("outline")] = s.outline;
    o[QStringLiteral("outlineWidth")] = double(s.outlineWidth);
    o[QStringLiteral("inner")] = s.inner;
    o[QStringLiteral("nose")] = s.nose;
    o[QStringLiteral("accent")] = s.accent;
    o[QStringLiteral("accessory")] = accessoryName(s.accessory);
    o[QStringLiteral("accessoryColor")] = s.accessoryColor;
    o[QStringLiteral("chub")] = double(s.chub);
    o[QStringLiteral("head")] = double(s.head);
    o[QStringLiteral("ears")] = double(s.ears);
    o[QStringLiteral("tail")] = double(s.tail);
    o[QStringLiteral("fluff")] = double(s.fluff);
    o[QStringLiteral("word")] = s.word;
    o[QStringLiteral("emoji")] = s.emoji;
    if (!s.imageFile.isEmpty())
        o[QStringLiteral("imageFile")] = s.imageFile;
    return o;
}

Style fromJson(const QJsonObject &o)
{
    Style s;
    s.id = o.value(QStringLiteral("id")).toString(s.id);
    s.name = o.value(QStringLiteral("name")).toString(s.name);
    const QString animal = o.value(QStringLiteral("animal")).toString();
    for (int i = 0; i <= int(Animal::picture); ++i)
        if (animalName(Animal(i)) == animal)
            s.animal = Animal(i);
    const QJsonValue pattern = o.value(QStringLiteral("pattern"));
    if (pattern.isDouble()) {
        const int p = pattern.toInt();
        if (p >= 0 && p <= int(Pattern::spots))
            s.pattern = Pattern(p);
    } else {
        for (int i = 0; i <= int(Pattern::spots); ++i)
            if (patternName(Pattern(i)) == pattern.toString())
                s.pattern = Pattern(i);
    }
    s.fur = o.value(QStringLiteral("fur")).toString(s.fur);
    s.fur2 = o.value(QStringLiteral("fur2")).toString(s.fur2);
    s.eye = o.value(QStringLiteral("eye")).toString(s.eye);
    s.pupil = o.value(QStringLiteral("pupil")).toString(s.pupil);
    s.pupilSize = float(o.value(QStringLiteral("pupilSize")).toDouble(s.pupilSize));
    s.eyeSize = float(o.value(QStringLiteral("eyeSize")).toDouble(s.eyeSize));
    s.outline = o.value(QStringLiteral("outline")).toString(s.outline);
    s.outlineWidth = float(o.value(QStringLiteral("outlineWidth")).toDouble(s.outlineWidth));
    s.inner = o.value(QStringLiteral("inner")).toString(s.inner);
    s.nose = o.value(QStringLiteral("nose")).toBool(s.nose);
    s.accent = o.value(QStringLiteral("accent")).toString(s.accent);
    const QString accessory = o.value(QStringLiteral("accessory")).toString();
    for (int i = 0; i <= int(Accessory::santa); ++i)
        if (accessoryName(Accessory(i)) == accessory)
            s.accessory = Accessory(i);
    s.accessoryColor = o.value(QStringLiteral("accessoryColor")).toString(s.accessoryColor);
    s.chub = float(o.value(QStringLiteral("chub")).toDouble(s.chub));
    s.head = float(o.value(QStringLiteral("head")).toDouble(s.head));
    s.ears = float(o.value(QStringLiteral("ears")).toDouble(s.ears));
    s.tail = float(o.value(QStringLiteral("tail")).toDouble(s.tail));
    s.fluff = float(o.value(QStringLiteral("fluff")).toDouble(s.fluff));
    s.word = o.value(QStringLiteral("word")).toString(s.word);
    s.emoji = o.value(QStringLiteral("emoji")).toString(s.emoji);
    s.imageFile = o.value(QStringLiteral("imageFile")).toString();
    return s;
}

QString hex(int r, int g, int b)
{
    return QStringLiteral("%1%2%3")
        .arg(std::clamp(r, 0, 255), 2, 16, QLatin1Char('0'))
        .arg(std::clamp(g, 0, 255), 2, 16, QLatin1Char('0'))
        .arg(std::clamp(b, 0, 255), 2, 16, QLatin1Char('0'))
        .toUpper();
}

QColor rgb(const QString &hex, double alpha)
{
    bool ok = false;
    const uint v = hex.toUInt(&ok, 16);
    return QColor(int((v >> 16) & 255), int((v >> 8) & 255), int(v & 255),
                  int(std::clamp(alpha, 0.0, 1.0) * 255));
}

V4 vec(const QString &hex)
{
    const QColor c = rgb(hex);
    return {float(c.red()) / 255.0f, float(c.green()) / 255.0f, float(c.blue()) / 255.0f, 1};
}

Style surprise()
{
    static const char *names[] = {"Biscuit", "Mochi", "Noodle", "Pebble", "Clover", "Pepper", "Mango", "Tofu"};
    static const Animal animals[] = {Animal::cat, Animal::cat, Animal::cat, Animal::fox, Animal::bunny, Animal::bear, Animal::dog};
    Style s;
    s.id = QUuid::createUuid().toString(QUuid::WithoutBraces).toUpper();
    s.name = QString::fromLatin1(names[int(randomd(0, 8)) % 8]);
    s.animal = animals[int(randomd(0, 7)) % 7];
    s.word = wordFor(s.animal);
    s.pattern = Pattern(int(randomd(0, 6)) % 6);
    const double h = randomd(0, 1);
    const bool dark = int(randomd(0, 2)) % 2 == 0;
    auto hsb = [](double hh, double sat, double b) {
        hh = (hh - std::floor(hh)) * 6;
        auto f = [&](double n) {
            const double k = std::fmod(n + hh, 6.0);
            return b - b * sat * std::max(0.0, std::min(std::min(k, 4 - k), 1.0));
        };
        return hex(int(std::lround(f(5) * 255)), int(std::lround(f(3) * 255)), int(std::lround(f(1) * 255)));
    };
    s.fur = hsb(h, randomd(0.15, 0.7), dark ? randomd(0.1, 0.35) : randomd(0.75, 1));
    s.fur2 = hsb(h + randomd(-0.08, 0.08), randomd(0.2, 0.7), dark ? randomd(0.6, 1) : randomd(0.3, 0.6));
    s.eye = hsb(h + 0.5, 0.65, 0.95);
    s.pupil = QStringLiteral("101010");
    s.pupilSize = float(randomd(0.6, 0.85));
    s.inner = hsb(0.98, 0.3, 0.92);
    s.nose = int(randomd(0, 2)) % 2 == 0;
    s.accent = s.eye;
    s.accessory = Accessory(int(randomd(0, 4)) % 4);
    s.accessoryColor = hsb(h + 0.35, 0.75, 0.85);
    s.chub = float(randomd(0.88, 1.22));
    s.head = float(randomd(0.9, 1.15));
    s.ears = float(randomd(0.8, 1.25));
    s.tail = float(randomd(0.7, 1.2));
    s.fluff = s.animal == Animal::fox ? 2.4f : float(randomd(0.9, 1.9));
    return s;
}

}
