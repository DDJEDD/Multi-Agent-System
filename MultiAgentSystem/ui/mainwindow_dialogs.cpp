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

MainWindow::AgentSettingsResult MainWindow::runAgentSettingsDialog(const QString &title, const QString &backendAgentName, QString &name, QString &role, bool allowDelete)
{
    QDialog dialog(this);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(580);
    dialog.setMinimumHeight(540);
    dialog.setStyleSheet(QString(
                             "QDialog { background-color: %1; }"
                             "QLabel { color: %2; font-size: 12px; border: none; background: transparent; }"
                             "QLineEdit, QTextEdit {"
                             "   background-color: %3;"
                             "   color: %2;"
                             "   border: 1px solid %4;"
                             "   border-radius: 12px;"
                             "   padding: 8px;"
                             "   font-size: 13px;"
                             "}"
                             "QLineEdit:focus, QTextEdit:focus { border-color: %5; }"
                             "QTabWidget::pane { border: 1px solid %4; border-radius: 12px; }"
                             "QTabBar::tab { background-color: %3; color: %2; padding: 6px 14px; border-radius: 8px; margin: 2px; }"
                             "QTabBar::tab:selected { color: %5; }"
                             "QPushButton {"
                             "   background-color: %3;"
                             "   color: %2;"
                             "   border: 1px solid %4;"
                             "   border-radius: 12px;"
                             "   padding: 6px 18px;"
                             "   font-size: 13px;"
                             "}"
                             "QPushButton:hover { border-color: %5; color: %5; }"
                             ).arg(kBgWindow, kTextMain, kBgCard, kBorder, kAccent));

    auto *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(20, 14, 20, 16);
    layout->setSpacing(8);

    // Переключатель страниц General / Services — сегмент-контрол как в iOS
    constexpr int kSwH = 36, kSwPad = 3;
    constexpr int kItemH = kSwH - kSwPad * 2;

    struct SwitchBar : QWidget {
        std::function<void()> onResize;
        using QWidget::QWidget;
        void resizeEvent(QResizeEvent *e) override {
            QWidget::resizeEvent(e);
            if (onResize) onResize();
        }
    };

    const auto &gt = Glass::tokens();
    auto *pageSwitch = new SwitchBar(&dialog);
    pageSwitch->setObjectName("cyberSwitch");
    pageSwitch->setAttribute(Qt::WA_StyledBackground, true);
    pageSwitch->setFixedHeight(kSwH);
    pageSwitch->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    pageSwitch->setStyleSheet(QString(
                                  "#cyberSwitch { background: %1; border: 1px solid %2; border-radius: 18px; }"
                                  "#cyberHighlight {"
                                  "   border-radius: 15px;"
                                  "   border: 1px solid %2;"
                                  "   background: %3;"
                                  "}"
                                  "#cyberSwitch QPushButton {"
                                  "   background: transparent; border: none; border-radius: 15px; padding: 0;"
                                  "   color: %4; font-size: 12px; font-weight: 600; outline: none;"
                                  "}"
                                  "#cyberSwitch QPushButton:hover { color: %5; }"
                                  "#cyberSwitch QPushButton:checked { color: %5; }")
                                  .arg(Glass::css(gt.tint), Glass::css(gt.stroke),
                                       Glass::css(gt.tintStrong),
                                       kTextMuted, kTextMain));

    auto *highlight = new QFrame(pageSwitch);
    highlight->setObjectName("cyberHighlight");
    highlight->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    highlight->setGeometry(kSwPad, kSwPad, 1, kItemH);

    auto *switchGroup = new QButtonGroup(pageSwitch);
    const QStringList switchTexts = {"General", "Services"};
    QList<QPushButton *> switchButtons;
    for (int i = 0; i < 2; ++i) {
        auto *btn = new QPushButton(switchTexts[i], pageSwitch);
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFocusPolicy(Qt::TabFocus);
        switchGroup->addButton(btn, i);
        switchButtons.append(btn);
    }
    switchButtons[0]->setChecked(true);

    auto *slide = new QPropertyAnimation(highlight, "pos", pageSwitch);
    slide->setDuration(260);
    slide->setEasingCurve(QEasingCurve::OutCubic);

    pageSwitch->onResize = [=, this]() {
        const int itemW = (pageSwitch->width() - kSwPad * 2) / 2;
        for (int i = 0; i < 2; ++i)
            switchButtons[i]->setGeometry(kSwPad + i * itemW, kSwPad, itemW, kItemH);
        slide->stop();
        highlight->setGeometry(kSwPad + qMax(0, switchGroup->checkedId()) * itemW, kSwPad, itemW, kItemH);
    };

    auto *pages = new QStackedWidget(&dialog);

    // --- General ---
    auto *generalPage = new QWidget(pages);
    auto *generalLayout = new QVBoxLayout(generalPage);
    generalLayout->setContentsMargins(0, 0, 0, 0);
    generalLayout->setSpacing(6);

    auto *nameLabel = new QLabel("Имя", &dialog);
    auto *nameEdit = new QLineEdit(name, &dialog);
    nameEdit->setPlaceholderText("Название агента");

    auto *roleLabel = new QLabel("Роль (короткая заметка, отображается бейджем под именем)", &dialog);
    auto *roleEdit = new QTextEdit(&dialog);
    roleEdit->setPlainText(role);
    roleEdit->setPlaceholderText("Короткая заметка про агента…");
    roleEdit->setMaximumHeight(60);

    auto *promptLabel = new QLabel("Системные промпты", &dialog);
    auto *promptTabs = new QTabWidget(&dialog);

    static const QList<QPair<QString, QString>> promptParts = {
                                                               {"soul", "Soul"},
                                                               {"system_prompt", "System Prompt"},
                                                               };

    QMap<QString, QTextEdit *> promptEdits;
    for (const auto &part : promptParts) {
        auto *edit = new QTextEdit(promptTabs);
        edit->setPlainText(m_agentManager->getFile(backendAgentName, part.first));
        promptTabs->addTab(edit, part.second);
        promptEdits.insert(part.first, edit);
    }

    generalLayout->addWidget(nameLabel);
    generalLayout->addWidget(nameEdit);
    generalLayout->addWidget(roleLabel);
    generalLayout->addWidget(roleEdit);
    generalLayout->addWidget(promptLabel);
    generalLayout->addWidget(promptTabs, 1);

    // --- Services ---
    auto *servicesPage = new QWidget(pages);
    auto *servicesLayout = new QVBoxLayout(servicesPage);
    servicesLayout->setContentsMargins(0, 0, 0, 0);
    servicesLayout->setSpacing(6);

    struct ServiceDef { QString id; QString name; };
    static const QList<ServiceDef> kServices = {
                                                {"instagram", "Instagram"},
                                                {"telegram",  "Telegram"},
                                                {"whatsapp",  "WhatsApp"},
                                                {"discord",   "Discord"},
                                                };

    // service id -> (поле -> значение). Заполняется через диалог "...".
    // TODO: подгружать/сохранять через m_agentManager вместо локальной мапы.
    auto serviceCreds = QSharedPointer<QMap<QString, QMap<QString, QString>>>::create();
    auto serviceToggles = QSharedPointer<QMap<QString, ToggleSwitch *>>::create();

    const QString dotsStyle = QString(
                                  "QPushButton {"
                                  "   background: transparent; border: none; color: %1;"
                                  "   font-size: 18px; font-weight: 700; padding: 0 4px;"
                                  "}"
                                  "QPushButton:hover { color: %2; }"
                                  ).arg(kTextMain, kAccent);

    for (const auto &svc : kServices) {
        auto *row = new QWidget(servicesPage);
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(4, 4, 4, 4);
        rowLayout->setSpacing(8);

        auto *label = new QLabel(svc.name, row);

        auto *toggle = new ToggleSwitch(row);
        serviceToggles->insert(svc.id, toggle);

        auto *dotsButton = new QPushButton(QString::fromUtf8("\xE2\x8B\xAF"), row); // ⋯
        dotsButton->setStyleSheet(dotsStyle);
        dotsButton->setCursor(Qt::PointingHandCursor);
        dotsButton->setFixedSize(28, 28);

        rowLayout->addWidget(label);
        rowLayout->addStretch(1);
        rowLayout->addWidget(toggle);
        rowLayout->addWidget(dotsButton);
        servicesLayout->addWidget(row);

        connect(dotsButton, &QPushButton::clicked, &dialog, [this, &dialog, svc, serviceCreds]() {
            QDialog credsDialog(&dialog);
            credsDialog.setWindowTitle(svc.name);
            credsDialog.setMinimumWidth(340);

            auto *form = new QFormLayout(&credsDialog);
            form->setContentsMargins(16, 16, 16, 16);
            form->setSpacing(8);

            QMap<QString, QLineEdit *> fields;
            auto addField = [&](const QString &key, const QString &labelText, bool password = false) {
                auto *edit = new QLineEdit((*serviceCreds)[svc.id].value(key), &credsDialog);
                if (password)
                    edit->setEchoMode(QLineEdit::Password);
                form->addRow(labelText, edit);
                fields.insert(key, edit);
            };

            if (svc.id == "telegram") {
                addField("api_id", "API ID");
                addField("api_hash", "API Hash", true);
                addField("phone", "Номер телефону");

                auto *connectTelegramButton =
                    new QPushButton("Підключити Telegram", &credsDialog);

                connectTelegramButton->setCursor(Qt::PointingHandCursor);
                form->addRow(QString(), connectTelegramButton);

                connect(connectTelegramButton,
                        &QPushButton::clicked,
                        &credsDialog,
                        [this, &fields, svc, serviceCreds]() {
                            const QString apiIdText =
                                fields.value("api_id")->text().trimmed();

                            const QString apiHash =
                                fields.value("api_hash")->text().trimmed();

                            const QString phone =
                                fields.value("phone")->text().trimmed();

                            bool ok = false;
                            const qint32 apiId =
                                apiIdText.toInt(&ok);

                            if (!ok || apiId <= 0) {
                                QMessageBox::warning(
                                    this,
                                    "Telegram",
                                    "API ID має бути додатним числом.");
                                return;
                            }

                            if (apiHash.isEmpty()) {
                                QMessageBox::warning(
                                    this,
                                    "Telegram",
                                    "API Hash не може бути порожнім.");
                                return;
                            }

                            if (phone.isEmpty()) {
                                QMessageBox::warning(
                                    this,
                                    "Telegram",
                                    "Номер телефону не може бути порожнім.");
                                return;
                            }

                            (*serviceCreds)[svc.id]["api_id"] = apiIdText;
                            (*serviceCreds)[svc.id]["api_hash"] = apiHash;
                            (*serviceCreds)[svc.id]["phone"] = phone;

                            if (m_telegramAccountClient) {
                                m_telegramAccountClient->deleteLater();
                                m_telegramAccountClient = nullptr;
                            }

                            QString accountName = m_mainAgentName;

                            if (!m_activeAgentId.isEmpty()) {
                                const QString selectedName =
                                    subagentName(m_activeAgentId);

                                if (!selectedName.trimmed().isEmpty())
                                    accountName = selectedName;
                            }

                            QString safeAccountName = accountName;

                            safeAccountName.replace(
                                QRegularExpression("[^A-Za-zА-Яа-яЇїІіЄєҐґ0-9_-]"),
                                "_");

                            if (safeAccountName.isEmpty())
                                safeAccountName = "default_agent";

                            const QString sessionsRoot =
                                QCoreApplication::applicationDirPath()
                                + "/sessions";

                            const QString sessionDirectory =
                                sessionsRoot + "/" + safeAccountName;

                            if (!QDir().mkpath(sessionDirectory)) {
                                QMessageBox::critical(
                                    this,
                                    "Telegram",
                                    "Не вдалося створити папку сесії:\n"
                                        + sessionDirectory);
                                return;
                            }

                            m_telegramAccountClient =
                                new TelegramAccountClient(this, this);

                            connect(m_telegramAccountClient,
                                    &TelegramAccountClient::statusChanged,
                                    this,
                                    [this](const QString &status) {
                                        statusBar()->showMessage(status, 10000);
                                    });

                            connect(m_telegramAccountClient,
                                    &TelegramAccountClient::authorizationReady,
                                    this,
                                    [this, accountName]() {
                                        QMessageBox::information(
                                            this,
                                            "Telegram",
                                            QString("Акаунт для «%1» успішно підключено.")
                                                .arg(accountName));
                                    });

                            connect(m_telegramAccountClient,
                                    &TelegramAccountClient::authorizationError,
                                    this,
                                    [this](const QString &message) {
                                        QMessageBox::critical(
                                            this,
                                            "Помилка Telegram",
                                            message);
                                    });

                            m_telegramAccountClient->startAuthorization(
                                apiId,
                                apiHash,
                                phone,
                                sessionDirectory);
                        });
            } else {
                // TODO: заміни на поля, потрібні саме цьому сервісу
                addField("login", "Логін / токен");
                addField("password", "Пароль", true);
            }

            auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &credsDialog);
            buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
            buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
            connect(buttons, &QDialogButtonBox::accepted, &credsDialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &credsDialog, &QDialog::reject);
            form->addRow(buttons);

            if (credsDialog.exec() == QDialog::Accepted) {
                for (auto it = fields.constBegin(); it != fields.constEnd(); ++it)
                    (*serviceCreds)[svc.id][it.key()] = it.value()->text();
            }
        });
    }

    servicesLayout->addStretch(1);

    pages->addWidget(generalPage);
    pages->addWidget(servicesPage);
    for (int i = 0; i < 2; ++i) {
        connect(switchButtons[i], &QPushButton::clicked, pageSwitch, [=, this]() {
            const int itemW = (pageSwitch->width() - kSwPad * 2) / 2;
            slide->stop();
            slide->setStartValue(highlight->pos());
            slide->setEndValue(QPoint(kSwPad + i * itemW, kSwPad));
            slide->start();
            pages->setCurrentIndex(i);
        });
    }

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (allowDelete) {
        auto *deleteButton = new QPushButton("Удалить агента", &dialog);
        deleteButton->setStyleSheet(QString(
                                        "QPushButton { color: %1; border: 1px solid %1; border-radius: 12px; padding: 6px 16px; background: transparent; }"
                                        "QPushButton:hover { background: %2; }"
                                        ).arg(kAccentRed, Glass::css(Glass::withAlpha(QColor(kAccentRed), 40))));
        connect(deleteButton, &QPushButton::clicked, &dialog, [&dialog]() {
            if (QMessageBox::question(&dialog, "Удалить агента",
                                      "Удалить этого агента? Файлы агента будут удалены с диска.") == QMessageBox::Yes)
                dialog.done(2);
        });
        buttons->addButton(deleteButton, QDialogButtonBox::DestructiveRole);
    }

    layout->addWidget(pageSwitch);
    layout->addWidget(pages, 1);
    layout->addWidget(buttons);

    const int result = dialog.exec();
    if (result == 2)
        return AgentSettingsResult::DeleteRequested;
    if (result != QDialog::Accepted)
        return AgentSettingsResult::Cancelled;

    name = nameEdit->text().trimmed();
    role = roleEdit->toPlainText();

    for (auto it = promptEdits.constBegin(); it != promptEdits.constEnd(); ++it)
        m_agentManager->editFile(backendAgentName, it.value()->toPlainText(), it.key());

    // TODO: тут же сохрани выбор сервисов и данные подключения, например:
    // for (auto it = serviceToggles->constBegin(); it != serviceToggles->constEnd(); ++it)
    //     if (it.value()->isChecked())
    //         m_agentManager->connectService(backendAgentName, it.key(), (*serviceCreds)[it.key()]);

    return AgentSettingsResult::Saved;
}

