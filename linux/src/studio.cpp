#include "studio.h"

#include "lang.h"
#include "paths.h"
#include "still.h"
#include "toys.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QFileDialog>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QTabWidget>
#include <QVBoxLayout>

#include <cmath>

Studio::Studio(Model *model, QWidget *parent) : QWidget(parent), m_model(model)
{
    setWindowTitle(QStringLiteral("Cat Cursor"));
    resize(1000, 740);
    setMinimumSize(900, 660);
    QFont font;
    font.setFamilies({Lang::interfaceFont(), QStringLiteral("Noto Sans"), QStringLiteral("DejaVu Sans")});
    font.setPointSize(10);
    setFont(font);

    m_toyKeys = {{QStringLiteral("none"), QStringLiteral("toy.none")}, {QStringLiteral("any"), QStringLiteral("toy.any")},
                 {QStringLiteral("yarn"), QStringLiteral("toy.yarn")}, {QStringLiteral("mouse"), QStringLiteral("toy.mouse")},
                 {QStringLiteral("feather"), QStringLiteral("toy.feather")}, {QStringLiteral("fish"), QStringLiteral("toy.fish")}};
    m_animalKeys = {{QStringLiteral("cat"), QStringLiteral("animal.cat")}, {QStringLiteral("fox"), QStringLiteral("animal.fox")},
                    {QStringLiteral("bunny"), QStringLiteral("animal.bunny")}, {QStringLiteral("bear"), QStringLiteral("animal.bear")},
                    {QStringLiteral("dog"), QStringLiteral("animal.dog")}, {QStringLiteral("picture"), QStringLiteral("animal.picture")}};
    m_patternKeys = {{QStringLiteral("solid"), QStringLiteral("pattern.solid")}, {QStringLiteral("tabby"), QStringLiteral("pattern.tabby")},
                     {QStringLiteral("tuxedo"), QStringLiteral("pattern.tuxedo")}, {QStringLiteral("patches"), QStringLiteral("pattern.patches")},
                     {QStringLiteral("points"), QStringLiteral("pattern.points")}, {QStringLiteral("spots"), QStringLiteral("pattern.spots")}};
    m_accessoryKeys = {{QStringLiteral("none"), QStringLiteral("wear.none")}, {QStringLiteral("collar"), QStringLiteral("wear.collar")},
                       {QStringLiteral("bow"), QStringLiteral("wear.bow")}, {QStringLiteral("santa"), QStringLiteral("wear.santa")}};

    auto *root = new QVBoxLayout(this);

    auto *top = new QHBoxLayout();
    m_power = new QPushButton(this);
    m_power->setCheckable(true);
    m_power->setMinimumWidth(140);
    connect(m_power, &QPushButton::clicked, this, [this](bool checked) {
        if (!m_filling)
            m_model->toggle(checked);
    });
    top->addWidget(m_power);
    auto *title = new QLabel(QStringLiteral("Cat Cursor"), this);
    QFont titleFont = title->font();
    titleFont.setBold(true);
    titleFont.setPointSize(16);
    title->setFont(titleFont);
    top->addWidget(title);
    top->addStretch(1);

    auto *langBox = new QHBoxLayout();
    langBox->addWidget(addLabel(QStringLiteral("language.title"), this));
    m_language = new QComboBox(this);
    m_language->setMinimumWidth(150);
    connect(m_language, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (m_filling || idx < 0)
            return;
        m_model->speak(m_language->itemData(idx).toString());
    });
    langBox->addWidget(m_language);
    top->addLayout(langBox);

    auto *lookBox = new QHBoxLayout();
    lookBox->addWidget(addLabel(QStringLiteral("look.title"), this));
    m_look = new QComboBox(this);
    connect(m_look, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (m_filling || idx < 0)
            return;
        const QString look = idx == 0 ? QStringLiteral("yarn") : QStringLiteral("parts");
        m_model->change([&](Settings &s) { s.look = look; });
    });
    lookBox->addWidget(m_look);
    top->addLayout(lookBox);
    root->addLayout(top);

    auto *body = new QHBoxLayout();
    root->addLayout(body, 1);

    auto *left = new QVBoxLayout();
    m_preview = new QLabel(this);
    m_preview->setFixedSize(360, 330);
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setStyleSheet(QStringLiteral("background:#FBF1E6;border-radius:16px;"));
    left->addWidget(m_preview, 0, Qt::AlignHCenter);
    auto *wordsRow = new QHBoxLayout();
    m_badge = new QLabel(this);
    m_badge->setFixedSize(48, 48);
    wordsRow->addWidget(m_badge);
    m_wordsLabel = new QLabel(this);
    wordsRow->addWidget(m_wordsLabel);
    wordsRow->addStretch(1);
    left->addLayout(wordsRow);

    auto *galleryTitle = addLabel(QStringLiteral("gallery.title"), this);
    left->addWidget(galleryTitle);
    m_gallery = new QListWidget(this);
    m_gallery->setViewMode(QListView::IconMode);
    m_gallery->setFlow(QListView::LeftToRight);
    m_gallery->setMovement(QListView::Static);
    m_gallery->setResizeMode(QListView::Adjust);
    m_gallery->setWrapping(false);
    m_gallery->setIconSize(QSize(78, 78));
    m_gallery->setGridSize(QSize(96, 104));
    m_gallery->setFixedHeight(118);
    m_gallery->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_gallery->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    connect(m_gallery, &QListWidget::currentRowChanged, this, [this](int row) {
        if (m_filling || row < 0)
            return;
        const QString id = m_gallery->item(row)->data(Qt::UserRole).toString();
        if (id != m_model->settings().selected)
            m_model->select(id);
    });
    left->addWidget(m_gallery);

    auto *galleryButtons = new QHBoxLayout();
    m_delete = addButton(QStringLiteral("gallery.delete"), this);
    connect(m_delete, &QPushButton::clicked, this, [this] {
        const cat::Style s = m_model->current();
        if (QMessageBox::warning(this, Lang::L(QStringLiteral("delete.title")),
                                 Lang::L(QStringLiteral("delete.ask"), {QStringLiteral("name"), cat::title(s)}) + QStringLiteral(" ") +
                                     Lang::L(QStringLiteral("delete.warning")),
                                 QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Ok)
            m_model->remove(s);
    });
    galleryButtons->addWidget(m_delete);
    auto *copy = addButton(QStringLiteral("gallery.copy"), this);
    connect(copy, &QPushButton::clicked, this, [this] { m_model->duplicate(); });
    galleryButtons->addWidget(copy);
    auto *surprise = addButton(QStringLiteral("gallery.surprise"), this);
    connect(surprise, &QPushButton::clicked, this, [this] { m_model->add(cat::surprise()); });
    galleryButtons->addWidget(surprise);
    left->addLayout(galleryButtons);
    left->addStretch(1);
    body->addLayout(left, 0);

    auto *tabs = new QTabWidget(this);
    tabs->addTab(makeCursorTab(), Lang::L(QStringLiteral("tab.cursor")));
    tabs->addTab(makeStyleTab(), Lang::L(QStringLiteral("tab.style")));
    connect(m_model, &Model::spoke, tabs, [tabs] {
        tabs->setTabText(0, Lang::L(QStringLiteral("tab.cursor")));
        tabs->setTabText(1, Lang::L(QStringLiteral("tab.style")));
    });
    body->addWidget(tabs, 1);

    connect(m_model, &Model::changed, this, &Studio::refresh);
    connect(m_model, &Model::toggled, this, &Studio::refresh);
    connect(m_model, &Model::spoke, this, &Studio::refresh);
    refresh();
}

