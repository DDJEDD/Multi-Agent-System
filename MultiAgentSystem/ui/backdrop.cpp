#include "backdrop.h"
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

qreal sharedBackdropPhase()
{
    static QElapsedTimer clock;
    if (!clock.isValid())
        clock.start();
    return clock.elapsed() * 0.00035;
}

constexpr int kBackdropMargin = 6;

} // namespace

AnimatedBackdrop::AnimatedBackdrop(QWidget *parent)
    : QWidget(parent)
{
    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    m_mode = settings.value("backdrop_mode", "gradient").toString();
    m_margin = kBackdropMargin;

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_phase = sharedBackdropPhase();
        update();
    });

    if (m_mode == "image") {
        const QString path = settings.value("backdrop_image_path").toString();
        m_movie = new QMovie(path, QByteArray(), this);
        if (m_movie->isValid() && m_movie->frameCount() != 1) {
            connect(m_movie, &QMovie::frameChanged, this, [this]() { update(); });
            m_movie->start();
        } else {
            delete m_movie;
            m_movie = nullptr;
            m_staticImage = QPixmap(path);
        }
    } else {
        static const QStringList animatedModes = {"gradient", "aurora", "particles", "starfall"};
        if (animatedModes.contains(m_mode) && settings.value("backdrop_animation", true).toBool())
            m_timer->start(50);
    }
}

void AnimatedBackdrop::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    paintContent(painter);
}

void AnimatedBackdrop::paintContent(QPainter &painter)
{
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(kBgWindow));

    if (m_mode == "image") {
        const QPixmap frame = m_movie ? m_movie->currentPixmap() : m_staticImage;
        if (!frame.isNull()) {
            const QPixmap scaled = frame.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            const QPoint offset((width() - scaled.width()) / 2, (height() - scaled.height()) / 2);
            painter.drawPixmap(offset, scaled);
        }
        return;
    }

    if (m_mode == "aurora")    { paintAurora(painter);    return; }
    if (m_mode == "particles") { paintParticles(painter); return; }
    if (m_mode == "starfall")  { paintStarfall(painter);  return; }
    if (m_mode == "none")      return;

    paintBlobs(painter);
}

const QImage &AnimatedBackdrop::lowRes()
{
    const bool animated = (m_timer && m_timer->isActive()) || m_movie;
    const bool stale = m_low.isNull() || m_lowForSize != size()
                       || (animated && (!m_lowClock.isValid() || m_lowClock.elapsed() > 90));
    if (stale) {
        constexpr int kDiv = 6;                    // чем больше, тем сильнее размытие
        const int w = qMax(1, width());
        const int h = qMax(1, height());
        m_low = QImage(qMax(1, w / kDiv), qMax(1, h / kDiv), QImage::Format_ARGB32_Premultiplied);
        QPainter p(&m_low);
        p.scale(qreal(m_low.width()) / w, qreal(m_low.height()) / h);
        paintContent(p);
        m_lowForSize = size();
        m_lowClock.restart();
    }
    return m_low;
}

void AnimatedBackdrop::paintBlobs(QPainter &painter)
{
    struct Blob { qreal ax, ay, freqX, freqY, phaseX, phaseY, radius; QString color; };
    const qreal w = width();
    const qreal h = height();
    const qreal span = qMax(w, h);
    const float alpha = Glass::tokens().dark ? 0.62f : 0.50f;

    const QList<Blob> blobs = {
                               { w * 0.25, h * 0.25, 0.55, 0.42, 0.0, 1.4, span * 0.32, kAccent },
                               { w * 0.80, h * 0.60, 0.40, 0.60, 2.1, 0.4, span * 0.30, kAccent2 },
                               { w * 0.50, h * 0.90, 0.48, 0.35, 4.0, 2.6, span * 0.26, kAccentGreen },
                               { w * 0.90, h * 0.12, 0.33, 0.52, 1.1, 3.3, span * 0.22, kAccent2 },
                               };

    for (const auto &blob : blobs) {
        const qreal cx = blob.ax + std::sin(m_phase * blob.freqX + blob.phaseX) * w * 0.16;
        const qreal cy = blob.ay + std::cos(m_phase * blob.freqY + blob.phaseY) * h * 0.16;

        QRadialGradient gradient(cx, cy, blob.radius);
        QColor inner(blob.color); inner.setAlphaF(alpha);
        QColor mid(blob.color);   mid.setAlphaF(alpha * 0.45f);
        QColor edge(blob.color);  edge.setAlphaF(0.0f);
        gradient.setColorAt(0.0, inner);
        gradient.setColorAt(0.5, mid);
        gradient.setColorAt(1.0, edge);

        painter.setPen(Qt::NoPen);
        painter.setBrush(gradient);
        painter.drawEllipse(QPointF(cx, cy), blob.radius, blob.radius);
    }
}

