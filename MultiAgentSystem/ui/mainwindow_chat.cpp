#include "mainwindow.h"
#include "chatwidgets.h"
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

QWidget *MainWindow::buildChatArea()
{
    auto *panel = new NetworkBackdrop(NetworkBackdrop::Surface::Window, this);

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(23, 21, 23, 23);
    layout->setSpacing(12);

    // --- шапка: стеклянная «таблетка» ---
    auto *headerGlass = new NetworkBackdrop(NetworkBackdrop::Surface::Pill, panel);
    headerGlass->setFixedHeight(58);
    auto *headerRow = new QHBoxLayout(headerGlass);
    headerRow->setContentsMargins(14, 8, 18, 8);
    headerRow->setSpacing(12);

    chatHeaderAvatar = new AgentAvatar(headerGlass);
    chatHeaderAvatar->setFixedSize(38, 38);
    chatHeaderAvatar->setAgentName(m_mainAgentName);

    auto *titleCol = new QVBoxLayout();
    titleCol->setSpacing(0);
    chatHeaderLabel = new QLabel(m_mainAgentName, headerGlass);
    chatHeaderLabel->setStyleSheet(QString("color: %1; font-size: 16px; font-weight: 700; border: none; background: transparent;").arg(kTextMain));
    chatHeaderSub = new QLabel("● в сети", headerGlass);
    chatHeaderSub->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(kAccentGreen));
    titleCol->addWidget(chatHeaderLabel);
    titleCol->addWidget(chatHeaderSub);

    headerRow->addWidget(chatHeaderAvatar);
    headerRow->addLayout(titleCol);
    headerRow->addStretch(1);
    layout->addWidget(headerGlass);

    // --- лента сообщений ---
    auto *chatBackdropContainer = new NetworkBackdrop(NetworkBackdrop::Surface::Card, panel);
    auto *chatBackdropLayout = new QVBoxLayout(chatBackdropContainer);
    chatBackdropLayout->setContentsMargins(2, 2, 2, 2);

    chatScroll = new QScrollArea(chatBackdropContainer);
    chatScroll->setWidgetResizable(true);
    chatScroll->setFrameShape(QFrame::NoFrame);
    chatScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    chatScroll->setStyleSheet(QString(
                                  "QScrollArea { background: transparent; border: none; }"
                                  "QScrollBar:vertical { background: transparent; width: 8px; margin: 4px 2px; }"
                                  "QScrollBar::handle:vertical { background: %1; border-radius: 3px; min-height: 28px; }"
                                  "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
                                  ).arg(Glass::css(Glass::tokens().stroke)));
    chatScroll->viewport()->setStyleSheet("background: transparent;");

    chatBubblesHost = new QWidget(chatScroll);
    chatBubblesHost->setStyleSheet("background: transparent;");
    chatBubblesLayout = new QVBoxLayout(chatBubblesHost);
    chatBubblesLayout->setContentsMargins(18, 18, 18, 18);
    chatBubblesLayout->setSpacing(14);
    chatBubblesLayout->addStretch(1);

    typingRow = new TypingRow(chatBubblesHost);
    chatBubblesLayout->addWidget(typingRow);

    chatScroll->setWidget(chatBubblesHost);
    chatBackdropLayout->addWidget(chatScroll);
    layout->addWidget(chatBackdropContainer, 1);

    connect(chatScroll->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int v) {
        if (m_autoScrolling) return;
        m_stickBottom = v >= chatScroll->verticalScrollBar()->maximum() - 40;
    });

    // --- чип «думаю…» ---
    thinkingChip = new QFrame(panel);
    thinkingChip->setStyleSheet(QString(
                                    "QFrame {"
                                    "   background: %1;"
                                    "   border: 1px solid %2;"
                                    "   border-radius: 15px;"
                                    "}"
                                    ).arg(Glass::css(Glass::tokens().tintStrong), Glass::css(Glass::tokens().stroke)));

    auto *chipLayout = new QHBoxLayout(thinkingChip);
    chipLayout->setContentsMargins(14, 7, 16, 7);
    chipLayout->setSpacing(8);

    thinkingDot = new QLabel("●", thinkingChip);
    thinkingDot->setStyleSheet(QString("color: %1; font-size: 12px; border:none; background:transparent;").arg(kAccent));

    thinkingText = new QLabel("Думаю…", thinkingChip);
    thinkingText->setStyleSheet(QString("color: %1; font-size: 12px; font-weight: 600; border:none; background:transparent;").arg(kTextMain));

    chipLayout->addWidget(thinkingDot);
    chipLayout->addWidget(thinkingText, 1);

    thinkingOpacity = new QGraphicsOpacityEffect(thinkingChip);
    thinkingOpacity->setOpacity(0.0);
    thinkingChip->setGraphicsEffect(thinkingOpacity);
    thinkingChip->setVisible(false);

    thinkingFade = new QPropertyAnimation(thinkingOpacity, "opacity", this);
    thinkingFade->setDuration(260);
    thinkingFade->setEasingCurve(QEasingCurve::OutCubic);

    thinkingPulse = new QVariantAnimation(this);
    thinkingPulse->setDuration(650);
    thinkingPulse->setStartValue(0.25);
    thinkingPulse->setEndValue(1.0);
    thinkingPulse->setEasingCurve(QEasingCurve::InOutSine);
    thinkingPulse->setLoopCount(-1);
    connect(thinkingPulse, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        QColor c(kAccent);
        c.setAlphaF(value.toReal());
        thinkingDot->setStyleSheet(QString("color: %1; font-size: 12px; border:none; background:transparent;")
                                       .arg(c.name(QColor::HexArgb)));
    });

    thinkingHideTimer = new QTimer(this);
    thinkingHideTimer->setSingleShot(true);
    thinkingHideTimer->setInterval(3000);
    connect(thinkingHideTimer, &QTimer::timeout, this, [this]() {
        thinkingFade->stop();
        thinkingFade->setStartValue(thinkingOpacity->opacity());
        thinkingFade->setEndValue(0.0);
        thinkingFade->start();
        thinkingPulse->stop();
    });

    layout->addWidget(thinkingChip, 0, Qt::AlignLeft);

    // --- поле ввода: стеклянная капсула с тонким кольцом при фокусе ---
    inputGlass = new NetworkBackdrop(NetworkBackdrop::Surface::Pill, panel);
    inputGlowAnim = new QPropertyAnimation(inputGlass, "glow", inputGlass);
    inputGlowAnim->setDuration(260);
    inputGlowAnim->setEasingCurve(QEasingCurve::OutCubic);

    auto *inputLayout = new QHBoxLayout(inputGlass);
    inputLayout->setContentsMargins(18, 9, 9, 9);
    inputLayout->setSpacing(8);

    messageInput = new QPlainTextEdit(inputGlass);
    messageInput->setFixedHeight(44);
    messageInput->setFrameShape(QFrame::NoFrame);
    messageInput->setStyleSheet(QString(
                                    "QPlainTextEdit {"
                                    "   background: transparent;"
                                    "   border: none;"
                                    "   color: %1;"
                                    "   font-size: 14px;"
                                    "   padding-top: 4px;"
                                    "}"
                                    ).arg(kTextMain));
    messageInput->viewport()->setStyleSheet("background: transparent;");
    messageInput->installEventFilter(this);

    auto *send = new SendButton(inputGlass);
    sendButton = send;
    connect(sendButton, &QPushButton::clicked, this, &MainWindow::handleSendClicked);

    connect(messageInput, &QPlainTextEdit::textChanged, this, [this, send]() {
        send->setReady(!messageInput->toPlainText().trimmed().isEmpty());
        const int lines = qMax(1, int(messageInput->document()->size().height()));
        const int lineH = QFontMetrics(messageInput->font()).lineSpacing() + 2;
        messageInput->setFixedHeight(qBound(44, lines * lineH + 16, 150));
    });

    inputLayout->addWidget(messageInput, 1);
    inputLayout->addWidget(sendButton, 0, Qt::AlignBottom);

    layout->addWidget(inputGlass);

    return panel;
}