QLabel *Studio::addLabel(const QString &key, QWidget *parent)
{
    auto *label = new QLabel(parent);
    m_words.append([label, key] { label->setText(Lang::L(key)); });
    return label;
}

QCheckBox *Studio::addCheck(const QString &key, QWidget *parent)
{
    auto *check = new QCheckBox(parent);
    m_words.append([check, key] { check->setText(Lang::L(key)); });
    return check;
}

QPushButton *Studio::addButton(const QString &key, QWidget *parent)
{
    auto *button = new QPushButton(parent);
    m_words.append([button, key] { button->setText(Lang::L(key)); });
    return button;
}

QSlider *makeSlider(QWidget *parent, int lo, int hi)
{
    auto *slider = new QSlider(Qt::Horizontal, parent);
    slider->setRange(lo, hi);
    slider->setMinimumWidth(160);
    return slider;
}

QPushButton *Studio::makeColorButton(const std::function<QString()> &get, const std::function<void(const QString &)> &put)
{
    auto *button = new QPushButton(this);
    button->setFixedSize(56, 26);
    button->setCursor(Qt::PointingHandCursor);
    connect(button, &QPushButton::clicked, this, [this, get, put] { pickColor(Lang::L(QStringLiteral("edit.anyColour")), get, put); });
    return button;
}

