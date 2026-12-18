#include "mainwindow.h"
#include "theme.h"
#include "agentinfo.h"
#include "liquidglass.h"
#include <QComboBox>
#include <QButtonGroup>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QDateTime>
#include <QTextEdit>
#include <QPlainTextEdit>
#include <QTextCursor>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QShowEvent>
#include <QTimer>
#include <QRandomGenerator>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QFontMetrics>
#include <QFontDatabase>
#include <QDir>
#include <QTabWidget>
#include <QSettings>
#include <QCheckBox>
#include <QElapsedTimer>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QRadioButton>
#include <QPainter>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QPainterPath>
#include <QColor>
#include <QColorDialog>
#include <QFileDialog>
#include <QMovie>
#include <QStackedWidget>
#include <QGridLayout>
#include <QSet>
#include <QGuiApplication>
#include <QClipboard>
#include <QResizeEvent>
#include <QFormLayout>
#include <QSharedPointer>
#include <QRegularExpression>
#include <QCoreApplication>
#include <QStatusBar>
#include <QPointer>
#include <cmath>
#include <utility>
#include <functional>

using namespace Theme;

QWidget *MainWindow::buildSettingsPage()
{
    auto *page = new NetworkBackdrop(NetworkBackdrop::Surface::Window, this);

    auto *scroll = new QScrollArea(page);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet(QString(
                              "QScrollArea { background: transparent; border: none; }"
                              "QScrollBar:vertical { background: transparent; width: 8px; margin: 0px; }"
                              "QScrollBar::handle:vertical { background: %1; border-radius: 4px; min-height: 24px; }"
                              "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
                              ).arg(Glass::css(Glass::tokens().stroke)));
    scroll->viewport()->setStyleSheet("background: transparent;");

    auto *content = new QWidget(scroll);
    content->setStyleSheet("background: transparent;");
    auto *outer = new QVBoxLayout(content);
    outer->setContentsMargins(42, 36, 42, 36);
    outer->setSpacing(12);

    auto *backRow = new QHBoxLayout();
    auto *backButton = new QPushButton("← Назад к чату", content);
    backButton->setCursor(Qt::PointingHandCursor);
    backButton->setStyleSheet(QString(
                                  "QPushButton { background: transparent; color: %1; border: none; font-size: 13px; font-weight: 600; padding: 4px 0px; }"
                                  "QPushButton:hover { color: %2; }"
                                  ).arg(kTextSubtle, kAccent));
    connect(backButton, &QPushButton::clicked, this, &MainWindow::showMainView);
    backRow->addWidget(backButton);
    backRow->addStretch(1);
    outer->addLayout(backRow);

    auto *pageTitle = new QLabel("Настройки", content);
    pageTitle->setStyleSheet(QString("color: %1; font-size: 26px; font-weight: 700; border: none; background: transparent;").arg(kTextMain));
    outer->addWidget(pageTitle);

    auto pillButtonStyle = [](bool active) {
        const auto &g = Glass::tokens();
        return QString(
                   "QPushButton {"
                   "   background-color: %1;"
                   "   color: %2;"
                   "   border: 1px solid %3;"
                   "   border-radius: 18px;"
                   "   padding: 10px 18px;"
                   "   font-size: 13px;"
                   "   font-weight: 600;"
                   "}"
                   "QPushButton:hover { border-color: %4; }")
            .arg(active ? kAccent : Glass::css(g.tint),
                 active ? QString("#ffffff") : kTextMain,
                 active ? kAccent : Glass::css(g.stroke),
                 kAccent);
    };

    auto addEyebrow = [&](const QString &text) {
        auto *label = new QLabel(text, content);
        label->setStyleSheet(QString("color: %1; font-size: 10px; font-weight: 700; border: none; background: transparent; margin-top: 14px; letter-spacing: 1px;").arg(kTextMuted));
        outer->addWidget(label);
    };

    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);

    addEyebrow("ТЕМА ОФОРМЛЕНИЯ");
    const QString currentTheme = settings.value("theme", "dark").toString();
    const bool currentIsDark = QColor(builtinBaseColors(currentTheme).bg).lightness() < 128;

    auto smallLabelStyle = [&]() {
        return QString("color: %1; font-size: 13px; border: none; background: transparent;").arg(kTextMuted);
    };

    for (const auto &family : themeFamilies()) {
        auto *familyRow = new QHBoxLayout();
        familyRow->setSpacing(8);

        const bool familyActive = (currentTheme == family.lightId || currentTheme == family.darkId);
        const bool isLight = familyActive && currentTheme == family.lightId;

        auto *familyBtn = new QPushButton(family.label, content);
        familyBtn->setFixedWidth(110);
        familyBtn->setCursor(Qt::PointingHandCursor);
        familyBtn->setStyleSheet(pillButtonStyle(familyActive));

        auto *sunLabel = new QLabel("☀", content);
        sunLabel->setStyleSheet(smallLabelStyle());

        auto *modeToggle = new ToggleSwitch(content);
        modeToggle->setToolTip("Светлая / тёмная версия темы");
        modeToggle->setChecked(familyActive ? !isLight : currentIsDark, false);

        auto *moonLabel = new QLabel("🌙", content);
        moonLabel->setStyleSheet(smallLabelStyle());

        connect(familyBtn, &QPushButton::clicked, this, [this, family, modeToggle]() {
            switchTheme(modeToggle->isChecked() ? family.darkId : family.lightId);
        });
        connect(modeToggle, &ToggleSwitch::toggled, this, [this, family](bool dark) {
            switchTheme(dark ? family.darkId : family.lightId);
        });

        const QString editTargetId = familyActive ? currentTheme : family.darkId;
        auto *editBtn = new AnimatedIconButton("✎", kTextMuted, kAccent, content);
        editBtn->setFixedSize(28, 28);
        editBtn->setToolTip("Редактировать цвета темы «" + themeDisplayName(editTargetId) + "»");
        editBtn->setStyleSheet(iconButtonStyle(kAccent, 12, 14));
        connect(editBtn, &QPushButton::clicked, this, [this, editTargetId]() { openThemeCreator(editTargetId); });

        familyRow->addWidget(familyBtn);
        familyRow->addWidget(sunLabel);
        familyRow->addWidget(modeToggle);
        familyRow->addWidget(moonLabel);
        familyRow->addWidget(editBtn);
        familyRow->addStretch(1);
        outer->addLayout(familyRow);
    }

    if (settings.childGroups().contains("custom_theme")) {
        auto *customRow = new QHBoxLayout();
        customRow->setSpacing(8);

        auto *customBtn = new QPushButton(themeDisplayName("custom"), content);
        customBtn->setCursor(Qt::PointingHandCursor);
        customBtn->setStyleSheet(pillButtonStyle(currentTheme == "custom"));
        connect(customBtn, &QPushButton::clicked, this, [this]() { switchTheme("custom"); });

        auto *editCustomBtn = new AnimatedIconButton("✎", kTextMuted, kAccent, content);
        editCustomBtn->setFixedSize(28, 28);
        editCustomBtn->setToolTip("Редактировать цвета пользовательской темы");
        editCustomBtn->setStyleSheet(iconButtonStyle(kAccent, 12, 14));
        connect(editCustomBtn, &QPushButton::clicked, this, [this]() { openThemeCreator("custom"); });

        customRow->addWidget(customBtn);
        customRow->addWidget(editCustomBtn);
        customRow->addStretch(1);
        outer->addLayout(customRow);
    }

    auto *createThemeBtn = new QPushButton("Создать новую тему…", content);
    createThemeBtn->setCursor(Qt::PointingHandCursor);
    createThemeBtn->setStyleSheet(pillButtonStyle(false));
    connect(createThemeBtn, &QPushButton::clicked, this, [this]() { openThemeCreator("custom"); });
    outer->addWidget(createThemeBtn, 0, Qt::AlignLeft);

    addEyebrow("ФОН ПРИЛОЖЕНИЯ");
    auto *bgRow = new QHBoxLayout();
    bgRow->setSpacing(10);
    const QString currentBackdropMode = settings.value("backdrop_mode", "gradient").toString();

    auto addBackdropModeButton = [&](const QString &modeId, const QString &label) {
        auto *btn = new QPushButton(label, content);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(pillButtonStyle(currentBackdropMode == modeId));
        connect(btn, &QPushButton::clicked, this, [this, modeId]() {
            QSettings s(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
            s.setValue("backdrop_mode", modeId);
            rebuildUiLive();
        });
        bgRow->addWidget(btn);
    };

    addBackdropModeButton("gradient", "Блики");
    addBackdropModeButton("aurora", "Аврора");
    addBackdropModeButton("particles", "Частицы");
    addBackdropModeButton("starfall", "Звездопад");

    auto *imageBtn = new QPushButton("Своё изображение или GIF…", content);
    imageBtn->setCursor(Qt::PointingHandCursor);
    imageBtn->setStyleSheet(pillButtonStyle(currentBackdropMode == "image"));
    connect(imageBtn, &QPushButton::clicked, this, &MainWindow::openBackgroundPicker);
    bgRow->addWidget(imageBtn);

    auto *noneBtn = new QPushButton("Без фона", content);
    noneBtn->setCursor(Qt::PointingHandCursor);
    noneBtn->setStyleSheet(pillButtonStyle(currentBackdropMode == "none"));
    connect(noneBtn, &QPushButton::clicked, this, [this]() {
        QSettings s(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
        s.setValue("backdrop_mode", "none");
        rebuildUiLive();
    });
    bgRow->addWidget(noneBtn);
    bgRow->addStretch(1);
    outer->addLayout(bgRow);

    auto *animCheck = new QCheckBox("Анимация фона включена", content);
    animCheck->setCursor(Qt::PointingHandCursor);
    animCheck->setStyleSheet(QString("QCheckBox { color: %1; font-size: 12px; border: none; background: transparent; }").arg(kTextMain));
    animCheck->setChecked(settings.value("backdrop_animation", true).toBool());
    connect(animCheck, &QCheckBox::toggled, this, [this](bool enabled) {
        QSettings s(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
        s.setValue("backdrop_animation", enabled);
        rebuildUiLive();
    });
    outer->addWidget(animCheck);

    addEyebrow("ПОДКЛЮЧЕНИЕ");
    auto *apiBtn = new QPushButton("API-ключи…", content);
    apiBtn->setCursor(Qt::PointingHandCursor);
    apiBtn->setStyleSheet(pillButtonStyle(false));
    connect(apiBtn, &QPushButton::clicked, this, &MainWindow::openAppSettings);
    outer->addWidget(apiBtn, 0, Qt::AlignLeft);

    outer->addStretch(1);
    scroll->setWidget(content);

    auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(7, 7, 7, 7);
    pageLayout->addWidget(scroll);

    return page;
}

void MainWindow::switchTheme(const QString &themeName)
{
    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    if (settings.value("theme", "dark").toString() == themeName)
        return;

    settings.setValue("theme", themeName);
    rebuildUiLive();
}

void MainWindow::openBackgroundPicker()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Выберите изображение или GIF", QDir::homePath(),
        "Изображения (*.png *.jpg *.jpeg *.gif *.webp *.bmp)");

    if (path.isEmpty()) return;

    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    settings.setValue("backdrop_mode", "image");
    settings.setValue("backdrop_image_path", path);
    rebuildUiLive();
}