void MainWindow::handleThinkingContext(const QString &stage, const QString &message)
{
    Q_UNUSED(stage);
    if (!thinkingChip) return;

    QString shortMsg = message;
    shortMsg.replace('\n', ' ');
    const QFontMetrics metrics(thinkingText->font());
    thinkingText->setText(metrics.elidedText("🧠 " + shortMsg, Qt::ElideRight, 360));

    thinkingChip->setVisible(true);
    thinkingFade->stop();
    thinkingFade->setStartValue(thinkingOpacity->opacity());
    thinkingFade->setEndValue(1.0);
    thinkingFade->start();

    if (thinkingPulse->state() != QAbstractAnimation::Running)
        thinkingPulse->start();

    thinkingHideTimer->start();

    refreshAgentsFromDisk();
}

void MainWindow::appendMainMessage(const QString &text, bool isUser, const QString &code) { appendHistory(QString(), text, isUser, code); }

void MainWindow::appendSubagentMessage(const QString &id, const QString &text, bool isUser, const QString &code) { appendHistory(id, text, isUser, code); }

void MainWindow::appendHistory(const QString &agentId, const QString &text, bool isUser, const QString &code)
{
    ChatEntry entry{text, isUser, QDateTime::currentDateTime().toString("hh:mm"), code};
    m_histories[agentId].append(entry);
    if (agentId == m_activeAgentId)
        renderMessage(entry, true);
}