void Studio::syncColorButtons()
{
    const cat::Style &s = m_model->current();
    auto paint = [](QPushButton *b, const QString &hex) {
        b->setStyleSheet(QStringLiteral("background-color:#%1;border:1px solid #444;border-radius:6px;").arg(hex));
    };
    paint(m_fur, s.fur);
    paint(m_fur2, s.fur2);
    paint(m_inner, s.inner);
    paint(m_eye, s.eye);
    paint(m_pupil, s.pupil);
    paint(m_accessoryColor, s.accessoryColor);
    paint(m_outlineColor, s.outline);
    paint(m_accent, s.accent);
}

void Studio::pickColor(const QString &title, const std::function<QString()> &get, const std::function<void(const QString &)> &put)
{
    const QColor chosen = QColorDialog::getColor(cat::rgb(get()), this, title);
    if (!chosen.isValid())
        return;
    put(cat::hex(chosen.red(), chosen.green(), chosen.blue()));
}

QWidget *Studio::makeCursorTab()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto *page = new QWidget(scroll);
    auto *form = new QFormLayout(page);
    form->setLabelAlignment(Qt::AlignLeft);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_size = makeSlider(page, 36, 150);
    connect(m_size, &QSlider::valueChanged, this, [this](int v) {
        if (!m_filling)
            m_model->change([v](Settings &s) { s.size = v; });
    });
    form->addRow(addLabel(QStringLiteral("cursor.size"), page), m_size);

    m_opacity = makeSlider(page, 30, 100);
    connect(m_opacity, &QSlider::valueChanged, this, [this](int v) {
        if (!m_filling)
            m_model->change([v](Settings &s) { s.opacity = v / 100.0; });
    });
    form->addRow(addLabel(QStringLiteral("cursor.opacity"), page), m_opacity);

    m_toy = new QComboBox(page);
    connect(m_toy, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (m_filling || idx < 0)
            return;
        const QString name = m_toy->itemData(idx).toString();
        m_model->change([name](Settings &s) { s.toy = name; });
    });
    form->addRow(addLabel(QStringLiteral("toy.title"), page), m_toy);

    m_hidePointer = addCheck(QStringLiteral("cursor.hideArrow"), page);
    connect(m_hidePointer, &QCheckBox::toggled, this, [this](bool on) {
        if (!m_filling)
            m_model->change([on](Settings &s) { s.hidePointer = on; });
    });
    form->addRow(m_hidePointer);

    m_showDot = addCheck(QStringLiteral("cursor.dot"), page);
    connect(m_showDot, &QCheckBox::toggled, this, [this](bool on) {
        if (!m_filling)
            m_model->change([on](Settings &s) { s.showDot = on; });
    });
    form->addRow(m_showDot);

    m_hideTyping = addCheck(QStringLiteral("cursor.typing"), page);
    connect(m_hideTyping, &QCheckBox::toggled, this, [this](bool on) {
        if (!m_filling)
            m_model->change([on](Settings &s) { s.hideTyping = on; });
    });
    form->addRow(m_hideTyping);

    m_naps = addCheck(QStringLiteral("cursor.naps"), page);
    connect(m_naps, &QCheckBox::toggled, this, [this](bool on) {
        if (!m_filling)
            m_model->change([on](Settings &s) { s.naps = on; });
    });
    form->addRow(m_naps);

    m_sounds = addCheck(QStringLiteral("cursor.sounds"), page);
    connect(m_sounds, &QCheckBox::toggled, this, [this](bool on) {
        if (m_filling)
            return;
        m_model->change([on](Settings &s) { s.sounds = on; });
        if (on)
            m_model->sound(cat::Act::meow);
    });
    form->addRow(m_sounds);

    m_volume = makeSlider(page, 5, 100);
    connect(m_volume, &QSlider::valueChanged, this, [this](int v) {
        if (!m_filling)
            m_model->change([v](Settings &s) { s.soundVolume = v / 100.0; });
    });
    connect(m_volume, &QSlider::sliderReleased, this, [this] { m_model->sound(cat::Act::meow); });
    form->addRow(addLabel(QStringLiteral("cursor.volume"), page), m_volume);

    m_login = addCheck(QStringLiteral("cursor.login"), page);
    connect(m_login, &QCheckBox::toggled, this, [this](bool on) {
        if (m_filling)
            return;
        if (!m_model->setAtLogin(on))
            QMessageBox::warning(this, QStringLiteral("Cat Cursor"), Lang::L(QStringLiteral("cursor.loginRefused"), {QStringLiteral("reason"), QString()}));
        refresh();
    });
    form->addRow(m_login);

    auto *shortcut = new QLabel(page);
    shortcut->setWordWrap(true);
    m_words.append([shortcut] { shortcut->setText(Lang::L(QStringLiteral("cursor.shortcut"), {QStringLiteral("keys"), QStringLiteral("Ctrl + Alt + Shift + C")})); });
    form->addRow(shortcut);

    auto *actions = new QHBoxLayout();
    m_yarnButton = addButton(QStringLiteral("menu.yarnThrow"), page);
    connect(m_yarnButton, &QPushButton::clicked, this, &Studio::yarnToggled);
    actions->addWidget(m_yarnButton);
    m_quitButton = addButton(QStringLiteral("menu.quit"), page);
    connect(m_quitButton, &QPushButton::clicked, this, &Studio::quitRequested);
    actions->addWidget(m_quitButton);
    actions->addStretch(1);
    form->addRow(actions);
    scroll->setWidget(page);
    return scroll;
}