void MainWindow::openThemeCreator(const QString &themeId)
{
    const ThemePalette current = paletteFor(themeId);
    QMap<QString, QColor> colors;
    colors["bg"]      = QColor(current.bgWindow);
    colors["panel"]   = QColor(current.bgPanel);
    colors["card"]    = QColor(current.bgCard);
    colors["border"]  = QColor(current.border);
    colors["text"]    = QColor(current.textMain);
    colors["accent"]  = QColor(current.accent);
    colors["accent2"] = QColor(current.accent2);
    colors["success"] = QColor(current.accentGreen);
    colors["danger"]  = QColor(current.accentRed);

    QDialog dialog(this);
    dialog.setWindowTitle("Редактировать тему: " + themeDisplayName(themeId));
    dialog.setMinimumWidth(420);
    dialog.setStyleSheet(QString(
                             "QDialog { background-color: %1; }"
                             "QLabel { color: %2; font-size: 12px; border: none; background: transparent; }"
                             "QPushButton { border: 1px solid %3; border-radius: 12px; padding: 6px 16px; color: %2; background-color: %4; }"
                             "QPushButton:hover { border-color: %5; }"
                             ).arg(kBgWindow, kTextMain, kBorder, kBgCard, kAccent));

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto *hint = new QLabel("Выберите ключевые цвета — остальные оттенки (мягкий текст, ховеры) подберутся автоматически.", &dialog);
    hint->setWordWrap(true);
    hint->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(kTextMuted));
    layout->addWidget(hint);

    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(10);

    struct Row { QString key; QString label; };
    const QList<Row> rows = {
        {"bg", "Фон окна"}, {"panel", "Фон панели"}, {"card", "Фон карточек"},
        {"border", "Границы"}, {"text", "Текст"},
        {"accent", "Акцент 1"}, {"accent2", "Акцент 2"},
        {"success", "Успех"}, {"danger", "Ошибка"}
    };

    int row = 0;
    for (const auto &item : rows) {
        const QString key = item.key;

        auto *label = new QLabel(item.label, &dialog);
        auto *swatch = new QPushButton(&dialog);
        swatch->setFixedSize(72, 28);
        swatch->setCursor(Qt::PointingHandCursor);

        auto refreshSwatch = [swatch, &colors, key]() {
            swatch->setStyleSheet(QString("background-color: %1; border: 1px solid rgba(128,128,128,0.4); border-radius: 14px;")
                                      .arg(colors[key].name()));
        };
        refreshSwatch();

        connect(swatch, &QPushButton::clicked, &dialog, [&dialog, &colors, key, refreshSwatch]() {
            const QColor picked = QColorDialog::getColor(colors[key], &dialog, "Выберите цвет");
            if (picked.isValid()) {
                colors[key] = picked;
                refreshSwatch();
            }
        });

        grid->addWidget(label, row, 0);
        grid->addWidget(swatch, row, 1);
        ++row;
    }

    layout->addLayout(grid);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить и применить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;

    QSettings saveSettings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    saveSettings.beginGroup(themeOverrideGroup(themeId));
    for (auto it = colors.constBegin(); it != colors.constEnd(); ++it)
        saveSettings.setValue(it.key(), it.value().name());
    saveSettings.endGroup();
    saveSettings.setValue("theme", themeId);

    rebuildUiLive();
}

