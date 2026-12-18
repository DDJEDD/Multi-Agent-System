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

QWidget *MainWindow::buildSidebar()
{
    auto *panel = new NetworkBackdrop(NetworkBackdrop::Surface::Panel, this);
    sidebarPanel = panel;
    panel->setFixedWidth(kSidebarExpandedWidth);

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(21, 23, 21, 21);
    layout->setSpacing(10);

    mainStatusCard = new ClickableFrame(panel);
    connect(mainStatusCard, &ClickableFrame::clicked, this, &MainWindow::selectMainAgent);

    auto *statusLayout = new QVBoxLayout(mainStatusCard);
    statusLayout->setContentsMargins(10, 8, 10, 8);
    statusLayout->setSpacing(4);

    auto *mainRow = new QHBoxLayout();
    mainRow->setSpacing(8);

    mainAvatar = new AgentAvatar(mainStatusCard);
    mainAvatar->setFixedSize(34, 34);
    mainAvatar->setAgentName(m_mainAgentName);

    agentStatusDot = new QLabel("●", mainStatusCard);
    agentStatusDot->setFixedWidth(10);
    agentStatusDot->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(kAccentGreen));

    mainNameEdit = new QLineEdit(m_mainAgentName, mainStatusCard);
    mainNameEdit->setToolTip("Имя главного агента");
    mainNameEdit->setFrame(false);
    mainNameEdit->setStyleSheet(QString(
                                    "QLineEdit {"
                                    "   background: transparent;"
                                    "   border: none;"
                                    "   color: %1;"
                                    "   font-size: 13px;"
                                    "   font-weight: 600;"
                                    "   padding: 0px;"
                                    "}"
                                    ).arg(kTextMain));
    connect(mainNameEdit, &QLineEdit::editingFinished, this, [this]() {
        const QString oldName = m_mainAgentName;
        const QString newName = mainNameEdit->text().trimmed();

        if (newName.isEmpty()) {
            setMainAgentName(oldName);
            return;
        }
        if (newName != oldName) {
            const QString oldBackendName = m_agentFolderNames.value(QString(), oldName);
            m_agentManager->changeAgentName(oldBackendName, newName);
            syncAgentName(newName, newName);
            m_agentFolderNames[QString()] = newName;
            setMainAgentName(newName);
            emit mainAgentRenamed(m_mainAgentName);
        }
    });

    mainSettingsButton = new AnimatedIconButton("⚙", kTextMuted, kAccent, mainStatusCard);
    mainSettingsButton->setFixedSize(28, 28);
    mainSettingsButton->setToolTip("Настройки главного агента");
    mainSettingsButton->setStyleSheet(iconButtonStyle(kAccent, 16, 14));
    connect(mainSettingsButton, &QPushButton::clicked, this, &MainWindow::openMainAgentSettings);

    mainRow->addWidget(mainAvatar);
    mainRow->addWidget(agentStatusDot);
    mainRow->addWidget(mainNameEdit, 1);
    mainRow->addWidget(mainSettingsButton);
    statusLayout->addLayout(mainRow);

    auto *metaRow = new QHBoxLayout();
    metaRow->setSpacing(8);

    mainRoleLabel = new ClickableLabel(mainStatusCard);
    mainRoleLabel->setStyleSheet(QString(
                                     "font-size: 11px; border: none; background: transparent; color: %1; padding-left: 22px;"
                                     ).arg(kTextSubtle));
    mainRoleLabel->setToolTip("Роль главного агента");
    connect(mainRoleLabel, &ClickableLabel::clicked, this, &MainWindow::selectMainAgent);

    uptimeLabel = new ClickableLabel("00:00:00", mainStatusCard);
    uptimeLabel->setStyleSheet(QString("font-size: 10px; border: none; background: transparent; color: %1;").arg(kTextMuted));
    uptimeLabel->setToolTip("Время работы приложения");
    connect(uptimeLabel, &ClickableLabel::clicked, this, &MainWindow::selectMainAgent);

    metaRow->addWidget(mainRoleLabel, 1);
    metaRow->addWidget(uptimeLabel, 0, Qt::AlignRight);
    statusLayout->addLayout(metaRow);

    layout->addWidget(mainStatusCard);

    auto *sep = new QFrame(panel);
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet(QString("background-color: %1; border: none; max-height: 1px;").arg(Glass::css(Glass::tokens().stroke)));
    layout->addWidget(sep);

    auto *headerRow = new QHBoxLayout();
    headerRow->setSpacing(8);

    auto *title = new QLabel("АГЕНТЫ", panel);
    title->setStyleSheet(QString("color: %1; font-size: 10px; font-weight: 700; border: none; background: transparent; letter-spacing: 1px;").arg(kTextMuted));
    sidebarTitleLabel = title;

    subagentCountLabel = new QLabel("0", panel);
    subagentCountLabel->setAlignment(Qt::AlignCenter);
    subagentCountLabel->setFixedSize(20, 18);
    subagentCountLabel->setStyleSheet(QString(
                                          "color: %1; font-size: 10px; font-weight: bold; background-color: %2; border-radius: 9px;"
                                          ).arg(kTextSubtle, Glass::css(Glass::tokens().tintStrong)));

    refreshAgentsButton = new AnimatedIconButton("⟳", kTextMuted, kAccent, panel);
    refreshAgentsButton->setFixedSize(24, 24);
    refreshAgentsButton->setToolTip("Обновить список агентов");
    refreshAgentsButton->setStyleSheet(iconButtonStyle(kAccent, 12, 12));
    connect(refreshAgentsButton, &QPushButton::clicked, this, &MainWindow::refreshAgentsFromDisk);

    addSubagentButton = new QPushButton("+", panel);
    addSubagentButton->setFixedSize(24, 24);
    addSubagentButton->setCursor(Qt::PointingHandCursor);
    addSubagentButton->setToolTip("Добавить агента");
    addSubagentButton->setStyleSheet(iconButtonStyle(kAccent, 14, 12));
    connect(addSubagentButton, &QPushButton::clicked, this, [this]() {
        const QString id = addSubagent();
        const QString backendName = m_agentFolderNames.value(id);

        m_agentManager->createAgent(backendName, QString());
        m_agentManager->editFile(backendName, buildMinInfo(backendName, QString()), "min_info");

        emit addSubagentRequested();
        selectSubagent(id);
    });

    collapseListButton = new AnimatedIconButton("◂", kTextMuted, kAccent, panel);
    collapseListButton->setFixedSize(24, 24);
    collapseListButton->setToolTip("Свернуть боковую панель");
    collapseListButton->setStyleSheet(iconButtonStyle(kAccent, 12, 12));
    connect(collapseListButton, &QPushButton::clicked, this, &MainWindow::toggleAgentListCollapsed);

    headerRow->addWidget(title);
    headerRow->addWidget(subagentCountLabel);
    headerRow->addStretch();
    headerRow->addWidget(collapseListButton);
    headerRow->addWidget(refreshAgentsButton);
    headerRow->addWidget(addSubagentButton);
    layout->addLayout(headerRow);

    subagentsScroll = new QScrollArea(panel);
    subagentsScroll->setWidgetResizable(true);
    subagentsScroll->setFrameShape(QFrame::NoFrame);
    subagentsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    subagentsScroll->setStyleSheet(QString(
                                       "QScrollArea { background: transparent; border: none; }"
                                       "QScrollBar:vertical { background: transparent; width: 8px; margin: 0px; }"
                                       "QScrollBar::handle:vertical { background: %1; border-radius: 4px; min-height: 24px; }"
                                       "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
                                       ).arg(Glass::css(Glass::tokens().stroke)));
    subagentsScroll->viewport()->setStyleSheet("background: transparent;");

    auto *scrollContent = new QWidget(subagentsScroll);
    scrollContent->setStyleSheet("background: transparent;");
    subagentsLayout = new QVBoxLayout(scrollContent);
    subagentsLayout->setContentsMargins(0, 0, 4, 0);
    subagentsLayout->setSpacing(6);
    subagentsLayout->addStretch(1);

    subagentsScroll->setWidget(scrollContent);
    layout->addWidget(subagentsScroll, 1);

    auto *sep2 = new QFrame(panel);
    sep2->setFrameShape(QFrame::HLine);
    sep2->setStyleSheet(QString("background-color: %1; border: none; max-height: 1px;").arg(Glass::css(Glass::tokens().stroke)));
    layout->addWidget(sep2);

    settingsEntryButton = new AnimatedIconButton("⚙", kTextMuted, kAccent, panel);
    settingsEntryButton->setFixedSize(38, 38);
    settingsEntryButton->setToolTip("Настройки приложения");
    settingsEntryButton->setStyleSheet(iconButtonStyle(kAccent, 20, 19));
    connect(settingsEntryButton, &QPushButton::clicked, this, &MainWindow::showSettings);
    layout->addWidget(settingsEntryButton, 0, Qt::AlignLeft);

    return panel;
}