void AnimatedBackdrop::paintAurora(QPainter &painter)
{
    const float alpha = Glass::tokens().dark ? 0.55f : 0.45f;
    for (int band = 0; band < 2; ++band) {
        const qreal angle = m_phase * 14.0 + band * 70.0;
        const qreal rad = angle * M_PI / 180.0;
        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0;
        const qreal len = qMax(width(), height());

        QLinearGradient gradient(cx - std::cos(rad) * len, cy - std::sin(rad) * len,
                                 cx + std::cos(rad) * len, cy + std::sin(rad) * len);

        const QString c1 = band == 0 ? kAccent : kAccent2;
        const QString c2 = band == 0 ? kAccent2 : kAccentGreen;
        QColor edge1(c1); edge1.setAlphaF(0.0f);
        QColor mid1(c1);  mid1.setAlphaF(alpha);
        QColor mid2(c2);  mid2.setAlphaF(alpha);
        QColor edge2(c2); edge2.setAlphaF(0.0f);

        gradient.setColorAt(0.0, edge1);
        gradient.setColorAt(0.35, mid1);
        gradient.setColorAt(0.65, mid2);
        gradient.setColorAt(1.0, edge2);

        painter.fillRect(rect(), gradient);
    }
}

void AnimatedBackdrop::paintParticles(QPainter &painter)
{
    struct Spot { qreal nx, ny, phase, speed; };
    static const QList<Spot> spots = {
                                      {0.02, 0.08, 0.0, 1.0}, {0.97, 0.15, 1.3, 0.8}, {0.06, 0.90, 2.6, 1.2},
                                      {0.94, 0.85, 0.7, 0.9}, {0.35, 0.03, 2.1, 1.1}, {0.65, 0.97, 3.4, 0.7},
                                      {0.03, 0.45, 1.8, 1.0}, {0.97, 0.55, 4.0, 0.8}, {0.20, 0.04, 2.9, 1.3},
                                      {0.80, 0.96, 0.3, 0.9}, {0.50, 0.50, 1.0, 0.6}, {0.25, 0.65, 3.0, 0.9},
                                      {0.72, 0.30, 0.5, 1.1},
                                      };

    const QStringList palette = {kAccent, kAccent2, kAccentGreen};
    const qreal w = width();
    const qreal h = height();

    painter.setPen(Qt::NoPen);
    int i = 0;
    for (const auto &spot : spots) {
        const qreal twinkle = 0.5 + 0.5 * std::sin(m_phase * spot.speed + spot.phase);
        const qreal radius = (Glass::tokens().dark ? 70.0 : 80.0) + twinkle * 60.0;

        QColor color(palette.at(i % palette.size()));
        QRadialGradient g(QPointF(spot.nx * w, spot.ny * h), radius);
        color.setAlphaF(0.20f + twinkle * 0.30f);
        g.setColorAt(0.0, color);
        color.setAlphaF(0.0f);
        g.setColorAt(1.0, color);
        painter.setBrush(g);
        painter.drawEllipse(QPointF(spot.nx * w, spot.ny * h), radius, radius);
        ++i;
    }
}

