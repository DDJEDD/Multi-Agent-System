#pragma once
// Виджеты ленты чата. Подключать только из mainwindow_chat.cpp (классы целиком inline).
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
#include "customwidgets.h"
#include "theme.h"
#include "liquidglass.h"

using namespace Theme;

inline QString renderRich(const QString &raw, bool typing)
{
    QString s = raw.toHtmlEscaped();

    static const QRegularExpression codeRe("`([^`\n]+)`");
    static const QRegularExpression boldRe("\\*\\*(.+?)\\*\\*");
    static const QRegularExpression listRe("(^|\n)- ");

    s.replace(codeRe, QString("<span style=\"background-color:%1; font-family:monospace;\">&nbsp;\\1&nbsp;</span>").arg(kBorder));
    s.replace(boldRe, "<b>\\1</b>");
    s.replace(listRe, "\\1• ");
    s.replace("\n", "<br/>");

    if (typing)
        s += QString("<span style=\"color:%1;\">&#9613;</span>").arg(kAccent);
    return s;
}


class ClickRow : public QFrame
{
public:
    std::function<void()> onClick;
    explicit ClickRow(QWidget *parent = nullptr) : QFrame(parent) { setCursor(Qt::PointingHandCursor); }

protected:
    void mousePressEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton && onClick)
            onClick();
        QFrame::mousePressEvent(e);
    }
};

// Сворачиваемый блок кода внутри пузыря
class CodeBlockWidget : public QFrame
{
public:
    explicit CodeBlockWidget(const QString &code, QWidget *parent = nullptr)
        : QFrame(parent)
    {
        const auto &g = Glass::tokens();

        auto *outer = new QVBoxLayout(this);
        outer->setContentsMargins(0, 8, 0, 0);
        outer->setSpacing(0);

        m_header = new ClickRow(this);
        m_header->setObjectName("codeHeader");
        m_header->setStyleSheet(QString(
                                    "QFrame#codeHeader {"
                                    "   background-color: %1;"
                                    "   border: 1px solid %2;"
                                    "   border-top-left-radius: 12px;"
                                    "   border-top-right-radius: 12px;"
                                    "}"
                                    ).arg(Glass::css(g.tint), Glass::css(g.stroke)));

        auto *headerLayout = new QHBoxLayout(m_header);
        headerLayout->setContentsMargins(12, 6, 8, 6);
        headerLayout->setSpacing(6);

        m_chevron = new QLabel("▸", m_header);
        m_chevron->setStyleSheet(QString(
                                     "color: %1; border: none; background: transparent; font-size: 11px;"
                                     ).arg(kAccent));

        auto *label = new QLabel("Код", m_header);
        label->setStyleSheet(QString(
                                 "color: %1; border: none; background: transparent; font-size: 11px; font-weight: 600;"
                                 ).arg(kTextSubtle));

        auto *copyBtn = new AnimatedIconButton("⧉", kTextMuted, kAccent, m_header);
        copyBtn->setFixedSize(24, 24);
        copyBtn->setToolTip("Скопировать код");
        copyBtn->setStyleSheet(iconButtonStyle(kAccent));
        connect(copyBtn, &QPushButton::clicked, this, [code]() {
            QGuiApplication::clipboard()->setText(code);
        });

        headerLayout->addWidget(m_chevron);
        headerLayout->addWidget(label, 1);
        headerLayout->addWidget(copyBtn);
        m_header->onClick = [this]() { toggle(); };

        m_container = new QWidget(this);
        m_container->setMinimumHeight(0);
        m_container->setMaximumHeight(0);
        m_container->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        auto *containerLayout = new QVBoxLayout(m_container);
        containerLayout->setContentsMargins(0, 0, 0, 0);
        containerLayout->setSpacing(0);

        m_body = new QPlainTextEdit(m_container);
        m_body->setPlainText(code);
        m_body->setReadOnly(true);
        m_body->setLineWrapMode(QPlainTextEdit::NoWrap);
        m_body->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        m_body->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        m_body->setStyleSheet(QString(
                                  "QPlainTextEdit {"
                                  "   background-color: rgba(0,0,0,%4);"
                                  "   color: %1;"
                                  "   border: 1px solid %2;"
                                  "   border-top: none;"
                                  "   border-bottom-left-radius: 12px;"
                                  "   border-bottom-right-radius: 12px;"
                                  "   padding: 8px;"
                                  "   font-size: 12px;"
                                  "}"
                                  "QScrollBar:vertical { background: transparent; width: 8px; margin: 0px; }"
                                  "QScrollBar::handle:vertical { background: %2; border-radius: 4px; min-height: 24px; }"
                                  "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
                                  ).arg(kTextMain, Glass::css(g.stroke)).arg(g.dark ? 90 : 18));

        containerLayout->addWidget(m_body);

        outer->addWidget(m_header);
        outer->addWidget(m_container);

        const int lineH = QFontMetrics(m_body->font()).lineSpacing();
        const int lines = qMin(int(code.count('\n')) + 1, 14);
        m_expandedHeight = lines * lineH + 22;
        m_body->setFixedHeight(m_expandedHeight);

        m_anim = new QPropertyAnimation(m_container, "maximumHeight", this);
        m_anim->setDuration(300);
        m_anim->setEasingCurve(QEasingCurve::OutCubic);
    }