SubagentCard *MainWindow::createCardWidget(const QString &id, const QString &name)
{
    auto *card = new SubagentCard(id, name, subagentsScroll->widget());
    card->setCollapsed(m_agentListCollapsed);

    connect(card, &SubagentCard::clicked, this, &MainWindow::selectSubagent);
    connect(card, &SubagentCard::settingsRequested, this, &MainWindow::openSubagentSettings);
    connect(card, &SubagentCard::nameEdited, this, [this](const QString &cardId, const QString &newName) {
        const QString trimmed = newName.trimmed();
        const QString oldBackendName = m_agentFolderNames.value(cardId);

        if (trimmed.isEmpty()) {
            setSubagentName(cardId, oldBackendName);
            return;
        }
        if (trimmed != oldBackendName) {
            if (!oldBackendName.isEmpty()) {
                m_agentManager->changeAgentName(oldBackendName, trimmed);
                syncAgentName(trimmed, trimmed);
            }
            m_agentFolderNames.insert(cardId, trimmed);
        }
        emit subagentRenamed(cardId, trimmed);
        if (cardId == m_activeAgentId) {
            chatHeaderLabel->setText(trimmed);
            chatHeaderAvatar->setAgentName(trimmed);
        }
    });
    connect(card, &SubagentCard::enabledToggled, this, [this](const QString &cardId, bool enabled) {
        m_agentEnabled.insert(cardId, enabled);
        if (cardId == m_activeAgentId)
            updateTypingIndicator();
    });

    // плавное появление карточки
    auto *effect = new QGraphicsOpacityEffect(card);
    effect->setOpacity(0.0);
    card->setGraphicsEffect(effect);
    auto *fade = new QPropertyAnimation(effect, "opacity", card);
    fade->setDuration(380);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    QPointer<SubagentCard> guard(card);
    connect(fade, &QPropertyAnimation::finished, card, [guard]() {
        if (guard) guard->setGraphicsEffect(nullptr);
    });
    fade->start(QAbstractAnimation::DeleteWhenStopped);

    return card;
}

