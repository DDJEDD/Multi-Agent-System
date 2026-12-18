#include "customwidgets.h"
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

namespace {

struct AvatarGradient { QColor start; QColor end; };
const QList<AvatarGradient> kAvatarGradients = {
    {QColor("#7c9bff"), QColor("#4c6fff")},
    {QColor("#ff9ecf"), QColor("#ff5f9e")},
    {QColor("#7fe7c4"), QColor("#22b783")},
    {QColor("#ffd479"), QColor("#f6a622")},
    {QColor("#b39bff"), QColor("#7c5cff")},
    {QColor("#7fd4ff"), QColor("#2fa3e0")},
    };

} // namespace

ToggleSwitch::ToggleSwitch(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(46, 28);
    setCursor(Qt::PointingHandCursor);
    m_anim = new QPropertyAnimation(this, "knobPos", this);
    m_anim->setDuration(260);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
}

void ToggleSwitch::setChecked(bool checked, bool animate)
{
    if (m_checked == checked) return;
    m_checked = checked;
    const qreal target = checked ? 1.0 : 0.0;
    if (animate) {
        m_anim->stop();
        m_anim->setStartValue(m_knobPos);
        m_anim->setEndValue(target);
        m_anim->start();
    } else {
        setKnobPos(target);
    }
}

void ToggleSwitch::setKnobPos(qreal pos) { m_knobPos = pos; update(); }

void ToggleSwitch::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setChecked(!m_checked);
        emit toggled(m_checked);
    }
    QWidget::mousePressEvent(event);
}

void ToggleSwitch::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal t = qBound(0.0, m_knobPos, 1.0);
    const QRectF track = QRectF(rect()).adjusted(1, 1, -1, -1);
    const qreal r = track.height() / 2.0;

    const QColor off = Glass::tokens().dark ? QColor(255, 255, 255, 40) : QColor(0, 0, 0, 38);
    p.setPen(Qt::NoPen);
    p.setBrush(lerpColor(off, QColor(kAccentGreen), t));
    p.drawRoundedRect(track, r, r);

    const qreal d = track.height() - 4;
    const QRectF knob(track.left() + 2 + t * (track.width() - d - 4), track.top() + 2, d, d);

    p.setBrush(QColor(0, 0, 0, 45));                       // мягкая тень ручки
    p.drawEllipse(knob.translated(0, 1.5).adjusted(-0.5, -0.5, 0.5, 0.5));
    p.setBrush(Qt::white);
    p.drawEllipse(knob);
}


AnimatedIconButton::AnimatedIconButton(const QString &glyph, const QString &baseColor, const QString &hoverColor, QWidget *parent)
    : QPushButton(parent)
    , m_glyph(glyph)
    , m_baseColor(baseColor)
    , m_hoverColor(hoverColor)
{
    setCursor(Qt::PointingHandCursor);
    m_anim = new QPropertyAnimation(this, "spin", this);
    m_anim->setDuration(380);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
}

void AnimatedIconButton::setSpin(qreal degrees) { m_spin = degrees; update(); }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void AnimatedIconButton::enterEvent(QEnterEvent *event)
#else
void AnimatedIconButton::enterEvent(QEvent *event)
#endif
{
    m_anim->stop();
    m_anim->setStartValue(m_spin);
    m_anim->setEndValue(90.0);
    m_anim->start();
    QPushButton::enterEvent(event);
}

void AnimatedIconButton::leaveEvent(QEvent *event)
{
    m_anim->stop();
    m_anim->setStartValue(m_spin);
    m_anim->setEndValue(0.0);
    m_anim->start();
    QPushButton::leaveEvent(event);
}

void AnimatedIconButton::paintEvent(QPaintEvent *event)
{
    QPushButton::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(rect().center());
    painter.rotate(m_spin);

    painter.setPen(QColor(underMouse() ? m_hoverColor : m_baseColor));
    painter.drawText(QRect(-width() / 2, -height() / 2, width(), height()), Qt::AlignCenter, m_glyph);
}


AgentAvatar::AgentAvatar(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(40, 40);
    setAgentName("?");
}

void AgentAvatar::setAgentName(const QString &name)
{
    const QString trimmed = name.trimmed();
    const QStringList parts = trimmed.split(' ', Qt::SkipEmptyParts);

    QString initials;
    if (!parts.isEmpty())
        initials += parts.first().at(0).toUpper();
    if (parts.size() > 1)
        initials += parts.at(1).at(0).toUpper();
    else if (!parts.isEmpty() && parts.first().size() > 1)
        initials += parts.first().at(1).toUpper();

    m_initials = initials.isEmpty() ? "?" : initials;
    m_paletteIndex = trimmed.isEmpty() ? 0 : int(qHash(trimmed) % uint(kAvatarGradients.size()));
    update();
}

void AgentAvatar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const auto &grad = kAvatarGradients.at(m_paletteIndex);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    QLinearGradient gradient(r.topLeft(), r.bottomRight());
    gradient.setColorAt(0, grad.start);
    gradient.setColorAt(1, grad.end);
    painter.setPen(Qt::NoPen);
    painter.setBrush(gradient);
    painter.drawEllipse(r);

    QFont font = painter.font();
    font.setWeight(QFont::DemiBold);
    font.setPointSize(qMax(9, height() / 3));
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(rect(), Qt::AlignCenter, m_initials);
}


ClickableLabel::ClickableLabel(QWidget *parent) : QLabel(parent) { setCursor(Qt::PointingHandCursor); }
ClickableLabel::ClickableLabel(const QString &text, QWidget *parent) : QLabel(text, parent) { setCursor(Qt::PointingHandCursor); }

void ClickableLabel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) emit clicked();
    QLabel::mousePressEvent(event);
}


ClickableFrame::ClickableFrame(QWidget *parent)
    : QFrame(parent)
{
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    applyStyle();
}

void ClickableFrame::setSelected(bool selected) { m_selected = selected; applyStyle(); }

void ClickableFrame::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) emit clicked();
    QFrame::mousePressEvent(event);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void ClickableFrame::enterEvent(QEnterEvent *event)
#else
void ClickableFrame::enterEvent(QEvent *event)
#endif
{
    m_hovered = true;
    applyStyle();
    QFrame::enterEvent(event);
}

void ClickableFrame::leaveEvent(QEvent *event)
{
    m_hovered = false;
    applyStyle();
    QFrame::leaveEvent(event);
}

void ClickableFrame::applyStyle()
{
    setStyleSheet(glassCardStyle("ClickableFrame", m_selected, m_hovered));
}