    void toggle()
    {
        m_expanded = !m_expanded;
        m_chevron->setText(m_expanded ? "▾" : "▸");

        m_anim->stop();
        m_anim->setStartValue(m_container->maximumHeight());
        m_anim->setEndValue(m_expanded ? m_expandedHeight : 0);
        m_anim->start();
    }

private:
    ClickRow *m_header;
    QLabel *m_chevron;
    QWidget *m_container;
    QPlainTextEdit *m_body;
    QPropertyAnimation *m_anim;
    int m_expandedHeight = 0;
    bool m_expanded = false;
};

// Пузырь сообщения: всплытие + «живая» печать текста
class ChatBubble : public QFrame
{
public:
    ChatBubble(const QString &author, const QString &text, const QString &time,
               bool isUser, const QString &code, bool typewriter,
               std::function<void()> onGrow, QWidget *parent = nullptr)
        : QFrame(parent)
        , m_text(text)
        , m_code(code)
        , m_onGrow(std::move(onGrow))
    {
        const auto &g = Glass::tokens();

        m_outer = new QHBoxLayout(this);
        m_outer->setContentsMargins(0, 0, 0, 0);
        m_outer->setSpacing(10);

        auto *avatar = new AgentAvatar(this);
        avatar->setFixedSize(30, 30);
        avatar->setAgentName(author);

        auto *bubble = new QFrame(this);
        bubble->setObjectName("bubble");
        bubble->setMaximumWidth(460);

        // как в iMessage: свои сообщения — однотонный акцент, чужие — стекло; нижний угол у «хвостика» подрезан
        const QString bg = isUser ? kAccent : Glass::css(g.tintStrong);
        const QString border = isUser ? QString("transparent") : Glass::css(g.stroke);
        bubble->setStyleSheet(QString(
                                  "QFrame#bubble {"
                                  "   background: %1;"
                                  "   border: 1px solid %2;"
                                  "   border-radius: 20px;"
                                  "   %3"
                                  "}"
                                  ).arg(bg, border,
                                       isUser ? "border-bottom-right-radius: 6px;"
                                              : "border-bottom-left-radius: 6px;"));

        m_bubbleLayout = new QVBoxLayout(bubble);
        m_bubbleLayout->setContentsMargins(15, 10, 15, 11);
        m_bubbleLayout->setSpacing(4);

        auto *headerRow = new QHBoxLayout();
        headerRow->setSpacing(10);
        auto *authorLabel = new QLabel(author, bubble);
        authorLabel->setStyleSheet(QString("font-size: 11px; font-weight: 700; color: %1; border:none; background:transparent;")
                                       .arg(isUser ? "rgba(255,255,255,0.9)" : kAccent));
        auto *timeLabel = new QLabel(time, bubble);
        timeLabel->setStyleSheet(QString("font-size: 10px; color: %1; border:none; background:transparent;")
                                     .arg(isUser ? "rgba(255,255,255,0.65)" : kTextMuted));
        headerRow->addWidget(authorLabel);
        headerRow->addStretch();
        headerRow->addWidget(timeLabel);
        m_bubbleLayout->addLayout(headerRow);

        if (!text.trimmed().isEmpty()) {
            m_label = new QLabel(bubble);
            m_label->setTextFormat(Qt::RichText);
            m_label->setWordWrap(true);
            m_label->setTextInteractionFlags(Qt::TextSelectableByMouse);
            QFont f = m_label->font();
            f.setPixelSize(14);
            m_label->setFont(f);
            m_label->setStyleSheet(QString("color: %1; border:none; background:transparent;")
                                       .arg(isUser ? "#ffffff" : kTextMain));

            // фиксируем итоговую ширину заранее, чтобы пузырь не «дёргался» во время печати
            const QFontMetrics fm(f);
            int w = 0;
            for (const QString &line : text.split('\n'))
                w = qMax(w, fm.horizontalAdvance(line));
            m_label->setMinimumWidth(qMin(w + 12, 420));

            m_bubbleLayout->addWidget(m_label);
        }

        if (isUser) {
            m_outer->addStretch(1);
            m_outer->addWidget(bubble);
            m_outer->addWidget(avatar, 0, Qt::AlignTop);
        } else {
            m_outer->addWidget(avatar, 0, Qt::AlignTop);
            m_outer->addWidget(bubble);
            m_outer->addStretch(1);
        }

        if (m_label && typewriter) {
            m_label->setText(renderRich(QString(), true));
            startTyping();
        } else {
            if (m_label)
                m_label->setText(renderRich(m_text, false));
            addCode();
        }
    }