QWidget *Studio::makeStyleTab()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto *page = new QWidget(scroll);
    auto *form = new QFormLayout(page);
    form->setLabelAlignment(Qt::AlignLeft);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    m_name = new QLineEdit(page);
    connect(m_name, &QLineEdit::textEdited, this, [this](const QString &v) {
        if (!m_filling)
            applyEdit([&](cat::Style &s) { if (v != cat::title(s) && v != s.name) s.name = v; });
    });
    form->addRow(addLabel(QStringLiteral("edit.name"), page), m_name);
    auto *note = addLabel(QStringLiteral("edit.copyNote"), page);
    note->setWordWrap(true);
    form->addRow(note);

    m_animal = new QComboBox(page);
    connect(m_animal, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (m_filling || idx < 0)
            return;
        const int target = idx;
        applyEdit([target](cat::Style &s) {
            const cat::Animal a = cat::Animal(target);
            if (s.word == cat::wordFor(s.animal))
                s.word = cat::wordFor(a);
            if (a == cat::Animal::fox)
                s.fluff = 2.4f;
            else if (s.animal == cat::Animal::fox)
                s.fluff = 1;
            s.animal = a;
            if (s.animal == cat::Animal::picture && s.imageFile.isEmpty() && s.emoji.isEmpty())
                s.emoji = QStringLiteral("\U0001F438");
        });
    });
    form->addRow(addLabel(QStringLiteral("edit.character"), page), m_animal);

    m_pattern = new QComboBox(page);
    connect(m_pattern, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (m_filling || idx < 0)
            return;
        const int target = idx;
        applyEdit([target](cat::Style &s) { s.pattern = cat::Pattern(target); });
    });
    form->addRow(addLabel(QStringLiteral("edit.pattern"), page), m_pattern);

    auto addColor = [&](const QString &key, QPushButton *&button, std::function<QString()> get, std::function<void(const QString &)> put) {
        button = makeColorButton(get, put);
        form->addRow(addLabel(key, page), button);
    };
    addColor(QStringLiteral("edit.mainColour"), m_fur, [this] { return m_model->current().fur; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.fur = v; }); });
    addColor(QStringLiteral("edit.secondColour"), m_fur2, [this] { return m_model->current().fur2; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.fur2 = v; }); });
    addColor(QStringLiteral("edit.insideEars"), m_inner, [this] { return m_model->current().inner; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.inner = v; }); });

    auto addSlider = [&](const QString &key, QSlider *&slider, int lo, int hi, double scale,
                         std::function<double(const cat::Style &)> get, std::function<void(cat::Style &, double)> put) {
        slider = makeSlider(page, lo, hi);
        connect(slider, &QSlider::valueChanged, this, [this, scale, put](int v) {
            if (!m_filling)
                applyEdit([&](cat::Style &s) { put(s, v * scale); });
        });
        form->addRow(addLabel(key, page), slider);
    };

    addSlider(QStringLiteral("edit.eyeSize"), m_eyeSize, 60, 140, 0.01,
              [](const cat::Style &s) { return double(s.eyeSize); }, [](cat::Style &s, double v) { s.eyeSize = float(v); });
    addSlider(QStringLiteral("edit.pupilSize"), m_pupilSize, 30, 95, 0.01,
              [](const cat::Style &s) { return double(s.pupilSize); }, [](cat::Style &s, double v) { s.pupilSize = float(v); });
    addColor(QStringLiteral("edit.eyes"), m_eye, [this] { return m_model->current().eye; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.eye = v; }); });
    addColor(QStringLiteral("edit.pupils"), m_pupil, [this] { return m_model->current().pupil; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.pupil = v; }); });

    m_nose = addCheck(QStringLiteral("edit.nose"), page);
    connect(m_nose, &QCheckBox::toggled, this, [this](bool on) {
        if (!m_filling)
            applyEdit([on](cat::Style &s) { s.nose = on; });
    });
    form->addRow(m_nose);

    addSlider(QStringLiteral("edit.body"), m_chub, 80, 135, 0.01,
              [](const cat::Style &s) { return double(s.chub); }, [](cat::Style &s, double v) { s.chub = float(v); });
    addSlider(QStringLiteral("edit.head"), m_head, 80, 125, 0.01,
              [](const cat::Style &s) { return double(s.head); }, [](cat::Style &s, double v) { s.head = float(v); });
    addSlider(QStringLiteral("edit.ears"), m_ears, 50, 150, 0.01,
              [](const cat::Style &s) { return double(s.ears); }, [](cat::Style &s, double v) { s.ears = float(v); });
    addSlider(QStringLiteral("edit.tail"), m_tail, 40, 130, 0.01,
              [](const cat::Style &s) { return double(s.tail); }, [](cat::Style &s, double v) { s.tail = float(v); });
    addSlider(QStringLiteral("edit.fluff"), m_fluff, 80, 300, 0.01,
              [](const cat::Style &s) { return double(s.fluff); }, [](cat::Style &s, double v) { s.fluff = float(v); });

    m_accessory = new QComboBox(page);
    connect(m_accessory, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        if (m_filling || idx < 0)
            return;
        const int target = idx;
        applyEdit([target](cat::Style &s) { s.accessory = cat::Accessory(target); });
    });
    form->addRow(addLabel(QStringLiteral("edit.wearing"), page), m_accessory);
    addColor(QStringLiteral("edit.itsColour"), m_accessoryColor, [this] { return m_model->current().accessoryColor; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.accessoryColor = v; }); });

    addSlider(QStringLiteral("edit.edgeWidth"), m_outlineWidth, 0, 200, 0.01,
              [](const cat::Style &s) { return double(s.outlineWidth); }, [](cat::Style &s, double v) { s.outlineWidth = float(v); });
    addColor(QStringLiteral("edit.edgeColour"), m_outlineColor, [this] { return m_model->current().outline; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.outline = v; }); });

    m_word = new QLineEdit(page);
    m_word->setMaxLength(10);
    connect(m_word, &QLineEdit::textEdited, this, [this](const QString &v) {
        if (!m_filling)
            applyEdit([&](cat::Style &s) { if (v != cat::says(s) && v != s.word) s.word = v; });
    });
    form->addRow(addLabel(QStringLiteral("edit.says"), page), m_word);
    addColor(QStringLiteral("edit.hearts"), m_accent, [this] { return m_model->current().accent; },
             [this](const QString &v) { applyEdit([&](cat::Style &s) { s.accent = v; }); });

    m_emoji = new QLineEdit(page);
    connect(m_emoji, &QLineEdit::textEdited, this, [this](const QString &v) {
        if (!m_filling)
            applyEdit([&](cat::Style &s) { s.emoji = v; s.imageFile.clear(); });
    });
    form->addRow(addLabel(QStringLiteral("edit.emoji"), page), m_emoji);
    auto *picture = addButton(QStringLiteral("edit.ownPicture"), page);
    connect(picture, &QPushButton::clicked, this, &Studio::choosePicture);
    form->addRow(picture);

    scroll->setWidget(page);
    return scroll;
}

