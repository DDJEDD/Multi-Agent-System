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

QWidget *MainWindow::buildCodePanel()
{
    auto *panel = new NetworkBackdrop(NetworkBackdrop::Surface::Panel, this);
    codePanelContainer = panel;
    panel->setFixedWidth(0);

    auto *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(23, 23, 23, 23);
    layout->setSpacing(10);

    auto *headerRow = new QHBoxLayout();
    headerRow->setSpacing(8);

    codePanelTitle = new QLabel("Код", panel);
    codePanelTitle->setStyleSheet(QString(
                                      "color: %1; font-size: 14px; font-weight: 700; border: none; background: transparent;"
                                      ).arg(kTextMain));

    auto *copyBtn = new AnimatedIconButton("⧉", kTextMuted, kAccent, panel);
    copyBtn->setFixedSize(28, 28);
    copyBtn->setToolTip("Скопировать код");
    copyBtn->setStyleSheet(iconButtonStyle(kAccent, 12, 14));
    connect(copyBtn, &QPushButton::clicked, this, [this]() {
        QGuiApplication::clipboard()->setText(codePanelBody->toPlainText());
    });

    auto *closeBtn = new AnimatedIconButton("✕", kTextMuted, kAccentRed, panel);
    closeBtn->setFixedSize(28, 28);
    closeBtn->setToolTip("Закрыть панель кода");
    closeBtn->setStyleSheet(iconButtonStyle(kAccentRed, 12, 14));
    connect(closeBtn, &QPushButton::clicked, this, &MainWindow::hideCodePanel);

    headerRow->addWidget(codePanelTitle, 1);
    headerRow->addWidget(copyBtn);
    headerRow->addWidget(closeBtn);
    layout->addLayout(headerRow);

    codePanelBody = new QPlainTextEdit(panel);
    codePanelBody->setReadOnly(true);
    codePanelBody->setLineWrapMode(QPlainTextEdit::NoWrap);
    codePanelBody->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    codePanelBody->setStyleSheet(QString(
                                     "QPlainTextEdit {"
                                     "   background-color: rgba(0,0,0,%4);"
                                     "   color: %1;"
                                     "   border: 1px solid %2;"
                                     "   border-radius: 16px;"
                                     "   padding: 12px;"
                                     "   font-size: 12px;"
                                     "}"
                                     "QScrollBar:vertical { background: transparent; width: 8px; margin: 0px; }"
                                     "QScrollBar::handle:vertical { background: %2; border-radius: 4px; min-height: 24px; }"
                                     "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
                                     ).arg(kTextMain, Glass::css(Glass::tokens().stroke)).arg(Glass::tokens().dark ? 90 : 18));
    layout->addWidget(codePanelBody, 1);

    codeTypewriterCursorBlink = new QTimer(this);
    codeTypewriterCursorBlink->setInterval(430);
    connect(codeTypewriterCursorBlink, &QTimer::timeout, this, [this]() {
        m_typewriterCursorVisible = !m_typewriterCursorVisible;
        updateTypewriterCursorDisplay();
    });

    return panel;
}

void MainWindow::showCodePanel(const QString &code, const QString &title)
{
    codePanelTitle->setText(title.isEmpty() ? "Код" : title);

    if (codeTypewriterTimer && codeTypewriterTimer->isActive())
        codeTypewriterTimer->stop();

    codePanelBody->clear();
    m_typewriterFullText = code;
    m_typewriterPos = 0;
    m_typewriterCursorVisible = true;
    m_typewriterCursorDrawn = false;

    if (!codeTypewriterTimer) {
        codeTypewriterTimer = new QTimer(this);
        connect(codeTypewriterTimer, &QTimer::timeout, this, &MainWindow::advanceCodeTypewriter);
    }

    const bool wasOpen = m_codePanelOpen;
    codePanelSeparator->setVisible(true);
    m_codePanelOpen = true;

    if (!wasOpen) {
        auto *anim = new QVariantAnimation(this);
        anim->setDuration(380);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        anim->setStartValue(0);
        anim->setEndValue(kCodePanelWidth);
        connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
            codePanelContainer->setFixedWidth(value.toInt());
        });
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    } else {
        codePanelContainer->setFixedWidth(kCodePanelWidth);
    }

    if (codeTypewriterCursorBlink)
        codeTypewriterCursorBlink->start();

    codeTypewriterTimer->start(8);
}

void MainWindow::advanceCodeTypewriter()
{
    if (m_typewriterPos >= m_typewriterFullText.size()) {
        codeTypewriterTimer->stop();
        if (codeTypewriterCursorBlink)
            codeTypewriterCursorBlink->stop();
        m_typewriterCursorVisible = false;
        updateTypewriterCursorDisplay();
        return;
    }

    // убираем курсор перед вставкой, иначе символ «▌» застрянет посреди текста
    if (m_typewriterCursorDrawn) {
        m_typewriterCursorVisible = false;
        updateTypewriterCursorDisplay();
        m_typewriterCursorVisible = true;
    }

    const int chunk = 2 + int(QRandomGenerator::global()->bounded(5)); // 2..6 символов
    const int end = qMin(m_typewriterPos + chunk, int(m_typewriterFullText.size()));

    QTextCursor cursor(codePanelBody->document());
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(m_typewriterFullText.mid(m_typewriterPos, end - m_typewriterPos));

    m_typewriterPos = end;

    QScrollBar *bar = codePanelBody->verticalScrollBar();
    bar->setValue(bar->maximum());
}

void MainWindow::updateTypewriterCursorDisplay()
{
    if (!codePanelBody) return;

    QTextCursor cursor(codePanelBody->document());
    cursor.movePosition(QTextCursor::End);

    if (m_typewriterCursorDrawn) {
        cursor.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
    }

    if (m_typewriterCursorVisible && m_typewriterPos < m_typewriterFullText.size()) {
        cursor.insertText("▌");
        m_typewriterCursorDrawn = true;
    } else {
        m_typewriterCursorDrawn = false;
    }
}

void MainWindow::hideCodePanel()
{
    if (!m_codePanelOpen) return;
    m_codePanelOpen = false;

    if (codeTypewriterTimer)
        codeTypewriterTimer->stop();
    if (codeTypewriterCursorBlink)
        codeTypewriterCursorBlink->stop();

    auto *anim = new QVariantAnimation(this);
    anim->setDuration(320);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    anim->setStartValue(codePanelContainer->width());
    anim->setEndValue(0);

    connect(anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        codePanelContainer->setFixedWidth(value.toInt());
    });

    connect(anim, &QVariantAnimation::finished, this, [this]() {
        codePanelSeparator->setVisible(false);
    });

    anim->start(QAbstractAnimation::DeleteWhenStopped);
}