void MainWindow::renderMessage(const ChatEntry &entry, bool animate)
{
    const QString author = entry.isUser
                               ? "Вы"
                               : (m_activeAgentId.isEmpty() ? m_mainAgentName : subagentName(m_activeAgentId));

    auto *bubble = new ChatBubble(author, entry.text, entry.time, entry.isUser, entry.code,
                                  animate && !entry.isUser,
                                  [this]() { if (m_stickBottom) scrollChatToBottom(false); },
                                  chatBubblesHost);
    // перед индикатором набора (он всегда последний)
    chatBubblesLayout->insertWidget(chatBubblesLayout->count() - 1, bubble);
    if (animate)
        bubble->playEntrance();

    if (m_stickBottom)
        QTimer::singleShot(0, this, [this, animate]() { scrollChatToBottom(animate); });
}

void MainWindow::scrollChatToBottom(bool smooth)
{
    if (!chatScroll) return;
    QScrollBar *bar = chatScroll->verticalScrollBar();

    if (!smooth) {
        bar->setValue(bar->maximum());
        return;
    }

    if (m_scrollAnim)
        m_scrollAnim->stop();

    auto *anim = new QPropertyAnimation(bar, "value", this);
    anim->setDuration(380);
    anim->setStartValue(bar->value());
    anim->setEndValue(bar->maximum());
    anim->setEasingCurve(QEasingCurve::OutCubic);
    m_autoScrolling = true;
    connect(anim, &QPropertyAnimation::finished, this, [this]() {
        m_autoScrolling = false;
        m_stickBottom = true;
    });
    m_scrollAnim = anim;
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::redrawActiveHistory()
{
    // [stretch, пузыри..., typingRow] — удаляем только пузыри
    while (chatBubblesLayout->count() > 2) {
        QLayoutItem *item = chatBubblesLayout->takeAt(1);
        delete item->widget();
        delete item;
    }

    m_stickBottom = true;
    const auto entries = m_histories.value(m_activeAgentId);
    for (const auto &entry : entries)
        renderMessage(entry, false);

    QTimer::singleShot(0, this, [this]() { scrollChatToBottom(false); });
}

void MainWindow::updateTypingIndicator()
{
    if (!typingRow) return;

    const bool on = m_pending.contains(m_activeAgentId)
                    && (m_activeAgentId.isEmpty() || m_agentEnabled.value(m_activeAgentId, true));
    auto *row = static_cast<TypingRow *>(typingRow);
    row->setAgentName(m_activeAgentId.isEmpty() ? m_mainAgentName : subagentName(m_activeAgentId));
    row->setActive(on);

    if (chatHeaderSub) {
        const bool enabled = m_activeAgentId.isEmpty() || m_agentEnabled.value(m_activeAgentId, true);
        if (on) {
            chatHeaderSub->setText("печатает…");
            chatHeaderSub->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(kAccent));
        } else if (!enabled) {
            chatHeaderSub->setText("● выключен");
            chatHeaderSub->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(kTextMuted));
        } else {
            chatHeaderSub->setText("● в сети");
            chatHeaderSub->setStyleSheet(QString("color: %1; font-size: 11px; border: none; background: transparent;").arg(kAccentGreen));
        }
    }

    if (on && m_stickBottom)
        QTimer::singleShot(0, this, [this]() { scrollChatToBottom(true); });
}

void MainWindow::refreshComposerPlaceholder()
{
    const QString targetName = m_activeAgentId.isEmpty() ? m_mainAgentName : subagentName(m_activeAgentId);
    messageInput->setPlaceholderText(
        QString("Написать агенту «%1»…  (Enter — отправить, Shift+Enter — новая строка)").arg(targetName));
}

void MainWindow::handleSendClicked()
{
    const QString text = messageInput->toPlainText().trimmed();
    if (text.isEmpty())
        return;

    m_stickBottom = true;

    const bool enabled = m_activeAgentId.isEmpty() || m_agentEnabled.value(m_activeAgentId, true);
    if (!enabled) {
        appendHistory(m_activeAgentId, text, true);
        appendHistory(m_activeAgentId, "Агент выключен.", false);
        messageInput->clear();
        return;
    }

    appendHistory(m_activeAgentId, text, true);

    const QString backendName = m_agentFolderNames.value(m_activeAgentId, m_mainAgentName);
    const qint64 chatId = uiChatIdFor(m_activeAgentId);

    // индикатор «печатает…» до прихода ответа (страховка — 90 секунд)
    const QString pendingId = m_activeAgentId;
    m_pending.insert(pendingId);
    updateTypingIndicator();
    QTimer::singleShot(90000, this, [this, pendingId]() {
        if (m_pending.remove(pendingId))
            updateTypingIndicator();
    });

    m_agentManager->reqAgent(text, chatId, backendName, MessageSource::UI);

    emit messageSubmitted(m_activeAgentId, backendName, text);
    messageInput->clear();
}

void MainWindow::receiveAgentReply(const QString &agentId, const QString &text, const QString &code)
{
    appendHistory(agentId, text, false, code);
}