void MainWindow::toggleAgentListCollapsed()
{
    m_agentListCollapsed = !m_agentListCollapsed;

    const int targetWidth = m_agentListCollapsed ? kSidebarCollapsedWidth : kSidebarExpandedWidth;
    auto *anim = new QVariantAnimation(this);
    anim->setDuration(320);
    anim->setStartValue(sidebarPanel->width());
    anim->setEndValue(targetWidth);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        sidebarPanel->setFixedWidth(value.toInt());
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);

    applyCollapsedVisualState();
}

void MainWindow::applyCollapsedVisualState()
{
    mainNameEdit->setVisible(!m_agentListCollapsed);
    mainSettingsButton->setVisible(!m_agentListCollapsed);
    agentStatusDot->setVisible(!m_agentListCollapsed);
    sidebarTitleLabel->setVisible(!m_agentListCollapsed);
    subagentCountLabel->setVisible(!m_agentListCollapsed);
    if (mainRoleLabel) mainRoleLabel->setVisible(!m_agentListCollapsed);
    if (uptimeLabel) uptimeLabel->setVisible(!m_agentListCollapsed);

    if (auto *mainRow = qobject_cast<QVBoxLayout *>(mainStatusCard->layout()))
        mainRow->setContentsMargins(m_agentListCollapsed ? 6 : 10, 8, m_agentListCollapsed ? 6 : 10, 8);

    for (SubagentCard *card : std::as_const(m_cards))
        card->setCollapsed(m_agentListCollapsed);

    collapseListButton->setToolTip(m_agentListCollapsed ? "Развернуть боковую панель" : "Свернуть боковую панель");
}

void MainWindow::setAgentActive(bool active)
{
    agentStatusDot->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;")
                                      .arg(active ? kAccentGreen : kAccentRed));
    agentStatusDot->setToolTip(active ? "Активен" : "Офлайн");
}

void MainWindow::setMainAgentName(const QString &name)
{
    m_mainAgentName = name.trimmed().isEmpty() ? QString("Главный агент") : name.trimmed();
    if (mainNameEdit->text() != m_mainAgentName)
        mainNameEdit->setText(m_mainAgentName);
    mainAvatar->setAgentName(m_mainAgentName);
    if (m_activeAgentId.isEmpty()) {
        chatHeaderLabel->setText(m_mainAgentName);
        chatHeaderAvatar->setAgentName(m_mainAgentName);
    }
    refreshComposerPlaceholder();
}

void MainWindow::setMainAgentRole(const QString &role)
{
    m_mainAgentRole = role;
    if (mainRoleLabel) {
        QString preview = role.trimmed().isEmpty() ? QString("Роль не задана") : role.trimmed();
        preview.replace('\n', ' ');
        const QFontMetrics metrics(mainRoleLabel->font());
        mainRoleLabel->setText(metrics.elidedText(preview, Qt::ElideRight, 170));
    }
}

void MainWindow::setSubagentStatus(const QString &id, AgentStatus status)
{
    auto *card = m_cards.value(id, nullptr);
    if (!card) return;
    switch (status) {
    case AgentStatus::Idle:   card->setStatus(SubagentCard::Status::Idle);   break;
    case AgentStatus::Active: card->setStatus(SubagentCard::Status::Active); break;
    case AgentStatus::Busy:   card->setStatus(SubagentCard::Status::Busy);   break;
    case AgentStatus::Error:  card->setStatus(SubagentCard::Status::Error);  break;
    }
}

void MainWindow::setSubagentName(const QString &id, const QString &name)
{
    auto *card = m_cards.value(id, nullptr);
    if (!card) return;
    card->setName(name);
    if (id == m_activeAgentId) {
        chatHeaderLabel->setText(name);
        chatHeaderAvatar->setAgentName(name);
    }
}

void MainWindow::setSubagentRole(const QString &id, const QString &role)
{
    if (auto *card = m_cards.value(id, nullptr))
        card->setRole(role);
}
