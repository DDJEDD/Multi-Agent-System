#include "subagentcard.h"
#include "theme.h"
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

SubagentCard::SubagentCard(const QString &id, const QString &name, QWidget *parent)
    : QFrame(parent)
    , m_id(id)
{
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(10, 8, 8, 8);
    outer->setSpacing(4);
    m_outer = outer;

    auto *topRow = new QHBoxLayout();
    topRow->setSpacing(8);

    m_avatar = new AgentAvatar(this);
    m_avatar->setFixedSize(32, 32);
    m_avatar->setAgentName(name);

    m_statusDot = new QLabel("●", this);
    m_statusDot->setFixedWidth(10);
    m_statusDot->setStyleSheet(QString("font-size: 11px; border: none; background: transparent; color: %1;").arg(kStatusIdle));

    m_nameEdit = new QLineEdit(name, this);
    m_nameEdit->setPlaceholderText("Имя агента");
    m_nameEdit->setToolTip("Имя агента");
    m_nameEdit->setFrame(false);
    m_nameEdit->setStyleSheet(QString(
                                  "QLineEdit {"
                                  "   background: transparent;"
                                  "   border: none;"
                                  "   color: %1;"
                                  "   font-size: 14px;"
                                  "   font-weight: 600;"
                                  "   padding: 0px;"
                                  "}"
                                  ).arg(kTextMain));
    connect(m_nameEdit, &QLineEdit::editingFinished, this, [this]() {
        m_avatar->setAgentName(m_nameEdit->text());
        emit nameEdited(m_id, m_nameEdit->text());
    });

    m_toggleSwitch = new ToggleSwitch(this);
    m_toggleSwitch->setToolTip("Включить/выключить агента");
    m_toggleSwitch->setChecked(true, false);
    connect(m_toggleSwitch, &ToggleSwitch::toggled, this, [this](bool enabled) {
        m_enabled = enabled;
        applyStatusStyle();
        emit enabledToggled(m_id, enabled);
    });

    m_settingsButton = new AnimatedIconButton("⚙", kTextMuted, kAccent, this);
    m_settingsButton->setFixedSize(28, 28);
    m_settingsButton->setToolTip("Настройки агента");
    m_settingsButton->setStyleSheet(iconButtonStyle(kAccent, 16, 14));
    connect(m_settingsButton, &QPushButton::clicked, this, [this]() {
        emit settingsRequested(m_id);
    });

    topRow->addWidget(m_avatar);
    topRow->addWidget(m_statusDot);
    topRow->addWidget(m_nameEdit, 1);
    topRow->addWidget(m_toggleSwitch);
    topRow->addWidget(m_settingsButton);
    outer->addLayout(topRow);

    m_roleLabel = new ClickableLabel(this);
    m_roleLabel->setStyleSheet(QString(
                                   "font-size: 11px; border: none; background: transparent; color: %1; padding-left: 22px;"
                                   ).arg(kTextSubtle));
    m_roleLabel->setToolTip("Нажмите, чтобы открыть историю переписки");
    connect(m_roleLabel, &ClickableLabel::clicked, this, [this]() { emit clicked(m_id); });
    outer->addWidget(m_roleLabel);

    m_statusLabel = new ClickableLabel("Ожидание", this);
    m_statusLabel->setStyleSheet(QString(
                                     "font-size: 11px; border: none; background: transparent; color: %1; padding-left: 22px;"
                                     ).arg(kTextMuted));
    m_statusLabel->setToolTip("Нажмите, чтобы открыть историю переписки");
    connect(m_statusLabel, &ClickableLabel::clicked, this, [this]() { emit clicked(m_id); });
    outer->addWidget(m_statusLabel);

    setRole(QString());
    applyCardStyle();
    applyStatusStyle();
}

QString SubagentCard::name() const { return m_nameEdit->text(); }

void SubagentCard::setName(const QString &name)
{
    if (m_nameEdit->text() != name) m_nameEdit->setText(name);
    m_avatar->setAgentName(name);
}

void SubagentCard::setRole(const QString &role) { m_role = role; refreshRolePreview(); }
void SubagentCard::setStatus(Status status) { m_status = status; applyStatusStyle(); }

void SubagentCard::setAgentEnabled(bool enabled)
{
    m_enabled = enabled;
    m_toggleSwitch->setChecked(enabled);
    applyStatusStyle();
}

void SubagentCard::setCollapsed(bool collapsed)
{
    m_collapsed = collapsed;
    m_statusDot->setVisible(!collapsed);
    m_roleLabel->setVisible(!collapsed);
    m_statusLabel->setVisible(!collapsed);
    m_nameEdit->setVisible(!collapsed);
    m_toggleSwitch->setVisible(!collapsed);
    m_settingsButton->setVisible(!collapsed);
    m_outer->setContentsMargins(collapsed ? 6 : 10, 8, collapsed ? 6 : 8, 8);
}

void SubagentCard::setSelected(bool selected) { m_selected = selected; applyCardStyle(); }

void SubagentCard::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) emit clicked(m_id);
    QFrame::mousePressEvent(event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void SubagentCard::enterEvent(QEnterEvent *event)
#else
void SubagentCard::enterEvent(QEvent *event)
#endif
{
    m_hovered = true;
    applyCardStyle();
    QFrame::enterEvent(event);
}

void SubagentCard::leaveEvent(QEvent *event)
{
    m_hovered = false;
    applyCardStyle();
    QFrame::leaveEvent(event);
}

void SubagentCard::applyCardStyle()
{
    setStyleSheet(glassCardStyle("SubagentCard", m_selected, m_hovered));
}

void SubagentCard::applyStatusStyle()
{
    QString color;
    QString text;
    switch (m_status) {
    case Status::Idle:   color = kStatusIdle;   text = "Ожидание";  break;
    case Status::Active: color = kStatusActive; text = "Активен";   break;
    case Status::Busy:   color = kStatusBusy;   text = "Выполняет"; break;
    case Status::Error:  color = kStatusError;  text = "Ошибка";    break;
    }
    if (!m_enabled) color = kTextMuted;
    m_statusDot->setStyleSheet(QString("font-size: 11px; border: none; background: transparent; color: %1;").arg(color));
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(QString(
                                     "font-size: 11px; border: none; background: transparent; color: %1; padding-left: 22px;"
                                     ).arg(color));
}

void SubagentCard::refreshRolePreview()
{
    QString preview = m_role.trimmed().isEmpty() ? QString("Роль не задана") : m_role;
    preview.replace('\n', ' ');
    const QFontMetrics metrics(m_roleLabel->font());
    m_roleLabel->setText(metrics.elidedText(preview, Qt::ElideRight, 208));
}
