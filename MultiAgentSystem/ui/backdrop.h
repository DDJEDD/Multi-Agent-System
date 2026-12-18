#pragma once
#include <QWidget>
#include <QString>
#include <QPixmap>
#include <QImage>
#include <QSize>
#include <QElapsedTimer>

class QTimer;
class QMovie;
class QPainter;
class QPaintEvent;

// ---------------------------------------------------------------------------
// Фон окна: живые цветные «блики», которые просвечивают сквозь стекло
// ---------------------------------------------------------------------------
class AnimatedBackdrop : public QWidget
{
    Q_OBJECT
public:
    explicit AnimatedBackdrop(QWidget *parent = nullptr);
    int contentMargin() const { return m_margin; }

    // Маленький (а значит размытый) кадр фона — его «берут» стеклянные панели
    const QImage &lowRes();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void paintContent(QPainter &painter);
    void paintBlobs(QPainter &painter);
    void paintAurora(QPainter &painter);
    void paintParticles(QPainter &painter);
    void paintStarfall(QPainter &painter);

    QString m_mode;
    QTimer *m_timer = nullptr;
    QMovie *m_movie = nullptr;
    QPixmap m_staticImage;
    qreal m_phase = 0.0;
    int m_margin = 0;

    QImage m_low;
    QSize m_lowForSize;
    QElapsedTimer m_lowClock;
};

// ---------------------------------------------------------------------------
// Стеклянная панель (имя сохранено ради совместимости). Рисует Liquid Glass:
// размытый фон, тинт, блик, кромку, тень, + опциональное акцентное свечение.
// ---------------------------------------------------------------------------
class NetworkBackdrop : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal glow READ glow WRITE setGlow)
public:
    enum class Surface { Panel, Card, Window, Pill };
    explicit NetworkBackdrop(Surface surface, QWidget *parent = nullptr);

    qreal glow() const { return m_glow; }
    void setGlow(qreal g) { m_glow = g; update(); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void paintStarfall(QPainter &painter);
    void paintNodes(QPainter &painter);

    Surface m_surface;
    QString m_mode;
    bool m_enabled = false;
    QTimer *m_timer = nullptr;
    qreal m_phase = 0.0;
    qreal m_glow = 0.0;
};
