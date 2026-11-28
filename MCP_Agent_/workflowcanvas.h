#pragma once

#include <QWidget>
#include <QColor>
#include <QHash>
#include <QList>
#include <QPair>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>

class QLabel;
class QFrame;
class QPropertyAnimation;
class QMouseEvent;
class QWheelEvent;
class QShowEvent;
class QResizeEvent;
class QPaintEvent;
class QEvent;

struct WorkflowPalette {
    QColor text;
    QColor textSubtle;
    QColor textMuted;
    QColor accent;
    QColor accent2;
    QColor success;
    QColor danger;
};

// Стеклянный сегментный переключатель: активный сегмент — акцентная капсула.
class GlassSegmentedControl : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal knobPos READ knobPos WRITE setKnobPos)
public:
    GlassSegmentedControl(const QStringList &labels, const WorkflowPalette &palette, QWidget *parent = nullptr);

    int currentIndex() const { return m_index; }
    void setCurrentIndex(int index, bool animate = false);

    qreal knobPos() const { return m_knob; }
    void setKnobPos(qreal pos);

signals:
    void currentChanged(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    QPointF eventPos(QMouseEvent *event) const;

    QStringList m_labels;
    WorkflowPalette m_palette;
    int m_index = 0;
    qreal m_knob = 0.0;
    QPropertyAnimation *m_anim = nullptr;
};

// Холст схемы рантайма: узлы, порты и кривые, как в n8n, на стекле проекта.
class WorkflowCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit WorkflowCanvas(const WorkflowPalette &palette, QWidget *parent = nullptr);

    void setContext(const QString &mainAgent,
                    const QList<QPair<QString, QString>> &subagents,
                    const QStringList &plugins);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Node {
        QString id;
        QString title;
        QString subtitle;
        QString detail;
        QString kind;
        QPointF pos;
        bool hasIn = true;
        bool hasOut = true;
    };

    QPointF eventPos(QMouseEvent *event) const;
    QPointF viewToScene(const QPointF &view) const;
    QRectF nodeRect(const Node &node) const;
    QPointF inPort(const Node &node) const;
    QPointF outPort(const Node &node) const;
    QString nodeAt(const QPointF &scene) const;
    const Node *findNode(const QString &id) const;
    QColor kindColor(const QString &kind) const;
    void rebuildGraph();
    void fitGraph();
    void ensureFit();
    void placeOverlays();
    void syncInspector();
    void setZoomAround(qreal zoom, const QPointF &viewAnchor);

    WorkflowPalette m_palette;
    QString m_mainAgent = QStringLiteral("Главный агент");
    QList<QPair<QString, QString>> m_subagents;
    QStringList m_plugins;

    QVector<Node> m_nodes;
    QVector<QPair<QString, QString>> m_edges;
    QHash<QString, QPointF> m_moved;

    QPointF m_pan{24, 20};
    qreal m_zoom = 1.0;
    bool m_didFit = false;
    bool m_userMovedView = false;
    bool m_panning = false;
    QString m_dragId;
    QPointF m_pressView;
    QPointF m_pressPan;
    QPointF m_dragGrab;

    QString m_selected;
    QString m_hover;

    QLabel *m_hint = nullptr;
    QLabel *m_zoomLabel = nullptr;
    QFrame *m_inspector = nullptr;
    QLabel *m_inspectorTitle = nullptr;
    QLabel *m_inspectorBody = nullptr;
};