void MainWindow::openAppSettings()
{
    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);

    auto asList = [](const QVariant &v) {
        return v.typeId() == QMetaType::QStringList ? v.toStringList().join(",") : v.toString();
    };

    struct Row {
        QString name, type, host, path;
        bool custom = false, removed = false;
        QRadioButton *active = nullptr;
        QCheckBox *fallback = nullptr;
        QLineEdit *key = nullptr;
        QComboBox *model = nullptr;
        QPushButton *del = nullptr;
    };
    using RowPtr = QSharedPointer<Row>;

    struct Builtin { QString name; QStringList models; };
    const QList<Builtin> builtins = {
                                     {"openrouter", {"openai/gpt-4o-mini", "anthropic/claude-sonnet-4.5", "google/gemini-2.5-flash",
                                                     "deepseek/deepseek-chat", "meta-llama/llama-3.3-70b-instruct"}},
                                     {"openai",     {"gpt-4o-mini", "gpt-4o"}},
                                     {"groq",       {"llama-3.3-70b-versatile", "llama-3.1-8b-instant"}},
                                     {"deepseek",   {"deepseek-chat", "deepseek-reasoner"}},
                                     {"anthropic",  {"claude-sonnet-4-5", "claude-haiku-4-5"}},
                                     {"gemini",     {"gemini-2.5-flash", "gemini-2.5-pro"}},
                                     {"xai",        {"grok-4", "grok-3", "grok-3-mini"}},
                                     };

    QDialog dialog(this);
    dialog.setWindowTitle("Настройки приложения");
    dialog.setMinimumWidth(700);
    dialog.setStyleSheet(QString(
                             "QDialog { background-color: %1; }"
                             "QLabel, QCheckBox, QRadioButton { color: %2; font-size: 12px; border: none; background: transparent; }"
                             "QLineEdit, QComboBox {"
                             "   background-color: %3; color: %2; border: 1px solid %4;"
                             "   border-radius: 12px; padding: 6px 8px; font-size: 13px;"
                             "}"
                             "QLineEdit:focus, QComboBox:focus { border-color: %5; }"
                             "QComboBox QAbstractItemView { background-color: %3; color: %2; selection-background-color: %5; }"
                             "QPushButton {"
                             "   background-color: %3; color: %2; border: 1px solid %4;"
                             "   border-radius: 12px; padding: 6px 18px; font-size: 13px;"
                             "}"
                             "QPushButton:hover { border-color: %5; color: %5; }"
                             ).arg(kBgWindow, kTextMain, kBgCard, kBorder, kAccent));

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(10);

    auto *tokenEdit = new QLineEdit(settings.value("telegram_token").toString(), &dialog);
    tokenEdit->setPlaceholderText("123456789:AAExampleTokenValue");
    tokenEdit->setEchoMode(QLineEdit::Password);
    layout->addWidget(new QLabel("Telegram Bot Token", &dialog));
    layout->addWidget(tokenEdit);

    auto *aiLabel = new QLabel("AI-ПРОВАЙДЕРЫ: активный · fallback · ключ · модель", &dialog);
    aiLabel->setStyleSheet(QString("color: %1; font-size: 10px; font-weight: 700; margin-top: 8px;").arg(kTextMuted));
    layout->addWidget(aiLabel);

    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(8);
    grid->setColumnStretch(2, 1);
    layout->addLayout(grid);

    auto *activeGroup = new QButtonGroup(&dialog);
    QList<RowPtr> rows;
    int gridRow = 0;

    const QString activeName = asList(settings.value("ai/provider")).trimmed();
    const QStringList fbList = asList(settings.value("ai/fallback")).split(',', Qt::SkipEmptyParts);

    auto addRow = [&](const RowPtr &row, const QString &key, const QString &model,
                      const QStringList &models, bool active, bool fallback) {
        row->active = new QRadioButton(row->name, &dialog);
        row->active->setMinimumWidth(110);
        activeGroup->addButton(row->active);
        row->active->setChecked(active);

        row->fallback = new QCheckBox("fallback", &dialog);
        row->fallback->setChecked(fallback);

        row->key = new QLineEdit(key, &dialog);
        row->key->setEchoMode(QLineEdit::Password);
        row->key->setPlaceholderText("API key");

        row->model = new QComboBox(&dialog);
        row->model->setEditable(true);
        row->model->addItems(models);
        row->model->setCurrentText(model);
        row->model->setMinimumWidth(210);

        grid->addWidget(row->active,   gridRow, 0);
        grid->addWidget(row->fallback, gridRow, 1);
        grid->addWidget(row->key,      gridRow, 2);
        grid->addWidget(row->model,    gridRow, 3);

        if (row->custom) {
            row->del = new QPushButton("✕", &dialog);
            row->del->setFixedWidth(34);
            row->del->setToolTip("Удалить провайдера");
            grid->addWidget(row->del, gridRow, 4);
            connect(row->del, &QPushButton::clicked, &dialog, [row, activeGroup]() {
                row->removed = true;
                activeGroup->removeButton(row->active);
                for (QWidget *w : {static_cast<QWidget *>(row->active), static_cast<QWidget *>(row->fallback),
                                   static_cast<QWidget *>(row->key), static_cast<QWidget *>(row->model),
                                   static_cast<QWidget *>(row->del)})
                    w->hide();
            });
        }
        rows.append(row);
        ++gridRow;
    };

    QStringList builtinNames;
    for (const auto &b : builtins) {
        builtinNames << b.name;
        auto row = RowPtr::create();
        row->name = b.name;

        settings.beginGroup("provider_" + b.name);
        QString key = asList(settings.value("api_key")).trimmed();
        QString model = asList(settings.value("model")).trimmed();
        settings.endGroup();
        if (b.name == "openrouter") {
            if (key.isEmpty())   key = settings.value("openrouter_api_key").toString();
            if (model.isEmpty()) model = settings.value("ai_model", "openai/gpt-4o-mini").toString();
        }
        addRow(row, key, model, b.models,
               b.name == activeName || (activeName.isEmpty() && b.name == "openrouter"),
               fbList.contains(b.name));
    }

    for (const QString &g : settings.childGroups()) {
        if (!g.startsWith("provider_")) continue;
        const QString n = g.mid(9);
        if (builtinNames.contains(n)) continue;

        auto row = RowPtr::create();
        row->name = n;
        row->custom = true;
        settings.beginGroup(g);
        row->type = asList(settings.value("type")).trimmed();
        row->host = asList(settings.value("host")).trimmed();
        row->path = asList(settings.value("path")).trimmed();
        const QString key = asList(settings.value("api_key")).trimmed();
        const QString model = asList(settings.value("model")).trimmed();
        settings.endGroup();
        addRow(row, key, model, {}, n == activeName, fbList.contains(n));
    }

    auto *addBtn = new QPushButton("+ Добавить провайдера", &dialog);
    addBtn->setCursor(Qt::PointingHandCursor);
    layout->addWidget(addBtn, 0, Qt::AlignLeft);

    connect(addBtn, &QPushButton::clicked, &dialog, [&]() {
        QDialog d(&dialog);
        d.setWindowTitle("Новый провайдер");
        d.setMinimumWidth(420);
        auto *form = new QFormLayout(&d);
        form->setContentsMargins(16, 16, 16, 16);

        auto *nameEdit = new QLineEdit(&d);
        nameEdit->setPlaceholderText("например: together");
        auto *typeBox = new QComboBox(&d);
        typeBox->addItems({"openai", "anthropic", "gemini"});
        auto *hostEdit = new QLineEdit(&d);
        hostEdit->setPlaceholderText("api.together.xyz");
        auto *pathEdit = new QLineEdit("/v1/chat/completions", &d);
        auto *keyEdit = new QLineEdit(&d);
        keyEdit->setPlaceholderText("API key");
        auto *modelEdit = new QLineEdit(&d);
        modelEdit->setPlaceholderText("model id");

        form->addRow("Имя", nameEdit);
        form->addRow("Тип API", typeBox);
        form->addRow("Host", hostEdit);
        form->addRow("Path", pathEdit);
        form->addRow("API key", keyEdit);
        form->addRow("Модель", modelEdit);

        auto *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d);
        form->addRow(bb);
        connect(bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
        connect(bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
        connect(typeBox, &QComboBox::currentTextChanged, &d, [pathEdit](const QString &t) {
            if (t == "anthropic")   pathEdit->setText("/v1/messages");
            else if (t == "gemini") pathEdit->clear();
            else                    pathEdit->setText("/v1/chat/completions");
        });

        if (d.exec() != QDialog::Accepted) return;

        const QString name = nameEdit->text().trimmed().toLower();
        static const QRegularExpression okName("^[a-z0-9_-]+$");
        bool exists = false;
        for (const auto &r : std::as_const(rows))
            if (!r->removed && r->name == name) exists = true;

        if (!okName.match(name).hasMatch() || exists || hostEdit->text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Провайдер",
                                 "Имя: только a-z, 0-9, _ и -, и оно должно быть уникальным. Host обязателен.");
            return;
        }

        auto row = RowPtr::create();
        row->name = name;
        row->custom = true;
        row->type = typeBox->currentText();
        row->host = hostEdit->text().trimmed();
        row->path = pathEdit->text().trimmed();
        addRow(row, keyEdit->text().trimmed(), modelEdit->text().trimmed(), {}, false, false);
    });

    auto *showCheckbox = new QCheckBox("Показать значения", &dialog);
    connect(showCheckbox, &QCheckBox::toggled, &dialog, [&](bool checked) {
        const auto mode = checked ? QLineEdit::Normal : QLineEdit::Password;
        tokenEdit->setEchoMode(mode);
        for (const auto &r : std::as_const(rows)) r->key->setEchoMode(mode);
    });
    layout->addWidget(showCheckbox);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString botToken = tokenEdit->text().trimmed();
    settings.setValue("telegram_token", botToken);

    QString newActive, orKey, orModel;
    QStringList newFallback;

    for (const auto &row : std::as_const(rows)) {
        const QString group = "provider_" + row->name;
        if (row->removed) {
            settings.remove(group);
            continue;
        }

        const QString key = row->key->text().trimmed();
        const QString model = row->model->currentText().trimmed();

        settings.beginGroup(group);
        if (row->custom) {
            settings.setValue("type", row->type);
            settings.setValue("host", row->host);
            settings.setValue("path", row->path);
        }
        if (key.isEmpty())   settings.remove("api_key"); else settings.setValue("api_key", key);
        if (model.isEmpty()) settings.remove("model");   else settings.setValue("model", model);
        settings.endGroup();

        if (row->active->isChecked())        newActive = row->name;
        else if (row->fallback->isChecked()) newFallback << row->name;

        if (row->name == "openrouter") { orKey = key; orModel = model; }
    }

    if (newActive.isEmpty() && !rows.isEmpty())
        newActive = "openrouter";
    settings.setValue("ai/provider", newActive);
    settings.setValue("ai/fallback", newFallback.join(","));

    settings.remove("cf_account_id");
    settings.remove("cf_api_token");
    settings.remove("groq_api_key");
    settings.remove("gemini_api_key");
    settings.remove("openrouter_api_key");
    settings.remove("ai_model");

    settings.sync();
    m_agentManager->reloadAi();

    emit appTelegramTokenChanged(botToken);
}