    void playEntrance()
    {
        auto *effect = new QGraphicsOpacityEffect(this);
        effect->setOpacity(0.0);
        setGraphicsEffect(effect);

        auto *anim = new QVariantAnimation(this);
        anim->setDuration(420);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setEasingCurve(QEasingCurve::OutCubic);

        connect(anim, &QVariantAnimation::valueChanged, this, [this, effect](const QVariant &v) {
            const qreal t = v.toReal();
            effect->setOpacity(t);
            m_outer->setContentsMargins(0, int((1.0 - t) * 24), 0, 0);
        });

        QPointer<ChatBubble> self(this);
        connect(anim, &QVariantAnimation::finished, this, [self]() {
            if (!self) return;
            self->setGraphicsEffect(nullptr);
            self->m_outer->setContentsMargins(0, 0, 0, 0);
        });

        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

private:
    void startTyping()
    {
        m_pos = 0;
        m_timer = new QTimer(this);
        m_timer->setInterval(18);
        connect(m_timer, &QTimer::timeout, this, [this]() { advance(); });
        m_timer->start();
    }

    void advance()
    {
        const int n = m_text.size();
        const int step = qMax(1, n / 150) + int(QRandomGenerator::global()->bounded(2));
        m_pos = qMin(n, m_pos + step);
        if (m_pos < n && m_pos > 0 && m_text.at(m_pos - 1).isHighSurrogate())
            ++m_pos;

        m_label->setText(renderRich(m_text.left(m_pos), m_pos < n));
        if (m_onGrow) m_onGrow();

        if (m_pos >= n) {
            m_timer->stop();
            addCode();
            if (m_onGrow) m_onGrow();
            return;
        }

        // небольшие «вдохи» на знаках препинания
        const QChar last = m_text.at(m_pos - 1);
        m_timer->setInterval((last == '.' || last == '!' || last == '?' || last == '\n') ? 150
                             : (last == ',' || last == ':' || last == ';') ? 70 : 18);
    }

    void addCode()
    {
        if (m_codeAdded || m_code.trimmed().isEmpty()) return;
        m_codeAdded = true;
        m_bubbleLayout->addWidget(new CodeBlockWidget(m_code, this->findChild<QFrame *>("bubble")));
    }

    QString m_text;
    QString m_code;
    std::function<void()> m_onGrow;
    QHBoxLayout *m_outer = nullptr;
    QVBoxLayout *m_bubbleLayout = nullptr;
    QLabel *m_label = nullptr;
    QTimer *m_timer = nullptr;
    int m_pos = 0;
    bool m_codeAdded = false;
};

// Три прыгающие точки
class TypingDots : public QWidget
{
public:
    explicit TypingDots(QWidget *parent = nullptr) : QWidget(parent)
    {
        setFixedSize(68, 38);
        m_anim = new QVariantAnimation(this);
        m_anim->setDuration(1200);
        m_anim->setStartValue(0.0);
        m_anim->setEndValue(1.0);
        m_anim->setLoopCount(-1);
        connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            m_t = v.toReal();
            update();
        });
    }

protected:
    void showEvent(QShowEvent *e) override { QWidget::showEvent(e); m_anim->start(); }
    void hideEvent(QHideEvent *e) override { QWidget::hideEvent(e); m_anim->stop(); }

    void paintEvent(QPaintEvent *) override
    {
        const auto &g = Glass::tokens();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        p.setPen(QPen(g.stroke, 1.0));
        p.setBrush(g.tintStrong);
        p.drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);

        for (int i = 0; i < 3; ++i) {
            const qreal phase = std::fmod(m_t - i * 0.16 + 1.0, 1.0);
            const qreal bounce = qMax(0.0, std::sin(phase * 2.0 * M_PI));
            QColor c(kTextMain);
            c.setAlpha(int(110 + 145 * bounce));
            p.setPen(Qt::NoPen);
            p.setBrush(c);
            const qreal cx = width() / 2.0 + (i - 1) * 14.0;
            const qreal cy = height() / 2.0 - bounce * 5.0;
            p.drawEllipse(QPointF(cx, cy), 3.6, 3.6);
        }
    }