void MainWindow::openMainAgentSettings()
{
    const QString oldBackendName = m_agentFolderNames.value(QString(), m_mainAgentName);

    QString name = m_mainAgentName;
    QString role = m_mainAgentRole;
    if (runAgentSettingsDialog("Настройки главного агента", oldBackendName, name, role, false) != AgentSettingsResult::Saved)
        return;

    const QString finalName = name.isEmpty() ? oldBackendName : name;
    QString effectiveBackendName = oldBackendName;

    if (!oldBackendName.isEmpty() && finalName != oldBackendName) {
        m_agentManager->changeAgentName(oldBackendName, finalName);
        m_agentFolderNames[QString()] = finalName;
        effectiveBackendName = finalName;
    }

    setMainAgentName(finalName);
    setMainAgentRole(role);
    m_agentManager->editFile(effectiveBackendName, buildMinInfo(m_mainAgentName, role), "min_info");

    emit mainAgentRenamed(m_mainAgentName);
    emit mainAgentRoleChanged(m_mainAgentRole);
}

void MainWindow::openSubagentSettings(const QString &id)
{
    auto *card = m_cards.value(id, nullptr);
    if (!card) return;

    const QString oldBackendName = m_agentFolderNames.value(id, card->name());

    QString name = card->name();
    QString role = subagentRole(id);
    const AgentSettingsResult result = runAgentSettingsDialog("Настройки агента", oldBackendName, name, role, true);

    if (result == AgentSettingsResult::DeleteRequested) {
        if (!oldBackendName.isEmpty())
            m_agentManager->deleteAgent(oldBackendName);
        m_agentFolderNames.remove(id);
        emit subagentRemoveRequested(id);
        removeSubagent(id);
        return;
    }
    if (result != AgentSettingsResult::Saved)
        return;

    const QString finalName = name.isEmpty() ? card->name() : name;
    QString effectiveBackendName = oldBackendName;

    if (!oldBackendName.isEmpty() && finalName != oldBackendName) {
        m_agentManager->changeAgentName(oldBackendName, finalName);
        m_agentFolderNames.insert(id, finalName);
        effectiveBackendName = finalName;
    }

    setSubagentName(id, finalName);
    setSubagentRole(id, role);
    m_agentManager->editFile(effectiveBackendName, buildMinInfo(finalName, role), "min_info");

    emit subagentRenamed(id, finalName);
    emit subagentRoleChanged(id, role);
}
