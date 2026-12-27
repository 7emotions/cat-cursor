#pragma once

#include "model.h"

#include <QHash>
#include <QIcon>
#include <QWidget>

#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSlider;
class QTabWidget;

class Studio : public QWidget
{
    Q_OBJECT
public:
    explicit Studio(Model *model, QWidget *parent = nullptr);
    void refresh();
    void setYarnActive(bool active);

Q_SIGNALS:
    void yarnToggled();
    void quitRequested();

private:
    QLabel *addLabel(const QString &key, QWidget *parent);
    QCheckBox *addCheck(const QString &key, QWidget *parent);
    QPushButton *addButton(const QString &key, QWidget *parent);
    QWidget *makeCursorTab();
    QWidget *makeStyleTab();
    void retranslate();
    void fillFromModel();
    void refreshGallery();
    void refreshPreview();
    void applyEdit(const std::function<void(cat::Style &)> &fn);
    void pickColor(const QString &title, const std::function<QString()> &get, const std::function<void(const QString &)> &put);
    void choosePicture();
    QPushButton *makeColorButton(const std::function<QString()> &get, const std::function<void(const QString &)> &put);
    void syncColorButtons();

    Model *m_model;
    bool m_filling = false;
    QList<std::function<void()>> m_words;
    QHash<QString, QIcon> m_icons;
    QList<QPair<QString, QString>> m_toyKeys;
    QList<QPair<QString, QString>> m_animalKeys;
    QList<QPair<QString, QString>> m_patternKeys;
    QList<QPair<QString, QString>> m_accessoryKeys;

    QLabel *m_badge = nullptr;
    QLabel *m_preview = nullptr;
    QLabel *m_wordsLabel = nullptr;
    QListWidget *m_gallery = nullptr;
    QPushButton *m_delete = nullptr;
    QPushButton *m_power = nullptr;
    QPushButton *m_yarnButton = nullptr;
    QPushButton *m_quitButton = nullptr;
    bool m_yarnActive = false;
    QComboBox *m_language = nullptr;
    QComboBox *m_look = nullptr;
    QComboBox *m_toy = nullptr;

    QSlider *m_size = nullptr, *m_opacity = nullptr, *m_volume = nullptr;
    QCheckBox *m_hidePointer = nullptr, *m_showDot = nullptr, *m_hideTyping = nullptr, *m_naps = nullptr;
    QCheckBox *m_sounds = nullptr, *m_login = nullptr;

    QLineEdit *m_name = nullptr, *m_word = nullptr, *m_emoji = nullptr;
    QComboBox *m_animal = nullptr, *m_pattern = nullptr, *m_accessory = nullptr;
    QCheckBox *m_nose = nullptr;
    QPushButton *m_fur = nullptr, *m_fur2 = nullptr, *m_inner = nullptr, *m_eye = nullptr, *m_pupil = nullptr;
    QPushButton *m_accessoryColor = nullptr, *m_outlineColor = nullptr, *m_accent = nullptr;
    QSlider *m_eyeSize = nullptr, *m_pupilSize = nullptr, *m_chub = nullptr, *m_head = nullptr;
    QSlider *m_ears = nullptr, *m_tail = nullptr, *m_fluff = nullptr, *m_outlineWidth = nullptr;
};