void AnimatedBackdrop::paintStarfall(QPainter &painter)
{
    struct Meteor { qreal startX, startY, angle, trailLen, speed, offset; QString color; };
    static const QList<Meteor> meteors = {
                                          {0.10, -0.05, 32.0, 0.20, 0.55, 0.00, kAccent},
                                          {0.42, -0.08, 28.0, 0.16, 0.42, 0.40, kAccent2},
                                          {0.68, -0.04, 36.0, 0.22, 0.65, 0.70, kAccent},
                                          {0.25, -0.10, 30.0, 0.14, 0.38, 0.20, kAccentGreen},
                                          {0.85, -0.06, 34.0, 0.24, 0.50, 0.85, kAccent2},
                                          };

    const qreal w = width();
    const qreal h = height();
    const qreal diag = std::sqrt(w * w + h * h);

    for (const auto &m : meteors) {
        const qreal cycle = std::fmod(m_phase * m.speed + m.offset, 1.0);
        if (cycle > 0.55) continue;

        const qreal rad = m.angle * M_PI / 180.0;
        const qreal travel = (cycle / 0.55) * diag * 1.25;
        const QPointF head(m.startX * w + std::cos(rad) * travel, m.startY * h + std::sin(rad) * travel);
        const QPointF tail(head.x() - std::cos(rad) * diag * m.trailLen, head.y() - std::sin(rad) * diag * m.trailLen);

        const qreal fadeIn = qMin(1.0, cycle / 0.08);
        const qreal fadeOut = qMin(1.0, (0.55 - cycle) / 0.15);
        const qreal alpha = qMin(fadeIn, fadeOut);
        if (alpha <= 0.02) continue;

        QColor headColor(m.color); headColor.setAlphaF(float(0.9 * alpha));
        QColor tailColor(m.color); tailColor.setAlphaF(0.0f);

        QLinearGradient trailGradient(head, tail);
        trailGradient.setColorAt(0.0, headColor);
        trailGradient.setColorAt(1.0, tailColor);

        QPen trailPen(QBrush(trailGradient), 2.4);
        trailPen.setCapStyle(Qt::RoundCap);
        painter.setPen(trailPen);
        painter.drawLine(head, tail);

        QColor dotColor(Qt::white); dotColor.setAlphaF(float(0.95 * alpha));
        painter.setPen(Qt::NoPen);
        painter.setBrush(dotColor);
        painter.drawEllipse(head, 2.4, 2.4);
    }
}


NetworkBackdrop::NetworkBackdrop(Surface surface, QWidget *parent)
    : QWidget(parent)
    , m_surface(surface)
{
    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    m_mode = settings.value("backdrop_mode", "gradient").toString();
    // сетку узлов убрали: поверх стекла анимируется только «звездопад»
    m_enabled = (m_mode == "starfall") && settings.value("backdrop_animation", true).toBool();

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        m_phase = sharedBackdropPhase();
        update();
    });
    if (m_enabled)
        m_timer->start(90);
}