void Studio::choosePicture()
{
    const QString path = QFileDialog::getOpenFileName(this, Lang::L(QStringLiteral("edit.ownPicture")), QString(),
                                                       QStringLiteral("Images (*.png *.jpg *.jpeg *.gif *.bmp *.webp)"));
    if (path.isEmpty())
        return;
    if (QImage(path).isNull()) {
        QMessageBox::warning(this, QStringLiteral("Cat Cursor"), Lang::L(QStringLiteral("picture.bad")));
        return;
    }
    m_model->usePicture(path);
}

void Studio::applyEdit(const std::function<void(cat::Style &)> &fn)
{
    m_model->edit(fn);
}

void Studio::retranslate()
{
    for (const auto &word : std::as_const(m_words))
        word();
    m_power->setText(Lang::L(m_model->settings().enabled ? QStringLiteral("state.on") : QStringLiteral("state.off")));
    m_yarnButton->setText(Lang::L(m_yarnActive ? QStringLiteral("menu.yarnAway") : QStringLiteral("menu.yarnThrow")));
    m_quitButton->setText(Lang::L(QStringLiteral("menu.quit")));
    m_language->blockSignals(true);
    m_language->clear();
    m_language->addItem(Lang::L(QStringLiteral("language.auto")), QString());
    for (const Lang::Language &l : Lang::all())
        m_language->addItem(l.name, l.id);
    m_language->blockSignals(false);
    m_look->blockSignals(true);
    m_look->clear();
    m_look->addItem(Lang::L(QStringLiteral("look.yarn")), QStringLiteral("yarn"));
    m_look->addItem(Lang::L(QStringLiteral("look.parts")), QStringLiteral("parts"));
    m_look->blockSignals(false);
    m_toy->blockSignals(true);
    m_toy->clear();
    for (const auto &p : m_toyKeys)
        m_toy->addItem(Lang::L(p.second), p.first);
    m_toy->blockSignals(false);
    m_animal->blockSignals(true);
    m_animal->clear();
    for (const auto &p : m_animalKeys)
        m_animal->addItem(Lang::L(p.second), p.first);
    m_animal->blockSignals(false);
    m_pattern->blockSignals(true);
    m_pattern->clear();
    for (const auto &p : m_patternKeys)
        m_pattern->addItem(Lang::L(p.second), p.first);
    m_pattern->blockSignals(false);
    m_accessory->blockSignals(true);
    m_accessory->clear();
    for (const auto &p : m_accessoryKeys)
        m_accessory->addItem(Lang::L(p.second), p.first);
    m_accessory->blockSignals(false);
}