private:
    QVariantAnimation *m_anim = nullptr;
    qreal m_t = 0.0;
};

class TypingRow : public QWidget
{
public:
    explicit TypingRow(QWidget *parent = nullptr) : QWidget(parent)
    {
        auto *lay = new QHBoxLayout(this);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(10);
        m_avatar = new AgentAvatar(this);
        m_avatar->setFixedSize(30, 30);
        lay->addWidget(m_avatar, 0, Qt::AlignTop);
        lay->addWidget(new TypingDots(this));
        lay->addStretch(1);
        setVisible(false);
    }

    void setAgentName(const QString &name) { m_avatar->setAgentName(name); }

    void setActive(bool on)
    {
        if (on == isVisible()) return;
        if (!on) { setVisible(false); setGraphicsEffect(nullptr); return; }

        auto *effect = new QGraphicsOpacityEffect(this);
        effect->setOpacity(0.0);
        setGraphicsEffect(effect);
        setVisible(true);

        auto *a = new QPropertyAnimation(effect, "opacity", this);
        a->setDuration(260);
        a->setStartValue(0.0);
        a->setEndValue(1.0);
        a->setEasingCurve(QEasingCurve::OutCubic);
        QPointer<TypingRow> self(this);
        connect(a, &QPropertyAnimation::finished, this, [self]() {
            if (self) self->setGraphicsEffect(nullptr);
        });
        a->start(QAbstractAnimation::DeleteWhenStopped);
    }

private:
    AgentAvatar *m_avatar = nullptr;
};

// Круглая плоская кнопка отправки
class SendButton : public QPushButton
{
public:
    explicit SendButton(QWidget *parent = nullptr) : QPushButton(parent)
    {
        setFixedSize(44, 44);
        setCursor(Qt::PointingHandCursor);
        setToolTip("Отправить");
        m_anim = new QVariantAnimation(this);
        m_anim->setDuration(220);
        m_anim->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
            m_hover = v.toReal();
            update();
        });
    }

    void setReady(bool r)
    {
        if (m_ready == r) return;
        m_ready = r;
        update();
    }

protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent *e) override
#else
    void enterEvent(QEvent *e) override
#endif
    {
        animateHover(1.0);
        QPushButton::enterEvent(e);
    }
    void leaveEvent(QEvent *e) override { animateHover(0.0); QPushButton::leaveEvent(e); }
    void mousePressEvent(QMouseEvent *e) override { m_pressed = true; update(); QPushButton::mousePressEvent(e); }
    void mouseReleaseEvent(QMouseEvent *e) override { m_pressed = false; update(); QPushButton::mouseReleaseEvent(e); }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.translate(rect().center());
        const qreal s = 1.0 + 0.04 * m_hover - (m_pressed ? 0.08 : 0.0);
        p.scale(s, s);

        const qreal R = 18.0;
        p.setPen(Qt::NoPen);
        if (m_ready) {
            QLinearGradient g(0, -R, 0, R);
            g.setColorAt(0, QColor(kAccent).lighter(110));
            g.setColorAt(1, QColor(kAccent));
            p.setBrush(g);
        } else {
            p.setBrush(Glass::tokens().tintStrong);
        }
        p.drawEllipse(QPointF(0, 0), R, R);

        QPen arrow(m_ready ? QColor(Qt::white) : QColor(kTextSubtle), 2.4);
        arrow.setCapStyle(Qt::RoundCap);
        arrow.setJoinStyle(Qt::RoundJoin);
        p.setPen(arrow);
        p.setBrush(Qt::NoBrush);
        p.drawLine(QPointF(0, 7), QPointF(0, -7));
        p.drawLine(QPointF(-6, -1), QPointF(0, -7));
        p.drawLine(QPointF(6, -1), QPointF(0, -7));
    }

private:
    void animateHover(qreal target)
    {
        m_anim->stop();
        m_anim->setStartValue(m_hover);
        m_anim->setEndValue(target);
        m_anim->start();
    }

    QVariantAnimation *m_anim = nullptr;
    qreal m_hover = 0.0;
    bool m_pressed = false;
    bool m_ready = false;
};