void NetworkBackdrop::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    qreal inset = 0, radius = 20, strength = 1.0;
    switch (m_surface) {
    case Surface::Panel:  inset = 7; radius = 34;  strength = 1.0;  break;
    case Surface::Window: inset = 7; radius = 34;  strength = 0.8;  break;
    case Surface::Card:   inset = 0; radius = 26;  strength = 0.55; break;
    case Surface::Pill:   inset = 0; radius = 999; strength = 0.9;  break; // полная капсула
    }

    const QRectF r = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
    if (r.width() < 8 || r.height() < 8)      // схлопнутая панель кода
        return;

    AnimatedBackdrop *bd = nullptr;
    for (QWidget *w = parentWidget(); w && !bd; w = w->parentWidget())
        bd = qobject_cast<AnimatedBackdrop *>(w);

    if (bd && bd->width() > 0 && bd->height() > 0) {
        const QImage &low = bd->lowRes();
        const QPoint o = mapTo(bd, QPoint(0, 0));
        const qreal sx = qreal(low.width())  / bd->width();
        const qreal sy = qreal(low.height()) / bd->height();
        const QRectF src((o.x() + r.x()) * sx, (o.y() + r.y()) * sy, r.width() * sx, r.height() * sy);
        Glass::paint(painter, r, radius, strength, low, src);
    } else {
        Glass::paint(painter, r, radius, strength, QImage(), QRectF());
    }

    if (m_glow > 0.001) {                       // фокус поля ввода: тонкое кольцо, без «неона»
        painter.setBrush(Qt::NoBrush);
        QColor halo(kAccent);
        halo.setAlphaF(float(0.14 * m_glow));
        painter.setPen(QPen(halo, 5.0));
        painter.drawPath(Glass::shape(r.adjusted(1, 1, -1, -1), radius));
        QColor ring(kAccent);
        ring.setAlphaF(float(0.60 * m_glow));
        painter.setPen(QPen(ring, 1.4));
        painter.drawPath(Glass::shape(r.adjusted(0.8, 0.8, -0.8, -0.8), radius));
    }

    if (!m_enabled || m_mode != "starfall") return;

    painter.setClipPath(Glass::shape(r, radius));
    paintStarfall(painter);
}

void NetworkBackdrop::paintStarfall(QPainter &painter)
{
    struct Meteor { qreal startX, startY, angle, trailLen, speed, offset; QString color; };
    static const QList<Meteor> meteors = {
                                          {0.05, -0.06, 32.0, 0.22, 0.50, 0.00, kAccent},
                                          {0.30, -0.10, 28.0, 0.18, 0.40, 0.35, kAccent2},
                                          {0.55, -0.05, 34.0, 0.24, 0.58, 0.65, kAccent},
                                          {0.78, -0.08, 30.0, 0.16, 0.36, 0.15, kAccentGreen},
                                          {0.92, -0.06, 36.0, 0.20, 0.46, 0.85, kAccent2},
                                          {0.18, -0.12, 26.0, 0.14, 0.32, 0.55, kAccent},
                                          };

    const qreal w = width();
    const qreal h = height();
    const qreal diag = std::sqrt(w * w + h * h);

    for (const auto &m : meteors) {
        const qreal cycle = std::fmod(m_phase * m.speed + m.offset, 1.0);
        if (cycle > 0.55) continue;

        const qreal rad = m.angle * M_PI / 180.0;
        const qreal travel = (cycle / 0.55) * diag * 1.25;
        const QPointF head(m.startX * w + std::cos(rad) * travel, m.startY * h + std::sin(rad) * travel);
        const QPointF tail(head.x() - std::cos(rad) * diag * m.trailLen, head.y() - std::sin(rad) * diag * m.trailLen);

        const qreal fadeIn = qMin(1.0, cycle / 0.08);
        const qreal fadeOut = qMin(1.0, (0.55 - cycle) / 0.15);
        const qreal alpha = qMin(fadeIn, fadeOut);
        if (alpha <= 0.02) continue;

        QColor headColor(m.color); headColor.setAlphaF(float(0.75 * alpha));
        QColor tailColor(m.color); tailColor.setAlphaF(0.0f);

        QLinearGradient trailGradient(head, tail);
        trailGradient.setColorAt(0.0, headColor);
        trailGradient.setColorAt(1.0, tailColor);

        QPen trailPen(QBrush(trailGradient), 1.4);
        trailPen.setCapStyle(Qt::RoundCap);
        painter.setPen(trailPen);
        painter.drawLine(head, tail);

        QColor dotColor(Qt::white); dotColor.setAlphaF(float(0.85 * alpha));
        painter.setPen(Qt::NoPen);
        painter.setBrush(dotColor);
        painter.drawEllipse(head, 1.5, 1.5);
    }
}

// Сетка узлов больше не используется в интерфейсе; метод оставлен, чтобы не менять заголовок.
void NetworkBackdrop::paintNodes(QPainter &painter)
{
    Q_UNUSED(painter);
}