void Studio::fillFromModel()
{
    m_filling = true;
    const Settings &set = m_model->settings();
    const cat::Style &s = m_model->current();

    m_power->setChecked(set.enabled);
    m_power->setText(Lang::L(set.enabled ? QStringLiteral("state.on") : QStringLiteral("state.off")));

    int idx = m_language->findData(set.language);
    m_language->setCurrentIndex(idx < 0 ? 0 : idx);
    idx = m_look->findData(set.look);
    m_look->setCurrentIndex(idx < 0 ? 0 : idx);
    idx = m_toy->findData(set.toy);
    m_toy->setCurrentIndex(idx < 0 ? 0 : idx);

    m_size->setValue(int(set.size));
    m_opacity->setValue(int(std::lround(set.opacity * 100)));
    m_hidePointer->setChecked(set.hidePointer);
    m_showDot->setChecked(set.showDot);
    m_showDot->setEnabled(set.hidePointer);
    m_hideTyping->setChecked(set.hideTyping);
    m_naps->setChecked(set.naps);
    m_sounds->setChecked(set.sounds);
    m_volume->setValue(int(std::lround(set.soundVolume * 100)));
    m_volume->setEnabled(set.sounds);
    m_login->setChecked(m_model->atLogin());

    m_name->setText(s.name);
    idx = m_animal->findData(cat::animalName(s.animal));
    m_animal->setCurrentIndex(idx < 0 ? 0 : idx);
    idx = m_pattern->findData(cat::patternName(s.pattern));
    m_pattern->setCurrentIndex(idx < 0 ? 0 : idx);
    idx = m_accessory->findData(cat::accessoryName(s.accessory));
    m_accessory->setCurrentIndex(idx < 0 ? 0 : idx);
    m_nose->setChecked(s.nose);
    m_eyeSize->setValue(int(std::lround(s.eyeSize * 100)));
    m_pupilSize->setValue(int(std::lround(s.pupilSize * 100)));
    m_chub->setValue(int(std::lround(s.chub * 100)));
    m_head->setValue(int(std::lround(s.head * 100)));
    m_ears->setValue(int(std::lround(s.ears * 100)));
    m_tail->setValue(int(std::lround(s.tail * 100)));
    m_fluff->setValue(int(std::lround(s.fluff * 100)));
    m_outlineWidth->setValue(int(std::lround(s.outlineWidth * 100)));
    m_word->setText(s.word);
    m_emoji->setText(s.emoji);
    syncColorButtons();
    m_filling = false;
}

