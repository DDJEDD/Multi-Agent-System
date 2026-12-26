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
#include <functional>

class QLabel;
class QFrame;
class QLineEdit;
class QPropertyAnimation;
class QVBoxLayout;
class QScrollArea;
class QMouseEvent;
class QWheelEvent;
class QShowEvent;
class QResizeEvent;
class QPaintEvent;
class QDragEnterEvent;
class QDragMoveEvent;
class QDragLeaveEvent;
class QDropEvent;
class QKeyEvent;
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

struct FunnelNode {
    QString id;
    QString type;
    QString title;
    QString kind;
    QPointF pos;
    bool hasIn = true;
    bool hasOut = true;
    QHash<QString, QString> config;
};

struct FunnelEdge {
    QString id;
    QString from;
    QString to;
    QString label;
};

struct Funnel {
    QString id;
    QString name;
    QString mode = QStringLiteral("both");
    QVector<FunnelNode> nodes;
    QVector<FunnelEdge> edges;
};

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

class FunnelCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit FunnelCanvas(const WorkflowPalette &palette, QWidget *parent = nullptr);

    void setFunnel(const Funnel &funnel);
    Funnel funnel() const { return m_funnel; }
    void setName(const QString &name);
    void setMode(const QString &mode);
    void setCatalog(const QStringList &agents, const QStringList &plugins);
    void setEnsureFunnel(const std::function<void()> &ensure);

signals:
    void contentEdited();
    void structureEdited();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    enum class Drag { None, Pan, Move, Wire };

    QPointF eventPos(QMouseEvent *event) const;
    QPointF viewToScene(const QPointF &view) const;
    QPointF sceneToView(const QPointF &scene) const;
    QRectF nodeRect(const FunnelNode &node) const;
    QPointF inPort(const FunnelNode &node) const;
    QPointF outPort(const FunnelNode &node) const;
    QString nodeAt(const QPointF &scene) const;
    QString portAt(const QPointF &view, bool *isOut) const;
    QString edgeAt(const QPointF &scene) const;
    FunnelNode *findNode(const QString &id);
    const FunnelNode *findNode(const QString &id) const;
    QPainterPath edgePath(const QPointF &from, const QPointF &to) const;
    QColor kindColor(const QString &kind) const;
    QString preview(const FunnelNode &node) const;
    void addNode(const QString &type, const QPointF &scenePos, const QHash<QString, QString> &preset);
    void removeSelected();
    void fitGraph();
    void placeOverlays();
    void rebuildInspector();
    int measuredInspectorHeight() const;
    void setZoomAround(qreal zoom, const QPointF &viewAnchor);

    WorkflowPalette m_palette;
    Funnel m_funnel;
    QStringList m_agents;
    QStringList m_plugins;
    std::function<void()> m_ensure;

    QPointF m_pan{24, 24};
    qreal m_zoom = 1.0;
    bool m_autoFit = true;
    int m_inspectorTries = 0;
    Drag m_drag = Drag::None;
    bool m_dropActive = false;
    QString m_dragId;
    QString m_wireFrom;
    QPointF m_wireTo;
    QPointF m_pressView;
    QPointF m_pressPan;
    QPointF m_dragGrab;
    QString m_selectedNode;
    QString m_selectedEdge;
    QString m_hover;

    QLabel *m_hint = nullptr;
    QLabel *m_zoomLabel = nullptr;
    QFrame *m_inspector = nullptr;
    QVBoxLayout *m_inspectorLayout = nullptr;
};

class WorkflowCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit WorkflowCanvas(const WorkflowPalette &palette, QWidget *parent = nullptr);

    void setContext(const QString &mainAgent,
                    const QList<QPair<QString, QString>> &subagents,
                    const QStringList &plugins);

private:
    void loadFunnels();
    void seedFunnel();
    void openFunnel(const QString &id, bool fit = true);
    void createFunnel();
    void deleteFunnel(const QString &id);
    void pullCanvas();
    void saveFunnel(const Funnel &funnel) const;
    void saveCurrentId() const;
    void rebuildList();
    void rebuildPalette();
    Funnel *current();
    int modeIndex(const QString &mode) const;
    QString modeForIndex(int index) const;

    WorkflowPalette m_palette;
    QVector<Funnel> m_funnels;
    QString m_currentId;
    QString m_mainAgent;
    QStringList m_agents;
    QStringList m_plugins;
    bool m_guard = false;

    FunnelCanvas *m_canvas = nullptr;
    QVBoxLayout *m_listLayout = nullptr;
    QVBoxLayout *m_paletteLayout = nullptr;
    QScrollArea *m_listScroll = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    GlassSegmentedControl *m_modeSwitch = nullptr;
};
