#include "mainwindow.h"
#include "ui_mainwindow.h"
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
#include <QFile>
using namespace Theme;

MainWindow::MainWindow(agents *agentManager, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_agentManager(agentManager)
{
    QSettings themeSettings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    loadPalette(themeSettings.value("theme", "dark").toString());

    ui->setupUi(this);

    connect(m_agentManager, &agents::requestSendMessagesToUIDelayed,
            this, &MainWindow::handleAgentReplyForUI);
    connect(m_agentManager, &agents::requestThinkingContext,
            this, &MainWindow::handleThinkingContext);

    setWindowTitle("Agent Console");
    resize(1120, 720);
    setStyleSheet(QString("QMainWindow { background-color: %1; }").arg(kBgWindow));

    m_mainAgentName = "Главный агент";

    buildUi();

    startTime.start();
    uptimeTimer = new QTimer(this);
    connect(uptimeTimer, &QTimer::timeout, this, &MainWindow::updateUptime);
    uptimeTimer->start(1000);

    mainStatusCard->setSelected(true);
    refreshComposerPlaceholder();

    loadAgentsFromDisk();

    appendMainMessage("Главный агент подключён. Ожидаю команд.", false);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    if (m_introPlayed) return;
    m_introPlayed = true;

    setWindowOpacity(0.0);
    auto *a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(520);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::OutCubic);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

qint64 MainWindow::uiChatIdFor(const QString &agentId)
{
    auto it = m_uiChatIds.constFind(agentId);
    if (it != m_uiChatIds.constEnd())
        return it.value();

    static qint64 nextId = -1;
    const qint64 id = nextId--;
    m_uiChatIds.insert(agentId, id);
    return id;
}

void MainWindow::handleAgentReplyForUI(qint64 chatId, const QList<DelayedMessage> &messages)
{
    QString agentId;
    bool fromUi = false;
    for (auto it = m_uiChatIds.constBegin(); it != m_uiChatIds.constEnd(); ++it) {
        if (it.value() == chatId) {
            agentId = it.key();
            fromUi = true;
            break;
        }
    }
    if (fromUi)
        m_pending.remove(agentId);

    for (const DelayedMessage &msg : messages) {
        if (!msg.text.isEmpty() || !msg.code.isEmpty())
            receiveAgentReply(agentId, msg.text, msg.code);

        if (!msg.code.isEmpty()) {
            const QString author = agentId.isEmpty() ? m_mainAgentName : subagentName(agentId);
            showCodePanel(msg.code, "Код — " + author);
        }
    }

    updateTypingIndicator();
    refreshAgentsFromDisk();
}

void MainWindow::loadAgentsFromDisk()
{
    const QStringList existing = m_agentManager->listAgents();

    if (existing.contains(m_mainAgentName)) {
        m_mainAgentRole = extractRoleFromMinInfo(m_agentManager->getFile(m_mainAgentName, "min_info"));
    } else {
        m_agentManager->createAgent(m_mainAgentName, QString());
        m_agentManager->editFile(m_mainAgentName, buildMinInfo(m_mainAgentName, QString()), "min_info");
    }
    m_agentFolderNames[QString()] = m_mainAgentName;
    setMainAgentName(m_mainAgentName);
    setMainAgentRole(m_mainAgentRole);

    for (const QString &agentName : existing) {
        if (agentName == m_mainAgentName)
            continue;
        const QString role = extractRoleFromMinInfo(m_agentManager->getFile(agentName, "min_info"));
        const QString id = addSubagent(agentName, role);
        m_agentFolderNames[id] = agentName;
        m_agentEnabled.insert(id, true); 
    }
    refreshWorkflow();
}

void MainWindow::refreshAgentsFromDisk()
{
    const QStringList existing = m_agentManager->listAgents();
    const QSet<QString> onDisk(existing.begin(), existing.end());
    const QString mainBackendName = m_agentFolderNames.value(QString(), m_mainAgentName);

    for (const QString &agentName : existing) {
        if (agentName == mainBackendName)
            continue;
        if (m_agentFolderNames.values().contains(agentName))
            continue;

        const QString role = extractRoleFromMinInfo(m_agentManager->getFile(agentName, "min_info"));
        const QString id = addSubagent(agentName, role);
        m_agentFolderNames[id] = agentName;
        m_agentEnabled.insert(id, true);

    }

    const QStringList ids = m_cards.keys();
    for (const QString &id : ids) {
        const QString backendName = m_agentFolderNames.value(id);
        if (!backendName.isEmpty() && !onDisk.contains(backendName))
            removeSubagent(id);
    }

    for (auto it = m_agentFolderNames.constBegin(); it != m_agentFolderNames.constEnd(); ++it) {
        const QString &id = it.key();
        const QString &backendName = it.value();
        if (id.isEmpty() || backendName.isEmpty() || !m_cards.contains(id))
            continue;
        setSubagentRole(id, extractRoleFromMinInfo(m_agentManager->getFile(backendName, "min_info")));
    }
    refreshWorkflow();
}

void MainWindow::syncAgentName(const QString &backendName, const QString &newName)
{
    if (backendName.isEmpty())
        return;
    const QString role = extractRoleFromMinInfo(m_agentManager->getFile(backendName, "min_info"));
    m_agentManager->editFile(backendName, buildMinInfo(newName, role), "min_info");
}

void MainWindow::rebuildUiLive()
{
    QTimer::singleShot(0, this, &MainWindow::performUiRebuild);
}

void MainWindow::performUiRebuild()
{
    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    loadPalette(settings.value("theme", "dark").toString());

    struct AgentSnapshot { QString id; QString name; QString role; bool enabled; };
    QList<AgentSnapshot> snapshot;
    for (auto it = m_cards.constBegin(); it != m_cards.constEnd(); ++it)
        snapshot.append({ it.key(), it.value()->name(), it.value()->role(), m_agentEnabled.value(it.key(), true) });

    const QString activeId = m_activeAgentId;
    const int activePage = pageStack->currentIndex();

    QWidget *oldCentral = centralWidget();
    setStyleSheet(QString("QMainWindow { background-color: %1; }").arg(kBgWindow));
    buildUi();
    if (oldCentral) oldCentral->deleteLater();

    m_cards.clear();
    for (const auto &snap : snapshot) {
        auto *card = createCardWidget(snap.id, snap.name);
        card->setRole(snap.role);
        card->setAgentEnabled(snap.enabled);
        subagentsLayout->insertWidget(subagentsLayout->count() - 1, card);
        m_cards.insert(snap.id, card);
    }
    subagentCountLabel->setText(QString::number(m_cards.size()));

    if (m_agentListCollapsed) {
        sidebarPanel->setFixedWidth(kSidebarCollapsedWidth);
        applyCollapsedVisualState();
    }

    setMainAgentRole(m_mainAgentRole);

    if (!activeId.isEmpty() && m_cards.contains(activeId))
        selectSubagent(activeId);
    else
        selectMainAgent();

    if (activePage == 1)
        showSettings();

    updateTypingIndicator();
    refreshWorkflow();
}

void MainWindow::buildUi()
{
    auto *backdrop = new AnimatedBackdrop(this);

    auto *shell = new QFrame(backdrop);
    shell->setObjectName("shell");
    shell->setStyleSheet("QFrame#shell { background: transparent; border: none; }");

    auto *shellLayout = new QVBoxLayout(shell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);

    pageStack = new QStackedWidget(shell);
    pageStack->addWidget(buildMainView());
    pageStack->addWidget(buildSettingsPage());
    shellLayout->addWidget(pageStack, 1);

    auto *backdropLayout = new QVBoxLayout(backdrop);
    const int backdropMargin = backdrop->contentMargin();
    backdropLayout->setContentsMargins(backdropMargin, backdropMargin, backdropMargin, backdropMargin);
    backdropLayout->addWidget(shell);

    setCentralWidget(backdrop);
}

void MainWindow::fadeToPage(int index)
{
    if (!pageStack || pageStack->currentIndex() == index)
        return;

    pageStack->setCurrentIndex(index);
    QWidget *w = pageStack->currentWidget();
    if (!w) return;

    auto *effect = new QGraphicsOpacityEffect(w);
    effect->setOpacity(0.0);
    w->setGraphicsEffect(effect);

    auto *anim = new QPropertyAnimation(effect, "opacity", w);
    anim->setDuration(260);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    QPointer<QWidget> guard(w);
    connect(anim, &QPropertyAnimation::finished, w, [guard]() {
        if (guard) guard->setGraphicsEffect(nullptr);
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::showSettings() { fadeToPage(1); }

void MainWindow::showMainView() { fadeToPage(0); }

QWidget *MainWindow::buildMainView()
{
    auto *view = new QWidget(this);

    auto *layout = new QHBoxLayout(view);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    layout->addWidget(buildSidebar());

    auto *column = new QWidget(view);
    column->setStyleSheet("background: transparent;");

    auto *columnLayout = new QVBoxLayout(column);
    columnLayout->setContentsMargins(0, 12, 0, 0);
    columnLayout->setSpacing(8);

    const WorkflowPalette workflowPalette{
        QColor(kTextMain),
        QColor(kTextSubtle),
        QColor(kTextMuted),
        QColor(kAccent),
        QColor(kAccent2),
        QColor(kAccentGreen),
        QColor(kAccentRed)
    };


    auto *switchRow = new QHBoxLayout();
    switchRow->setContentsMargins(0, 0, 0, 0);

    workspaceSwitch = new GlassSegmentedControl(
        {QStringLiteral("Чат"), QStringLiteral("Схема")},
        workflowPalette,
        column
        );

    workspaceSwitch->setFixedSize(240, 40);
    workspaceSwitch->setToolTip(
        QStringLiteral("Чат с агентом или схема оркестрации")
        );

    switchRow->addStretch(1);
    switchRow->addWidget(workspaceSwitch);
    switchRow->addStretch(1);

    columnLayout->addLayout(switchRow);


    workspaceStack = new QStackedWidget(column);
    workspaceStack->setStyleSheet("background: transparent;");

    workspaceStack->addWidget(buildChatArea());

    auto *schemaGlass = new NetworkBackdrop(
        NetworkBackdrop::Surface::Window,
        workspaceStack
        );

    auto *schemaLayout = new QVBoxLayout(schemaGlass);
    schemaLayout->setContentsMargins(8, 8, 8, 8);
    schemaLayout->setSpacing(0);

    workflowCanvas = new WorkflowCanvas(
        workflowPalette,
        schemaGlass
        );

    schemaLayout->addWidget(workflowCanvas);
    workspaceStack->addWidget(schemaGlass);


    const int initialIndex = qBound(
        0, m_workspaceMode, workspaceStack->count() - 1
        );

    workspaceSwitch->setCurrentIndex(initialIndex, false);
    workspaceStack->setCurrentIndex(initialIndex);

    connect(
        workspaceSwitch,
        &GlassSegmentedControl::currentChanged,
        this,
        [this](int index) {
            if (!workspaceStack ||
                index < 0 ||
                index >= workspaceStack->count()) {
                return;
            }

            m_workspaceMode = index;
            workspaceStack->setCurrentIndex(index);

            if (index == 1)
                refreshWorkflow();
        }
        );

    columnLayout->addWidget(workspaceStack, 1);
    layout->addWidget(column, 1);


    codePanelSeparator = new QFrame(view);
    codePanelSeparator->setFixedWidth(0);
    codePanelSeparator->setStyleSheet(
        "background: transparent; border: none;"
        );
    codePanelSeparator->setVisible(false);

    layout->addWidget(codePanelSeparator);
    layout->addWidget(buildCodePanel());

    return view;
}


void MainWindow::refreshWorkflow()
{
    if (!workflowCanvas)
        return;

    QList<QPair<QString, QString>> subagents;

    for (auto it = m_cards.constBegin(); it != m_cards.constEnd(); ++it) {
        SubagentCard *card = it.value();

        if (!card)
            continue;

        subagents.append({
            card->name(),
            card->role()
        });
    }

    QStringList plugins;

    const QString pluginsPath =
        QString(APP_SRC_DIR) + "/PLUGINS";

    QDir pluginsDir(pluginsPath);

    if (pluginsDir.exists()) {
        const QStringList directories = pluginsDir.entryList(
            QDir::Dirs | QDir::NoDotAndDotDot
            );

        for (const QString &directory : directories) {
            const QString pluginPath =
                pluginsDir.filePath(directory);

            if (QFile::exists(pluginPath + "/manifest.md") ||
                QFile::exists(pluginPath + "/manifest.json")) {
                plugins.append(directory);
            }
        }
    }

    workflowCanvas->setContext(
        m_mainAgentName,
        subagents,
        plugins
        );
}
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == messageInput) {
        if (event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter)
                && !(keyEvent->modifiers() & Qt::ShiftModifier)) {
                handleSendClicked();
                return true;
            }
        } else if ((event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) && inputGlowAnim) {
            inputGlowAnim->stop();
            inputGlowAnim->setStartValue(inputGlass->glow());
            inputGlowAnim->setEndValue(event->type() == QEvent::FocusIn ? 1.0 : 0.0);
            inputGlowAnim->start();
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::selectMainAgent()
{
    m_activeAgentId.clear();
    mainStatusCard->setSelected(true);
    for (SubagentCard *card : std::as_const(m_cards))
        card->setSelected(false);
    chatHeaderLabel->setText(m_mainAgentName);
    chatHeaderAvatar->setAgentName(m_mainAgentName);
    refreshComposerPlaceholder();
    redrawActiveHistory();
    updateTypingIndicator();
    showMainView();
    emit mainAgentSelected();
}

void MainWindow::selectSubagent(const QString &id)
{
    auto *target = m_cards.value(id, nullptr);
    if (!target) return;
    m_activeAgentId = id;
    mainStatusCard->setSelected(false);
    for (SubagentCard *card : std::as_const(m_cards))
        card->setSelected(card->id() == id);
    chatHeaderLabel->setText(target->name());
    chatHeaderAvatar->setAgentName(target->name());
    refreshComposerPlaceholder();
    redrawActiveHistory();
    updateTypingIndicator();
    showMainView();
    emit subagentSelected(id);
}

QString MainWindow::addSubagent(const QString &name, const QString &role)
{
    ++m_subagentSeq;
    const QString id = QString("agent-%1").arg(m_subagentSeq);
    const QString displayName = name.isEmpty() ? QString("Агент %1").arg(m_subagentSeq) : name;

    auto *card = createCardWidget(id, displayName);
    card->setRole(role);

    subagentsLayout->insertWidget(subagentsLayout->count() - 1, card);
    m_cards.insert(id, card);
    m_histories.insert(id, {});
    m_agentFolderNames.insert(id, displayName);
    m_agentEnabled.insert(id, true);
    subagentCountLabel->setText(QString::number(m_cards.size()));


    return id;
}

void MainWindow::removeSubagent(const QString &id)
{
    if (auto *card = m_cards.take(id)) {
        card->deleteLater();
        m_histories.remove(id);
        m_agentFolderNames.remove(id);
        m_agentEnabled.remove(id);
        m_pending.remove(id);
        subagentCountLabel->setText(QString::number(m_cards.size()));
        if (m_activeAgentId == id)
            selectMainAgent();
    }
    refreshWorkflow();
}

bool MainWindow::hasSubagent(const QString &id) const { return m_cards.contains(id); }

QStringList MainWindow::subagentIds() const { return m_cards.keys(); }

QString MainWindow::subagentName(const QString &id) const
{
    auto *card = m_cards.value(id, nullptr);
    return card ? card->name() : QString();
}

QString MainWindow::subagentRole(const QString &id) const
{
    const QString backendName = m_agentFolderNames.value(id);
    if (backendName.isEmpty())
        return QString();
    return extractRoleFromMinInfo(m_agentManager->getFile(backendName, "min_info"));
}

void MainWindow::updateUptime()
{
    const qint64 secs = startTime.elapsed() / 1000;
    const int hours = int(secs / 3600);
    const int mins = int((secs % 3600) / 60);
    const int seconds = int(secs % 60);
    if (uptimeLabel) {
        uptimeLabel->setText(QString("%1:%2:%3")
                                 .arg(hours, 2, 10, QChar('0'))
                                 .arg(mins, 2, 10, QChar('0'))
                                 .arg(seconds, 2, 10, QChar('0')));
    }
}