void Studio::refreshGallery()
{
    const std::vector<cat::Style> all = m_model->all();
    const std::vector<cat::Style> &custom = m_model->custom();
    QStringList ids;
    std::vector<cat::Style> list;
    for (auto it = custom.rbegin(); it != custom.rend(); ++it) {
        list.push_back(*it);
        ids << it->id;
    }
    for (const cat::Style &b : cat::builtins()) {
        list.push_back(b);
        ids << b.id;
    }
    const QStringList existing = [&] {
        QStringList out;
        for (int i = 0; i < m_gallery->count(); ++i)
            out << m_gallery->item(i)->data(Qt::UserRole).toString();
        return out;
    }();
    if (existing != ids) {
        m_filling = true;
        m_gallery->clear();
        for (const cat::Style &s : list) {
            const QString k = cat::key(s);
            if (!m_icons.contains(k))
                m_icons.insert(k, QIcon(QPixmap::fromImage(Still::thumb(s, 144))));
            auto *item = new QListWidgetItem(m_icons.value(k), cat::title(s));
            item->setData(Qt::UserRole, s.id);
            item->setTextAlignment(Qt::AlignHCenter | Qt::AlignBottom);
            m_gallery->addItem(item);
        }
        m_filling = false;
    }
    m_filling = true;
    for (int i = 0; i < m_gallery->count(); ++i) {
        if (m_gallery->item(i)->data(Qt::UserRole).toString() == m_model->settings().selected) {
            m_gallery->setCurrentRow(i);
            break;
        }
    }
    m_filling = false;
    m_delete->setVisible(!cat::isBuiltin(m_model->current()));
}

void Studio::refreshPreview()
{
    const cat::Style &s = m_model->current();
    const QImage img = Still::image(s, cat::Act::idle, 0, -2.3f, 1.4);
    m_preview->setPixmap(QPixmap::fromImage(img));
    m_badge->setPixmap(QPixmap::fromImage(Still::badge(s, 48)));
    m_wordsLabel->setText(cat::says(s));
}

void Studio::setYarnActive(bool active)
{
    m_yarnActive = active;
    if (m_yarnButton)
        m_yarnButton->setText(Lang::L(active ? QStringLiteral("menu.yarnAway") : QStringLiteral("menu.yarnThrow")));
}

void Studio::refresh()
{
    retranslate();
    fillFromModel();
    refreshGallery();
    refreshPreview();
}
