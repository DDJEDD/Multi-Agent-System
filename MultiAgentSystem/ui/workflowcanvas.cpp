#include "workflowcanvas.h"
#include "liquidglass.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyleFactory>
#include <QShowEvent>
#include <QTimer>
#include <QUuid>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {

constexpr qreal kNodeW = 184.0;
constexpr qreal kNodeH = 70.0;
const char *kTypeMime = "application/x-funnel-type";
const char *kPresetMime = "application/x-funnel-preset";

struct FieldSpec {
    QString key;
    QString label;
    QString placeholder;
};

struct TypeSpec {
    QString id;
    QString group;
    QString title;
    QString blurb;
    QString kind;
    bool hasIn;
    bool hasOut;
    QList<FieldSpec> fields;
};

QPointF pointerPos(QMouseEvent *event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position();
#else
    return event->localPos();
#endif
}

QPointF wheelPos(QWheelEvent *event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position();
#else
    return event->posF();
#endif
}

QPointF dragPos(QDropEvent *event)
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position();
#else
    return event->posF();
#endif
}

QColor mixColor(const QColor &a, const QColor &b, qreal t)
{
    t = qBound(0.0, t, 1.0);
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t,
                            a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

qreal wrap(qreal value, qreal step)
{
    const qreal m = std::fmod(value, step);
    return m < 0 ? m + step : m;
}

QColor surfaceColor()
{
    return Glass::tokens().dark ? QColor("#161822") : QColor("#ffffff");
}

QString chipStyle(const WorkflowPalette &pal)
{
    const auto &g = Glass::tokens();
    const QColor bg = g.dark ? QColor(18, 20, 32, 220) : QColor(255, 255, 255, 230);
    return QStringLiteral(
               "QLabel {"
               "  color: %1;"
               "  background-color: %2;"
               "  border: 1px solid %3;"
               "  border-radius: 13px;"
               "  padding: 5px 10px;"
               "  font-size: 11px;"
               "}")
        .arg(pal.textSubtle.name(), Glass::css(bg), Glass::css(g.stroke));
}

QString scrollStyle(const WorkflowPalette &pal)
{
    Q_UNUSED(pal);
    const bool dark = Glass::tokens().dark;
    const QColor handle = dark ? QColor(205, 214, 244, 78) : QColor(60, 64, 88, 90);
    const QColor hover = dark ? QColor(205, 214, 244, 130) : QColor(60, 64, 88, 140);
    return QStringLiteral(
               "QScrollArea { background: transparent; border: none; }"
               "QScrollBar:vertical {"
               "  background: transparent;"
               "  width: 8px;"
               "  margin: 4px 2px;"
               "  border: none;"
               "}"
               "QScrollBar::handle:vertical {"
               "  background: %1;"
               "  border-radius: 4px;"
               "  min-height: 28px;"
               "}"
               "QScrollBar::handle:vertical:hover { background: %2; }"
               "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
               "  height: 0px; background: transparent; border: none;"
               "}"
               "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"
               "QScrollBar:horizontal { height: 0px; background: transparent; border: none; }")
        .arg(Glass::css(handle), Glass::css(hover));
}

QStyle *fusionStyle()
{
    static QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion"));
    return fusion;
}

void applyScroll(QScrollArea *area, const WorkflowPalette &pal)
{
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    area->setStyleSheet(scrollStyle(pal));
    area->viewport()->setAutoFillBackground(false);
    area->viewport()->setStyleSheet(QStringLiteral("background: transparent;"));
    if (QScrollBar *bar = area->horizontalScrollBar()) {
        bar->setFixedHeight(0);
        bar->hide();
    }
    if (QStyle *fusion = fusionStyle()) {
        area->verticalScrollBar()->setStyle(fusion);
        area->horizontalScrollBar()->setStyle(fusion);
    }
}

QFrame *fieldShell(QWidget *inner, const WorkflowPalette &pal)
{
    auto *shell = new QFrame;
    shell->setObjectName(QStringLiteral("fieldShell"));
    shell->setAttribute(Qt::WA_StyledBackground, true);
    shell->setFixedHeight(36);
    shell->setStyleSheet(QStringLiteral(
                             "#fieldShell { background-color: %1; border: 1px solid %2; border-radius: 10px; }"
                             "#fieldShell QLineEdit, #fieldShell QComboBox {"
                             "  background: transparent; background-color: transparent; border: none;"
                             "  color: %3; font-size: 13px; padding: 0px;"
                             "}")
                             .arg(surfaceColor().name(), Glass::css(Glass::tokens().stroke), pal.text.name()));
    auto *layout = new QHBoxLayout(shell);
    layout->setContentsMargins(12, 0, 10, 0);
    inner->setAttribute(Qt::WA_MacShowFocusRect, false);
    if (auto *edit = qobject_cast<QLineEdit *>(inner))
        edit->setFrame(false);
    if (QStyle *fusion = fusionStyle())
        inner->setStyle(fusion);
    layout->addWidget(inner);
    return shell;
}

void polishChip(QLabel *label, const WorkflowPalette &pal)
{
    label->setAttribute(Qt::WA_StyledBackground, true);
    label->setAutoFillBackground(true);
    QPalette chip = label->palette();
    chip.setColor(QPalette::Window, surfaceColor());
    chip.setColor(QPalette::WindowText, pal.textSubtle);
    label->setPalette(chip);
}

const QList<TypeSpec> &typeCatalog()
{
    static const QList<TypeSpec> types = {
        {"message.in", "dialog", "Входящее", "фраза пользователя", "channel", false, true,
         {{"match", "Фраза", "если сообщение содержит"}}},
        {"reply", "dialog", "Ответ", "текст собеседнику", "tool", true, true,
         {{"text", "Текст", "Что ответить"}}},
        {"condition", "dialog", "Условие", "ветка диалога", "guard", true, true,
         {{"rule", "Условие", "если текст содержит"}}},
        {"choice", "dialog", "Выбор", "кнопки или варианты", "tool", true, true,
         {{"options", "Варианты", "да, нет, позже"}}},
        {"delay", "dialog", "Пауза", "подождать перед шагом", "core", true, true,
         {{"ms", "Миллисекунды", "800"}}},
        {"handoff", "dialog", "Агенту", "передать диалог", "sub", true, true,
         {{"agent", "Агент", "Имя агента"}}},
        {"end", "dialog", "Конец", "закрыть диалог", "guard", true, false,
         {{"note", "Заметка", "чем закончилось"}}},
        {"webhook", "service", "Webhook", "вход из сервиса", "channel", false, true,
         {{"path", "Путь", "/hook"}}},
        {"http", "service", "HTTP", "запрос наружу", "model", true, true,
         {{"method", "Метод", "POST"}, {"host", "Хост", "api.example.com"}, {"path", "Путь", "/"}}},
        {"plugin", "service", "Плагин", "функция из каталога", "tool", true, true,
         {{"plugin", "Плагин", "имя"}, {"fn", "Функция", "имя функции"}}},
        {"telegram", "service", "Telegram", "list, history или send", "channel", true, true,
         {{"action", "Действие", "send"}, {"chat", "Чат", "id чата"}}},
        {"command", "service", "Команда", "из allow-list", "guard", true, true,
         {{"program", "Программа", "echo"}}},
        {"ai", "service", "Модель", "запрос к провайдеру", "model", true, true,
         {{"prompt", "Промпт", "Что спросить у модели"}}},
        {"note", "any", "Заметка", "комментарий на схеме", "core", true, true,
         {{"text", "Текст", "Зачем этот шаг"}}},
        };
    return types;
}

const TypeSpec *specFor(const QString &id)
{
    for (const TypeSpec &spec : typeCatalog()) {
        if (spec.id == id)
            return &spec;
    }
    return nullptr;
}

QString funnelsDir()
{
    const QString dir = QString(APP_SRC_DIR) + QStringLiteral("/Funnels");
    QDir().mkpath(dir);
    return dir;
}

QJsonObject hashToJson(const QHash<QString, QString> &hash)
{
    QJsonObject object;
    for (auto it = hash.cbegin(); it != hash.cend(); ++it)
        object.insert(it.key(), it.value());
    return object;
}

QHash<QString, QString> jsonToHash(const QJsonObject &object)
{
    QHash<QString, QString> hash;
    for (auto it = object.begin(); it != object.end(); ++it)
        hash.insert(it.key(), it.value().toString());
    return hash;
}

Funnel funnelFromJson(const QJsonObject &object)
{
    Funnel funnel;
    funnel.id = object.value(QStringLiteral("id")).toString();
    funnel.name = object.value(QStringLiteral("name")).toString();
    funnel.mode = object.value(QStringLiteral("mode")).toString(QStringLiteral("both"));
    for (const QJsonValue &value : object.value(QStringLiteral("nodes")).toArray()) {
        const QJsonObject nodeObject = value.toObject();
        FunnelNode node;
        node.id = nodeObject.value(QStringLiteral("id")).toString();
        node.type = nodeObject.value(QStringLiteral("type")).toString();
        node.title = nodeObject.value(QStringLiteral("title")).toString();
        node.kind = nodeObject.value(QStringLiteral("kind")).toString();
        node.pos = QPointF(nodeObject.value(QStringLiteral("x")).toDouble(),
                           nodeObject.value(QStringLiteral("y")).toDouble());
        node.hasIn = nodeObject.value(QStringLiteral("hasIn")).toBool(true);
        node.hasOut = nodeObject.value(QStringLiteral("hasOut")).toBool(true);
        node.config = jsonToHash(nodeObject.value(QStringLiteral("config")).toObject());
        if (!node.id.isEmpty())
            funnel.nodes.append(node);
    }
    for (const QJsonValue &value : object.value(QStringLiteral("edges")).toArray()) {
        const QJsonObject edgeObject = value.toObject();
        FunnelEdge edge;
        edge.id = edgeObject.value(QStringLiteral("id")).toString();
        edge.from = edgeObject.value(QStringLiteral("from")).toString();
        edge.to = edgeObject.value(QStringLiteral("to")).toString();
        edge.label = edgeObject.value(QStringLiteral("label")).toString();
        if (!edge.id.isEmpty() && !edge.from.isEmpty() && !edge.to.isEmpty())
            funnel.edges.append(edge);
    }
    return funnel;
}

QJsonObject funnelToJson(const Funnel &funnel)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), funnel.id);
    object.insert(QStringLiteral("name"), funnel.name);
    object.insert(QStringLiteral("mode"), funnel.mode);
    QJsonArray nodes;
    for (const FunnelNode &node : funnel.nodes) {
        QJsonObject nodeObject;
        nodeObject.insert(QStringLiteral("id"), node.id);
        nodeObject.insert(QStringLiteral("type"), node.type);
        nodeObject.insert(QStringLiteral("title"), node.title);
        nodeObject.insert(QStringLiteral("kind"), node.kind);
        nodeObject.insert(QStringLiteral("x"), node.pos.x());
        nodeObject.insert(QStringLiteral("y"), node.pos.y());
        nodeObject.insert(QStringLiteral("hasIn"), node.hasIn);
        nodeObject.insert(QStringLiteral("hasOut"), node.hasOut);
        nodeObject.insert(QStringLiteral("config"), hashToJson(node.config));
        nodes.append(nodeObject);
    }
    QJsonArray edges;
    for (const FunnelEdge &edge : funnel.edges) {
        QJsonObject edgeObject;
        edgeObject.insert(QStringLiteral("id"), edge.id);
        edgeObject.insert(QStringLiteral("from"), edge.from);
        edgeObject.insert(QStringLiteral("to"), edge.to);
        edgeObject.insert(QStringLiteral("label"), edge.label);
        edges.append(edgeObject);
    }
    object.insert(QStringLiteral("nodes"), nodes);
    object.insert(QStringLiteral("edges"), edges);
    return object;
}

class PaletteChip : public QFrame
{
public:
    PaletteChip(const TypeSpec &spec, const QJsonObject &preset, const QString &title,
                const WorkflowPalette &palette, QWidget *parent)
        : QFrame(parent)
        , m_type(spec.id)
        , m_preset(preset)
        , m_palette(palette)
        , m_title(title)
        , m_sub(spec.blurb)
        , m_kind(spec.kind)
    {
        setFixedHeight(52);
        setCursor(Qt::OpenHandCursor);
        setToolTip(QStringLiteral("Перетащите на схему"));
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton)
            m_press = pointerPos(event).toPoint();
        QFrame::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!(event->buttons() & Qt::LeftButton))
            return;
        if ((pointerPos(event).toPoint() - m_press).manhattanLength() < QApplication::startDragDistance())
            return;
        auto *mime = new QMimeData;
        mime->setData(kTypeMime, m_type.toUtf8());
        mime->setData(kPresetMime, QJsonDocument(m_preset).toJson(QJsonDocument::Compact));
        auto *drag = new QDrag(this);
        drag->setMimeData(mime);
        drag->setPixmap(grab());
        drag->exec(Qt::CopyAction);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QRectF rect = QRectF(this->rect()).adjusted(1, 1, -1, -1);
        const QPainterPath shape = Glass::shape(rect, 14);
        const bool dark = Glass::tokens().dark;
        painter.fillPath(shape, dark ? QColor(16, 18, 28, 220) : QColor(255, 255, 255, 230));
        painter.setClipPath(shape);
        QColor bar = m_palette.accent;
        if (m_kind == QLatin1String("model"))
            bar = m_palette.success;
        else if (m_kind == QLatin1String("guard"))
            bar = m_palette.danger;
        else if (m_kind == QLatin1String("tool") || m_kind == QLatin1String("sub"))
            bar = m_palette.accent2;
        painter.fillRect(QRectF(rect.left(), rect.top(), 4, rect.height()), bar);
        painter.setClipping(false);
        painter.setPen(QPen(Glass::tokens().stroke, 1));
        painter.drawPath(shape);
        QFont titleFont = font();
        titleFont.setPixelSize(12);
        titleFont.setWeight(QFont::DemiBold);
        painter.setFont(titleFont);
        painter.setPen(m_palette.text);
        painter.drawText(QRectF(rect.left() + 14, rect.top() + 6, rect.width() - 22, 18),
                         Qt::AlignLeft | Qt::AlignVCenter, m_title);
        QFont subFont = font();
        subFont.setPixelSize(10);
        painter.setFont(subFont);
        painter.setPen(m_palette.textMuted);
        painter.drawText(QRectF(rect.left() + 14, rect.top() + 26, rect.width() - 22, 16),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetrics(subFont).elidedText(m_sub, Qt::ElideRight, int(rect.width() - 22)));
    }

private:
    QString m_type;
    QJsonObject m_preset;
    WorkflowPalette m_palette;
    QString m_title;
    QString m_sub;
    QString m_kind;
    QPoint m_press;
};

} // namespace

GlassSegmentedControl::GlassSegmentedControl(const QStringList &labels,
                                             const WorkflowPalette &palette,
                                             QWidget *parent)
    : QWidget(parent)
    , m_labels(labels)
    , m_palette(palette)
{
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    m_anim = new QPropertyAnimation(this, "knobPos", this);
    m_anim->setDuration(240);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
}

void GlassSegmentedControl::setKnobPos(qreal pos)
{
    m_knob = pos;
    update();
}

void GlassSegmentedControl::setCurrentIndex(int index, bool animate)
{
    if (m_labels.isEmpty())
        return;
    index = qBound(0, index, m_labels.size() - 1);
    m_index = index;
    m_anim->stop();
    if (!animate) {
        m_knob = index;
        update();
        return;
    }
    m_anim->setStartValue(m_knob);
    m_anim->setEndValue(qreal(index));
    m_anim->start();
}

QPointF GlassSegmentedControl::eventPos(QMouseEvent *event) const
{
    return pointerPos(event);
}

void GlassSegmentedControl::mousePressEvent(QMouseEvent *event)
{
    if (m_labels.isEmpty())
        return;
    const int index = qBound(0, int(eventPos(event).x() / (width() / qreal(m_labels.size()))), m_labels.size() - 1);
    if (index == m_index)
        return;
    setCurrentIndex(index, true);
    emit currentChanged(index);
}

void GlassSegmentedControl::paintEvent(QPaintEvent *)
{
    if (m_labels.isEmpty() || width() < 8 || height() < 8)
        return;

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto &glass = Glass::tokens();
    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(glass.stroke, 1));
    painter.setBrush(glass.tint);
    painter.drawRoundedRect(track, track.height() / 2.0, track.height() / 2.0);

    constexpr qreal pad = 3.0;
    const int count = m_labels.size();
    const qreal segment = (width() - pad * 2.0) / qreal(count);
    const qreal knobH = height() - pad * 2.0;
    const QRectF knob(pad + m_knob * segment, pad, segment, knobH);
    painter.setBrush(glass.tintStrong);
    painter.drawRoundedRect(knob, knobH / 2.0, knobH / 2.0);

    QFont font = this->font();
    font.setPixelSize(12);
    font.setWeight(QFont::DemiBold);
    painter.setFont(font);
    for (int i = 0; i < count; ++i) {
        const qreal blend = qBound(0.0, 1.0 - qAbs(m_knob - i), 1.0);
        painter.setPen(mixColor(m_palette.textMuted, m_palette.text, blend));
        painter.drawText(QRectF(pad + i * segment, 0, segment, height()), Qt::AlignCenter, m_labels.at(i));
    }
}

FunnelCanvas::FunnelCanvas(const WorkflowPalette &palette, QWidget *parent)
    : QWidget(parent)
    , m_palette(palette)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus);
    setStyleSheet(QStringLiteral("background: transparent;"));

    m_hint = new QLabel(QStringLiteral("Порт → порт   ·   Delete — удалить"), this);
    m_hint->setStyleSheet(chipStyle(palette));
    polishChip(m_hint, palette);
    m_hint->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_zoomLabel = new QLabel(QStringLiteral("100%"), this);
    m_zoomLabel->setStyleSheet(chipStyle(palette));
    polishChip(m_zoomLabel, palette);
    m_zoomLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_inspector = new QFrame(this);
    m_inspector->setObjectName(QStringLiteral("funnelInspector"));
    m_inspector->setFrameShape(QFrame::NoFrame);
    m_inspector->setAttribute(Qt::WA_StyledBackground, true);
    m_inspector->setAutoFillBackground(true);
    {
        QPalette card = m_inspector->palette();
        card.setColor(QPalette::Window, surfaceColor());
        m_inspector->setPalette(card);
    }
    m_inspector->setStyleSheet(QStringLiteral(
                                   "#funnelInspector { background-color: %1; border: 1px solid %2; border-radius: 16px; }")
                                   .arg(surfaceColor().name(), Glass::css(Glass::tokens().stroke)));
    m_inspectorLayout = new QVBoxLayout(m_inspector);
    m_inspectorLayout->setContentsMargins(14, 12, 14, 12);
    m_inspectorLayout->setSpacing(6);
    m_inspector->hide();
    placeOverlays();
}

void FunnelCanvas::setFunnel(const Funnel &funnel)
{
    m_drag = Drag::None;
    m_selectedNode.clear();
    m_selectedEdge.clear();
    m_funnel = funnel;
    m_zoom = 1.0;
    m_autoFit = true;
    fitGraph();
    rebuildInspector();
    update();
}

void FunnelCanvas::setName(const QString &name)
{
    m_funnel.name = name;
}

void FunnelCanvas::setMode(const QString &mode)
{
    m_funnel.mode = mode;
}

void FunnelCanvas::setCatalog(const QStringList &agents, const QStringList &plugins)
{
    m_agents = agents;
    m_plugins = plugins;
    if (!m_selectedNode.isEmpty())
        rebuildInspector();
}

void FunnelCanvas::setEnsureFunnel(const std::function<void()> &ensure)
{
    m_ensure = ensure;
}

QPointF FunnelCanvas::eventPos(QMouseEvent *event) const
{
    return pointerPos(event);
}

QPointF FunnelCanvas::viewToScene(const QPointF &view) const
{
    return (view - m_pan) / m_zoom;
}

QPointF FunnelCanvas::sceneToView(const QPointF &scene) const
{
    return scene * m_zoom + m_pan;
}

QRectF FunnelCanvas::nodeRect(const FunnelNode &node) const
{
    return QRectF(node.pos, QSizeF(kNodeW, kNodeH));
}

QPointF FunnelCanvas::inPort(const FunnelNode &node) const
{
    const QRectF rect = nodeRect(node);
    return QPointF(rect.left(), rect.center().y());
}

QPointF FunnelCanvas::outPort(const FunnelNode &node) const
{
    const QRectF rect = nodeRect(node);
    return QPointF(rect.right(), rect.center().y());
}

FunnelNode *FunnelCanvas::findNode(const QString &id)
{
    for (FunnelNode &node : m_funnel.nodes) {
        if (node.id == id)
            return &node;
    }
    return nullptr;
}

const FunnelNode *FunnelCanvas::findNode(const QString &id) const
{
    for (const FunnelNode &node : m_funnel.nodes) {
        if (node.id == id)
            return &node;
    }
    return nullptr;
}

QString FunnelCanvas::nodeAt(const QPointF &scene) const
{
    for (int i = m_funnel.nodes.size() - 1; i >= 0; --i) {
        if (nodeRect(m_funnel.nodes.at(i)).contains(scene))
            return m_funnel.nodes.at(i).id;
    }
    return {};
}

QString FunnelCanvas::portAt(const QPointF &view, bool *isOut) const
{
    QString found;
    qreal best = 14.0;
    for (const FunnelNode &node : m_funnel.nodes) {
        if (node.hasOut) {
            const qreal distance = QLineF(sceneToView(outPort(node)), view).length();
            if (distance < best) {
                best = distance;
                found = node.id;
                if (isOut)
                    *isOut = true;
            }
        }
        if (node.hasIn) {
            const qreal distance = QLineF(sceneToView(inPort(node)), view).length();
            if (distance < best) {
                best = distance;
                found = node.id;
                if (isOut)
                    *isOut = false;
            }
        }
    }
    return found;
}

QPainterPath FunnelCanvas::edgePath(const QPointF &from, const QPointF &to) const
{
    const qreal dx = qMax(48.0, qAbs(to.x() - from.x()) * 0.45);
    QPainterPath path(from);
    path.cubicTo(from.x() + dx, from.y(), to.x() - dx, to.y(), to.x(), to.y());
    return path;
}

QString FunnelCanvas::edgeAt(const QPointF &scene) const
{
    QString found;
    qreal best = 10.0;
    for (const FunnelEdge &edge : m_funnel.edges) {
        const FunnelNode *from = findNode(edge.from);
        const FunnelNode *to = findNode(edge.to);
        if (!from || !to)
            continue;
        const QPainterPath path = edgePath(outPort(*from), inPort(*to));
        for (int i = 0; i <= 24; ++i) {
            const qreal distance = QLineF(path.pointAtPercent(i / 24.0), scene).length();
            if (distance < best) {
                best = distance;
                found = edge.id;
            }
        }
    }
    return found;
}

QColor FunnelCanvas::kindColor(const QString &kind) const
{
    if (kind == QLatin1String("model"))
        return m_palette.success;
    if (kind == QLatin1String("guard"))
        return m_palette.danger;
    if (kind == QLatin1String("tool") || kind == QLatin1String("sub"))
        return m_palette.accent2;
    if (kind == QLatin1String("channel"))
        return m_palette.accent;
    return m_palette.accent2;
}

QString FunnelCanvas::preview(const FunnelNode &node) const
{
    if (const TypeSpec *spec = specFor(node.type)) {
        for (const FieldSpec &field : spec->fields) {
            const QString value = node.config.value(field.key).trimmed();
            if (!value.isEmpty())
                return value;
        }
        return spec->blurb;
    }
    return node.type;
}

void FunnelCanvas::addNode(const QString &type, const QPointF &scenePos, const QHash<QString, QString> &preset)
{
    const TypeSpec *spec = specFor(type);
    if (!spec || m_funnel.id.isEmpty())
        return;
    FunnelNode node;
    node.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    node.type = spec->id;
    node.title = spec->title;
    node.kind = spec->kind;
    node.hasIn = spec->hasIn;
    node.hasOut = spec->hasOut;
    node.pos = scenePos - QPointF(kNodeW / 2.0, kNodeH / 2.0);
    node.config = preset;
    if (preset.contains(QStringLiteral("agent")))
        node.title = preset.value(QStringLiteral("agent"));
    if (preset.contains(QStringLiteral("plugin")) && type == QLatin1String("plugin"))
        node.title = preset.value(QStringLiteral("plugin"));
    m_funnel.nodes.append(node);
    m_selectedEdge.clear();
    m_selectedNode = node.id;
    rebuildInspector();
    update();
    emit structureEdited();
}

void FunnelCanvas::removeSelected()
{
    if (!m_selectedNode.isEmpty()) {
        const QString id = m_selectedNode;
        m_funnel.nodes.erase(std::remove_if(m_funnel.nodes.begin(), m_funnel.nodes.end(),
                                            [&](const FunnelNode &node) { return node.id == id; }),
                             m_funnel.nodes.end());
        m_funnel.edges.erase(std::remove_if(m_funnel.edges.begin(), m_funnel.edges.end(),
                                            [&](const FunnelEdge &edge) { return edge.from == id || edge.to == id; }),
                             m_funnel.edges.end());
        m_selectedNode.clear();
    } else if (!m_selectedEdge.isEmpty()) {
        const QString id = m_selectedEdge;
        m_funnel.edges.erase(std::remove_if(m_funnel.edges.begin(), m_funnel.edges.end(),
                                            [&](const FunnelEdge &edge) { return edge.id == id; }),
                             m_funnel.edges.end());
        m_selectedEdge.clear();
    } else {
        return;
    }
    rebuildInspector();
    update();
    emit structureEdited();
}

void FunnelCanvas::fitGraph()
{
    if (width() < 80 || height() < 80)
        return;
    if (m_funnel.nodes.isEmpty()) {
        m_zoom = 1.0;
        m_pan = QPointF(48, 48);
    } else {
        QRectF bounds = nodeRect(m_funnel.nodes.first());
        for (const FunnelNode &node : m_funnel.nodes)
            bounds = bounds.united(nodeRect(node));
        bounds.adjust(-72, -64, 88, 96);
        const qreal zx = width() / bounds.width();
        const qreal zy = (height() - 28) / bounds.height();
        m_zoom = qBound(0.55, qMin(zx, zy), 1.15);
        m_pan = QPointF(width() / 2.0, height() / 2.0) - bounds.center() * m_zoom;
    }
    m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(m_zoom * 100)));
    m_zoomLabel->adjustSize();
    placeOverlays();
    update();
}

void FunnelCanvas::setZoomAround(qreal zoom, const QPointF &viewAnchor)
{
    m_autoFit = false;
    zoom = qBound(0.45, zoom, 1.8);
    const QPointF scene = (viewAnchor - m_pan) / m_zoom;
    m_zoom = zoom;
    m_pan = viewAnchor - scene * m_zoom;
    m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(m_zoom * 100)));
    m_zoomLabel->adjustSize();
    placeOverlays();
    update();
}

int FunnelCanvas::measuredInspectorHeight() const
{
    if (!m_inspectorLayout)
        return 0;
    int h = 0;
    int count = 0;
    for (int i = 0; i < m_inspectorLayout->count(); ++i) {
        QLayoutItem *item = m_inspectorLayout->itemAt(i);
        if (!item || !item->widget())
            continue;
        QWidget *widget = item->widget();
        widget->ensurePolished();
        h += qMax(widget->sizeHint().height(), widget->minimumSizeHint().height());
        ++count;
    }
    if (count == 0)
        return 0;
    const QMargins margins = m_inspectorLayout->contentsMargins();
    h += margins.top() + margins.bottom();
    if (count > 1)
        h += m_inspectorLayout->spacing() * (count - 1);
    return h + 2;
}

void FunnelCanvas::placeOverlays()
{
    m_hint->adjustSize();
    m_hint->move(14, 12);
    m_zoomLabel->adjustSize();
    m_zoomLabel->move(qMax(14, width() - m_zoomLabel->width() - 14), 12);

    const bool wanted = !m_selectedNode.isEmpty() || !m_selectedEdge.isEmpty();
    if (!wanted || width() < 120) {
        m_inspector->hide();
        return;
    }

    const int cardWidth = qBound(280, width() - 36, 320);
    const int cardHeight = measuredInspectorHeight();
    if (cardHeight < 72) {
        m_inspector->hide();
        if (m_inspectorTries < 2) {
            ++m_inspectorTries;
            QTimer::singleShot(0, this, [this]() { placeOverlays(); });
        }
        return;
    }
    m_inspectorTries = 0;
    m_inspector->setFixedSize(cardWidth, cardHeight);
    const int y = qMax(m_hint->geometry().bottom() + 10, height() - cardHeight - 16);
    m_inspector->move(16, y);
    m_inspector->show();
    m_inspector->raise();
}

void FunnelCanvas::rebuildInspector()
{
    m_inspectorTries = 0;
    m_inspector->hide();
    while (QLayoutItem *item = m_inspectorLayout->takeAt(0)) {
        if (item->widget())
            delete item->widget();
        delete item;
    }
    auto addButton = [&](const QString &text, const auto &handler) {
        auto *button = new QPushButton(text, m_inspector);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(34);
        button->setStyleSheet(QStringLiteral(
                                  "QPushButton { background: transparent; color: %1; border: 1px solid %2; border-radius: 10px; padding: 6px 10px; font-weight: 600; }"
                                  "QPushButton:hover { border-color: %1; }")
                                  .arg(m_palette.danger.name(), Glass::css(Glass::tokens().stroke)));
        connect(button, &QPushButton::clicked, this, handler);
        m_inspectorLayout->addWidget(button);
    };

    if (!m_selectedNode.isEmpty()) {
        FunnelNode *node = findNode(m_selectedNode);
        if (!node) {
            placeOverlays();
            return;
        }
        auto *eyebrow = new QLabel(specFor(node->type) ? specFor(node->type)->blurb : node->type, m_inspector);
        eyebrow->setStyleSheet(QStringLiteral("color: %1; font-size: 10px; font-weight: 700; letter-spacing: 0.6px; background: transparent; border: none;")
                                   .arg(m_palette.textMuted.name()));
        m_inspectorLayout->addWidget(eyebrow);

        auto *title = new QLineEdit(node->title, m_inspector);
        title->setPlaceholderText(QStringLiteral("Название шага"));
        const QString nodeId = node->id;
        connect(title, &QLineEdit::textEdited, this, [this, nodeId](const QString &text) {
            if (FunnelNode *current = findNode(nodeId)) {
                current->title = text;
                update();
                emit contentEdited();
            }
        });
        m_inspectorLayout->addWidget(fieldShell(title, m_palette));

        if (const TypeSpec *spec = specFor(node->type)) {
            for (const FieldSpec &field : spec->fields) {
                const QString key = field.key;
                auto *label = new QLabel(field.label, m_inspector);
                label->setStyleSheet(QStringLiteral("color: %1; background: transparent; border: none; font-size: 11px; margin-top: 4px;")
                                         .arg(m_palette.textMuted.name()));
                m_inspectorLayout->addWidget(label);

                QWidget *editor = nullptr;
                const bool agentField = key == QLatin1String("agent") && !m_agents.isEmpty();
                const bool pluginField = key == QLatin1String("plugin") && !m_plugins.isEmpty();
                if (agentField || pluginField) {
                    auto *box = new QComboBox(m_inspector);
                    box->setEditable(true);
                    box->addItems(agentField ? m_agents : m_plugins);
                    box->setCurrentText(node->config.value(key));
                    if (auto *inner = box->lineEdit())
                        inner->setFrame(false);
                    connect(box, &QComboBox::currentTextChanged, this, [this, nodeId, key](const QString &text) {
                        if (FunnelNode *current = findNode(nodeId)) {
                            current->config.insert(key, text.trimmed());
                            update();
                            emit contentEdited();
                        }
                    });
                    editor = box;
                } else {
                    auto *edit = new QLineEdit(node->config.value(key), m_inspector);
                    edit->setPlaceholderText(field.placeholder);
                    connect(edit, &QLineEdit::textEdited, this, [this, nodeId, key](const QString &text) {
                        if (FunnelNode *current = findNode(nodeId)) {
                            current->config.insert(key, text);
                            update();
                            emit contentEdited();
                        }
                    });
                    editor = edit;
                }
                m_inspectorLayout->addWidget(fieldShell(editor, m_palette));
            }
        }
        addButton(QStringLiteral("Удалить шаг"), [this]() { removeSelected(); });
    } else if (!m_selectedEdge.isEmpty()) {
        FunnelEdge *edge = nullptr;
        for (FunnelEdge &item : m_funnel.edges) {
            if (item.id == m_selectedEdge)
                edge = &item;
        }
        if (!edge) {
            placeOverlays();
            return;
        }
        auto *caption = new QLabel(QStringLiteral("Связь"), m_inspector);
        caption->setStyleSheet(QStringLiteral("color: %1; font-size: 14px; font-weight: 700; background: transparent; border: none;")
                                   .arg(m_palette.text.name()));
        auto *edit = new QLineEdit(edge->label, m_inspector);
        edit->setPlaceholderText(QStringLiteral("Подпись, условие перехода"));
        const QString edgeId = edge->id;
        connect(edit, &QLineEdit::textEdited, this, [this, edgeId](const QString &text) {
            for (FunnelEdge &item : m_funnel.edges) {
                if (item.id == edgeId) {
                    item.label = text;
                    update();
                    emit contentEdited();
                    break;
                }
            }
        });
        m_inspectorLayout->addWidget(caption);
        m_inspectorLayout->addWidget(fieldShell(edit, m_palette));
        addButton(QStringLiteral("Удалить связь"), [this]() { removeSelected(); });
    }
    placeOverlays();
}

void FunnelCanvas::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_autoFit)
        fitGraph();
    else
        placeOverlays();
}

void FunnelCanvas::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_autoFit)
        fitGraph();
    else
        placeOverlays();
}

void FunnelCanvas::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
    m_hover.clear();
    update();
}

void FunnelCanvas::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace)
        removeSelected();
    else
        QWidget::keyPressEvent(event);
}

void FunnelCanvas::mousePressEvent(QMouseEvent *event)
{
    setFocus();
    const QPointF view = eventPos(event);
    const QPointF scene = viewToScene(view);
    bool portOut = false;
    const QString port = portAt(view, &portOut);

    if (event->button() == Qt::RightButton) {
        const QString nodeId = port.isEmpty() ? nodeAt(scene) : port;
        const QString edgeId = nodeId.isEmpty() ? edgeAt(scene) : QString();
        if (!nodeId.isEmpty() || !edgeId.isEmpty()) {
            m_selectedNode = nodeId;
            m_selectedEdge = nodeId.isEmpty() ? edgeId : QString();
            rebuildInspector();
            QMenu menu(this);
            QAction *remove = menu.addAction(nodeId.isEmpty() ? QStringLiteral("Удалить связь")
                                                              : QStringLiteral("Удалить шаг"));
            connect(remove, &QAction::triggered, this, [this]() { removeSelected(); });
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            menu.exec(event->globalPosition().toPoint());
#else
            menu.exec(event->globalPos());
#endif
        }
        return;
    }
    if (event->button() != Qt::LeftButton)
        return;

    if (!port.isEmpty() && portOut) {
        m_drag = Drag::Wire;
        m_wireFrom = port;
        m_wireTo = scene;
        m_selectedNode = port;
        m_selectedEdge.clear();
        rebuildInspector();
        update();
        return;
    }
    const QString nodeId = nodeAt(scene);
    if (!nodeId.isEmpty()) {
        m_drag = Drag::Move;
        m_dragId = nodeId;
        m_selectedNode = nodeId;
        m_selectedEdge.clear();
        if (const FunnelNode *node = findNode(nodeId))
            m_dragGrab = scene - node->pos;
        rebuildInspector();
        update();
        return;
    }
    const QString edgeId = edgeAt(scene);
    if (!edgeId.isEmpty()) {
        m_selectedEdge = edgeId;
        m_selectedNode.clear();
        m_drag = Drag::None;
        rebuildInspector();
        update();
        return;
    }
    m_selectedNode.clear();
    m_selectedEdge.clear();
    m_drag = Drag::Pan;
    m_autoFit = false;
    m_pressView = view;
    m_pressPan = m_pan;
    rebuildInspector();
    setCursor(Qt::ClosedHandCursor);
    update();
}

void FunnelCanvas::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF view = eventPos(event);
    if (m_drag == Drag::Wire) {
        m_wireTo = viewToScene(view);
        update();
        return;
    }
    if (m_drag == Drag::Move) {
        if (FunnelNode *node = findNode(m_dragId))
            node->pos = viewToScene(view) - m_dragGrab;
        update();
        return;
    }
    if (m_drag == Drag::Pan) {
        m_pan = m_pressPan + (view - m_pressView);
        update();
        return;
    }
    bool portOut = false;
    const QString port = portAt(view, &portOut);
    const QString hover = port.isEmpty() ? nodeAt(viewToScene(view)) : port;
    if (hover != m_hover) {
        m_hover = hover;
        setCursor(portOut ? Qt::CrossCursor : (hover.isEmpty() ? Qt::ArrowCursor : Qt::OpenHandCursor));
        update();
    }
}

void FunnelCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_drag == Drag::Wire) {
        bool portOut = false;
        const QString target = portAt(eventPos(event), &portOut);
        const FunnelNode *from = findNode(m_wireFrom);
        const FunnelNode *to = findNode(target);
        if (from && to && from->id != to->id && from->hasOut && to->hasIn && !portOut) {
            const bool exists = std::any_of(m_funnel.edges.cbegin(), m_funnel.edges.cend(), [&](const FunnelEdge &edge) {
                return edge.from == from->id && edge.to == to->id;
            });
            if (!exists) {
                FunnelEdge edge;
                edge.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
                edge.from = from->id;
                edge.to = to->id;
                m_funnel.edges.append(edge);
                m_selectedEdge = edge.id;
                m_selectedNode.clear();
                rebuildInspector();
                emit structureEdited();
            }
        }
    } else if (m_drag == Drag::Move) {
        emit contentEdited();
    }
    m_drag = Drag::None;
    m_wireFrom.clear();
    setCursor(Qt::ArrowCursor);
    update();
}

void FunnelCanvas::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (nodeAt(viewToScene(eventPos(event))).isEmpty() && portAt(eventPos(event), nullptr).isEmpty())
        fitGraph();
}

void FunnelCanvas::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta == 0)
        return;
    setZoomAround(m_zoom * (delta > 0 ? 1.08 : 1.0 / 1.08), wheelPos(event));
    event->accept();
}

void FunnelCanvas::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasFormat(kTypeMime)) {
        m_dropActive = true;
        event->acceptProposedAction();
        update();
    }
}

void FunnelCanvas::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasFormat(kTypeMime))
        event->acceptProposedAction();
}

void FunnelCanvas::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event);
    m_dropActive = false;
    update();
}

void FunnelCanvas::dropEvent(QDropEvent *event)
{
    m_dropActive = false;
    if (!event->mimeData()->hasFormat(kTypeMime))
        return;
    if (m_funnel.id.isEmpty() && m_ensure)
        m_ensure();
    if (m_funnel.id.isEmpty())
        return;
    const QString type = QString::fromUtf8(event->mimeData()->data(kTypeMime));
    QHash<QString, QString> preset;
    if (event->mimeData()->hasFormat(kPresetMime))
        preset = jsonToHash(QJsonDocument::fromJson(event->mimeData()->data(kPresetMime)).object());
    addNode(type, viewToScene(dragPos(event)), preset);
    event->acceptProposedAction();
}

void FunnelCanvas::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    const bool dark = Glass::tokens().dark;

    const qreal gap = 22.0 * m_zoom;
    if (gap >= 9.0) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(dark ? 255 : 40, dark ? 255 : 48, dark ? 255 : 70, dark ? 32 : 28));
        const qreal ox = wrap(m_pan.x(), gap);
        const qreal oy = wrap(m_pan.y(), gap);
        for (qreal y = oy; y < height(); y += gap) {
            for (qreal x = ox; x < width(); x += gap)
                painter.drawEllipse(QPointF(x, y), 1.15, 1.15);
        }
    }

    if (m_funnel.id.isEmpty()) {
        painter.setPen(m_palette.textMuted);
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Создайте воронку слева\nили перетащите элемент справа"));
        return;
    }

    painter.save();
    painter.translate(m_pan);
    painter.scale(m_zoom, m_zoom);

    for (const FunnelEdge &edge : m_funnel.edges) {
        const FunnelNode *from = findNode(edge.from);
        const FunnelNode *to = findNode(edge.to);
        if (!from || !to)
            continue;
        const QPainterPath path = edgePath(outPort(*from), inPort(*to));
        const bool hot = edge.id == m_selectedEdge;
        QColor line = m_palette.accent;
        line.setAlpha(hot ? 230 : 120);
        QPen pen(line, hot ? 2.4 : 1.7);
        pen.setCosmetic(true);
        pen.setCapStyle(Qt::RoundCap);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
        if (!edge.label.trimmed().isEmpty()) {
            const QPointF mid = path.pointAtPercent(0.5);
            QFont labelFont = font();
            labelFont.setPixelSize(10);
            painter.setFont(labelFont);
            const QFontMetrics metrics(labelFont);
            const QString label = metrics.elidedText(edge.label.trimmed(), Qt::ElideRight, 140);
            const QRectF chip(mid.x() - metrics.horizontalAdvance(label) / 2.0 - 6, mid.y() - 10,
                              metrics.horizontalAdvance(label) + 12, 18);
            painter.setPen(Qt::NoPen);
            painter.setBrush(dark ? QColor(16, 18, 28, 230) : QColor(255, 255, 255, 235));
            painter.drawRoundedRect(chip, 8, 8);
            painter.setPen(m_palette.textSubtle);
            painter.drawText(chip, Qt::AlignCenter, label);
        }
    }

    if (m_drag == Drag::Wire) {
        if (const FunnelNode *from = findNode(m_wireFrom)) {
            const QPainterPath path = edgePath(outPort(*from), m_wireTo);
            QPen pen(m_palette.accent, 1.8);
            pen.setCosmetic(true);
            pen.setStyle(Qt::DashLine);
            painter.setPen(pen);
            painter.drawPath(path);
        }
    }

    for (const FunnelNode &node : m_funnel.nodes) {
        const QRectF rect = nodeRect(node);
        const bool selected = node.id == m_selectedNode;
        const bool hovered = node.id == m_hover;
        const QColor accent = kindColor(node.kind);
        const QPainterPath shape = Glass::shape(rect, 16);
        painter.setPen(Qt::NoPen);
        painter.setClipPath(shape);
        painter.fillPath(shape, dark ? QColor(16, 18, 28, selected || hovered ? 236 : 214)
                                     : QColor(255, 255, 255, selected || hovered ? 244 : 228));
        painter.fillRect(QRectF(rect.left(), rect.top(), 4, rect.height()), accent);
        painter.setClipping(false);
        QColor rim = selected ? accent : Glass::tokens().stroke;
        rim.setAlpha(selected ? 230 : 130);
        QPen border(rim, selected ? 1.7 : 1.0);
        border.setCosmetic(true);
        painter.setPen(border);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(shape);

        auto drawPort = [&](const QPointF &center) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(accent);
            painter.drawEllipse(center, 5.5, 5.5);
            painter.setBrush(dark ? QColor("#11111b") : QColor("#ffffff"));
            painter.drawEllipse(center, 2.3, 2.3);
        };
        if (node.hasIn)
            drawPort(inPort(node));
        if (node.hasOut)
            drawPort(outPort(node));

        QFont titleFont = font();
        titleFont.setPixelSize(13);
        titleFont.setWeight(QFont::DemiBold);
        painter.setFont(titleFont);
        painter.setPen(m_palette.text);
        const QFontMetrics titleMetrics(titleFont);
        const QString title = node.title.trimmed().isEmpty()
                                  ? (specFor(node.type) ? specFor(node.type)->title : node.type)
                                  : node.title;
        painter.drawText(QRectF(rect.left() + 14, rect.top() + 12, rect.width() - 26, 20),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         titleMetrics.elidedText(title, Qt::ElideRight, int(rect.width() - 26)));
        QFont subFont = font();
        subFont.setPixelSize(11);
        painter.setFont(subFont);
        painter.setPen(m_palette.textMuted);
        const QFontMetrics subMetrics(subFont);
        painter.drawText(QRectF(rect.left() + 14, rect.top() + 36, rect.width() - 26, 18),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         subMetrics.elidedText(preview(node), Qt::ElideRight, int(rect.width() - 26)));
    }
    painter.restore();

    if (m_dropActive) {
        painter.setPen(QPen(m_palette.accent, 1.4, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(8, 8, -8, -8), 18, 18);
    }
}

WorkflowCanvas::WorkflowCanvas(const WorkflowPalette &palette, QWidget *parent)
    : QWidget(parent)
    , m_palette(palette)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setStyleSheet(QStringLiteral("background: transparent;"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(8, 6, 8, 8);
    root->setSpacing(8);

    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("Название воронки"));
    auto *nameShell = fieldShell(m_nameEdit, palette);
    nameShell->setMinimumWidth(180);
    m_modeSwitch = new GlassSegmentedControl({QStringLiteral("Диалог"), QStringLiteral("Сервисы"), QStringLiteral("Оба")},
                                             palette, this);
    m_modeSwitch->setFixedSize(280, 36);
    toolbar->addWidget(nameShell, 1);
    toolbar->addWidget(m_modeSwitch);
    root->addLayout(toolbar);

    auto *body = new QHBoxLayout;
    body->setSpacing(8);

    auto *listPanel = new QFrame(this);
    listPanel->setObjectName(QStringLiteral("funnelList"));
    listPanel->setFixedWidth(210);
    listPanel->setStyleSheet(QStringLiteral("#funnelList { background: %1; border: 1px solid %2; border-radius: 18px; }")
                                 .arg(Glass::css(Glass::withAlpha(Glass::tokens().tint, Glass::tokens().dark ? 50 : 140)),
                                      Glass::css(Glass::tokens().stroke)));
    auto *listOuter = new QVBoxLayout(listPanel);
    listOuter->setContentsMargins(10, 10, 10, 10);
    listOuter->setSpacing(8);
    auto *listHeader = new QHBoxLayout;
    auto *listTitle = new QLabel(QStringLiteral("ВОРОНКИ"), listPanel);
    listTitle->setStyleSheet(QStringLiteral("color: %1; font-size: 10px; font-weight: 700; letter-spacing: 1px; background: transparent; border: none;")
                                 .arg(palette.textMuted.name()));
    auto *addButton = new QPushButton(QStringLiteral("+"), listPanel);
    addButton->setFixedSize(26, 26);
    addButton->setCursor(Qt::PointingHandCursor);
    addButton->setToolTip(QStringLiteral("Новая воронка"));
    addButton->setStyleSheet(QStringLiteral(
                                 "QPushButton { color: %1; background: %2; border: 1px solid %3; border-radius: 13px; font-weight: 700; }"
                                 "QPushButton:hover { border-color: %1; }")
                                 .arg(palette.accent.name(),
                                      Glass::css(Glass::tokens().tintStrong),
                                      Glass::css(Glass::tokens().stroke)));
    listHeader->addWidget(listTitle);
    listHeader->addStretch(1);
    listHeader->addWidget(addButton);
    listOuter->addLayout(listHeader);

    m_listScroll = new QScrollArea(listPanel);
    applyScroll(m_listScroll, palette);
    auto *listHost = new QWidget(m_listScroll);
    listHost->setMinimumWidth(0);
    listHost->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    listHost->setStyleSheet(QStringLiteral("background: transparent;"));
    m_listLayout = new QVBoxLayout(listHost);
    m_listLayout->setContentsMargins(0, 0, 0, 0);
    m_listLayout->setSpacing(6);
    m_listLayout->addStretch(1);
    m_listScroll->setWidget(listHost);
    listOuter->addWidget(m_listScroll, 1);

    m_canvas = new FunnelCanvas(palette, this);
    m_canvas->setEnsureFunnel([this]() { createFunnel(); });

    auto *palettePanel = new QFrame(this);
    palettePanel->setObjectName(QStringLiteral("funnelPalette"));
    palettePanel->setFixedWidth(228);
    palettePanel->setStyleSheet(QStringLiteral("#funnelPalette { background: %1; border: 1px solid %2; border-radius: 18px; }")
                                    .arg(Glass::css(Glass::withAlpha(Glass::tokens().tint, Glass::tokens().dark ? 50 : 140)),
                                         Glass::css(Glass::tokens().stroke)));
    auto *paletteOuter = new QVBoxLayout(palettePanel);
    paletteOuter->setContentsMargins(10, 10, 10, 10);
    paletteOuter->setSpacing(6);
    auto *paletteTitle = new QLabel(QStringLiteral("ЭЛЕМЕНТЫ"), palettePanel);
    paletteTitle->setStyleSheet(listTitle->styleSheet());
    auto *paletteHint = new QLabel(QStringLiteral("Перетащите на схему"), palettePanel);
    paletteHint->setStyleSheet(QStringLiteral("color: %1; font-size: 11px; background: transparent; border: none;")
                                   .arg(palette.textSubtle.name()));
    auto *paletteScroll = new QScrollArea(palettePanel);
    applyScroll(paletteScroll, palette);
    auto *paletteHost = new QWidget(paletteScroll);
    paletteHost->setMinimumWidth(0);
    paletteHost->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    paletteHost->setStyleSheet(QStringLiteral("background: transparent;"));
    m_paletteLayout = new QVBoxLayout(paletteHost);
    m_paletteLayout->setContentsMargins(0, 0, 4, 0);
    m_paletteLayout->setSpacing(6);
    m_paletteLayout->addStretch(1);
    paletteScroll->setWidget(paletteHost);
    paletteOuter->addWidget(paletteTitle);
    paletteOuter->addWidget(paletteHint);
    paletteOuter->addWidget(paletteScroll, 1);

    body->addWidget(listPanel);
    body->addWidget(m_canvas, 1);
    body->addWidget(palettePanel);
    root->addLayout(body, 1);

    connect(addButton, &QPushButton::clicked, this, [this]() { createFunnel(); });
    connect(m_nameEdit, &QLineEdit::textEdited, this, [this](const QString &text) {
        if (m_guard || !current())
            return;
        m_canvas->setName(text.trimmed().isEmpty() ? QStringLiteral("Без названия") : text);
        pullCanvas();
        saveFunnel(*current());
        rebuildList();
    });
    connect(m_modeSwitch, &GlassSegmentedControl::currentChanged, this, [this](int index) {
        if (m_guard || !current())
            return;
        m_canvas->setMode(modeForIndex(index));
        pullCanvas();
        saveFunnel(*current());
        rebuildList();
        rebuildPalette();
    });
    connect(m_canvas, &FunnelCanvas::contentEdited, this, [this]() {
        pullCanvas();
        if (current())
            saveFunnel(*current());
    });
    connect(m_canvas, &FunnelCanvas::structureEdited, this, [this]() {
        pullCanvas();
        if (current())
            saveFunnel(*current());
        rebuildList();
    });

    loadFunnels();
}

void WorkflowCanvas::setContext(const QString &mainAgent,
                                const QList<QPair<QString, QString>> &subagents,
                                const QStringList &plugins)
{
    m_mainAgent = mainAgent.trimmed().isEmpty() ? QStringLiteral("Главный агент") : mainAgent.trimmed();
    m_agents.clear();
    m_agents.append(m_mainAgent);
    for (const auto &agent : subagents) {
        const QString name = agent.first.trimmed();
        if (!name.isEmpty() && !m_agents.contains(name))
            m_agents.append(name);
    }
    m_plugins = plugins;
    if (m_canvas)
        m_canvas->setCatalog(m_agents, m_plugins);
    rebuildPalette();
}

void WorkflowCanvas::loadFunnels()
{
    m_funnels.clear();
    QDir dir(funnelsDir());
    const QStringList files = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name);
    for (const QString &fileName : files) {
        QFile file(dir.filePath(fileName));
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const Funnel funnel = funnelFromJson(QJsonDocument::fromJson(file.readAll()).object());
        if (!funnel.id.isEmpty())
            m_funnels.append(funnel);
    }
    if (m_funnels.isEmpty())
        seedFunnel();

    QFile currentFile(dir.filePath(QStringLiteral("current.txt")));
    QString currentId;
    if (currentFile.open(QIODevice::ReadOnly))
        currentId = QString::fromUtf8(currentFile.readAll()).trimmed();
    bool found = false;
    for (const Funnel &funnel : m_funnels) {
        if (funnel.id == currentId) {
            found = true;
            break;
        }
    }
    openFunnel(found ? currentId : m_funnels.first().id, true);
}

void WorkflowCanvas::seedFunnel()
{
    Funnel funnel;
    funnel.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    funnel.name = QStringLiteral("Первый контакт");
    funnel.mode = QStringLiteral("both");

    FunnelNode incoming;
    incoming.id = QStringLiteral("in");
    incoming.type = QStringLiteral("message.in");
    incoming.title = QStringLiteral("Входящее");
    incoming.kind = QStringLiteral("channel");
    incoming.hasIn = false;
    incoming.pos = QPointF(40, 120);

    FunnelNode check;
    check.id = QStringLiteral("if");
    check.type = QStringLiteral("condition");
    check.title = QStringLiteral("Условие");
    check.kind = QStringLiteral("guard");
    check.pos = QPointF(280, 120);
    check.config.insert(QStringLiteral("rule"), QStringLiteral("если человек написал"));

    FunnelNode reply;
    reply.id = QStringLiteral("say");
    reply.type = QStringLiteral("reply");
    reply.title = QStringLiteral("Ответ");
    reply.kind = QStringLiteral("tool");
    reply.pos = QPointF(520, 40);
    reply.config.insert(QStringLiteral("text"), QStringLiteral("Здравствуйте"));

    FunnelNode agent;
    agent.id = QStringLiteral("to-agent");
    agent.type = QStringLiteral("handoff");
    agent.title = QStringLiteral("Агенту");
    agent.kind = QStringLiteral("sub");
    agent.pos = QPointF(520, 210);
    agent.config.insert(QStringLiteral("agent"), QStringLiteral("Главный агент"));

    FunnelNode hook;
    hook.id = QStringLiteral("hook");
    hook.type = QStringLiteral("webhook");
    hook.title = QStringLiteral("Webhook");
    hook.kind = QStringLiteral("channel");
    hook.hasIn = false;
    hook.pos = QPointF(40, 250);
    hook.config.insert(QStringLiteral("path"), QStringLiteral("/lead"));

    funnel.nodes = {incoming, check, reply, agent, hook};
    funnel.edges = {
        {QStringLiteral("e1"), incoming.id, check.id, QString()},
        {QStringLiteral("e2"), check.id, reply.id, QStringLiteral("ответ")},
        {QStringLiteral("e3"), check.id, agent.id, QStringLiteral("передать")},
        {QStringLiteral("e4"), hook.id, agent.id, QString()}
    };
    m_funnels.append(funnel);
    saveFunnel(funnel);
}

Funnel *WorkflowCanvas::current()
{
    for (Funnel &funnel : m_funnels) {
        if (funnel.id == m_currentId)
            return &funnel;
    }
    return nullptr;
}

void WorkflowCanvas::pullCanvas()
{
    if (!m_canvas)
        return;
    const Funnel fresh = m_canvas->funnel();
    for (Funnel &funnel : m_funnels) {
        if (funnel.id == fresh.id) {
            funnel = fresh;
            return;
        }
    }
}

void WorkflowCanvas::saveFunnel(const Funnel &funnel) const
{
    if (funnel.id.isEmpty())
        return;
    QFile file(funnelsDir() + QLatin1Char('/') + funnel.id + QStringLiteral(".json"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(QJsonDocument(funnelToJson(funnel)).toJson(QJsonDocument::Indented));
}

void WorkflowCanvas::saveCurrentId() const
{
    QFile file(funnelsDir() + QStringLiteral("/current.txt"));
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write(m_currentId.toUtf8());
}

int WorkflowCanvas::modeIndex(const QString &mode) const
{
    if (mode == QLatin1String("dialog"))
        return 0;
    if (mode == QLatin1String("services"))
        return 1;
    return 2;
}

QString WorkflowCanvas::modeForIndex(int index) const
{
    if (index == 0)
        return QStringLiteral("dialog");
    if (index == 1)
        return QStringLiteral("services");
    return QStringLiteral("both");
}

void WorkflowCanvas::openFunnel(const QString &id, bool fit)
{
    Q_UNUSED(fit);
    m_currentId = id;
    Funnel *funnel = current();
    m_guard = true;
    if (funnel) {
        m_nameEdit->setText(funnel->name);
        m_modeSwitch->setCurrentIndex(modeIndex(funnel->mode));
        m_nameEdit->setEnabled(true);
        m_modeSwitch->setEnabled(true);
        m_canvas->setFunnel(*funnel);
    } else {
        m_nameEdit->clear();
        m_nameEdit->setEnabled(false);
        m_modeSwitch->setEnabled(false);
        m_canvas->setFunnel(Funnel{});
    }
    m_guard = false;
    saveCurrentId();
    rebuildList();
    rebuildPalette();
}

void WorkflowCanvas::createFunnel()
{
    pullCanvas();
    Funnel funnel;
    funnel.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    funnel.name = QStringLiteral("Воронка %1").arg(m_funnels.size() + 1);
    funnel.mode = QStringLiteral("both");
    m_funnels.append(funnel);
    saveFunnel(funnel);
    openFunnel(funnel.id);
    m_nameEdit->setFocus();
    m_nameEdit->selectAll();
}

void WorkflowCanvas::deleteFunnel(const QString &id)
{
    pullCanvas();
    QFile::remove(funnelsDir() + QLatin1Char('/') + id + QStringLiteral(".json"));
    m_funnels.erase(std::remove_if(m_funnels.begin(), m_funnels.end(),
                                   [&](const Funnel &funnel) { return funnel.id == id; }),
                    m_funnels.end());
    if (m_currentId == id)
        openFunnel(m_funnels.isEmpty() ? QString() : m_funnels.first().id);
    else
        rebuildList();
}

void WorkflowCanvas::rebuildList()
{
    while (m_listLayout->count() > 1) {
        QLayoutItem *item = m_listLayout->takeAt(0);
        if (item->widget())
            delete item->widget();
        delete item;
    }
    if (m_funnels.isEmpty()) {
        auto *empty = new QLabel(QStringLiteral("Пока пусто"), m_listScroll->widget());
        empty->setStyleSheet(QStringLiteral("color: %1; background: transparent; border: none; font-size: 12px;")
                                 .arg(m_palette.textMuted.name()));
        m_listLayout->insertWidget(0, empty);
        return;
    }
    for (const Funnel &funnel : m_funnels) {
        const QString id = funnel.id;
        const bool selected = id == m_currentId;
        auto *row = new QWidget(m_listScroll->widget());
        row->setMinimumWidth(0);
        row->setStyleSheet(QStringLiteral("background: transparent;"));
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(4);
        const QString modeLabel = funnel.mode == QLatin1String("dialog")
                                      ? QStringLiteral("Диалог")
                                      : (funnel.mode == QLatin1String("services") ? QStringLiteral("Сервисы") : QStringLiteral("Диалог + сервисы"));
        const QFontMetrics nameMetrics(row->font());
        const QString shownName = nameMetrics.elidedText(funnel.name, Qt::ElideMiddle, 128);
        auto *open = new QPushButton(shownName + QStringLiteral("\n") + modeLabel, row);
        open->setToolTip(funnel.name);
        open->setMinimumWidth(0);
        open->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        open->setCursor(Qt::PointingHandCursor);
        open->setStyleSheet(QStringLiteral(
                                "QPushButton { text-align: left; background: %1; color: %2; border: 1px solid %3; border-radius: 12px; padding: 8px 10px; font-size: 12px; font-weight: 600; }"
                                "QPushButton:hover { border-color: %4; }")
                                .arg(selected ? Glass::css(Glass::tokens().tintStrong) : QStringLiteral("transparent"),
                                     m_palette.text.name(),
                                     selected ? m_palette.accent.name() : Glass::css(Glass::tokens().stroke),
                                     m_palette.accent.name()));
        auto *remove = new QPushButton(QStringLiteral("×"), row);
        remove->setFixedSize(22, 22);
        remove->setCursor(Qt::PointingHandCursor);
        remove->setToolTip(QStringLiteral("Удалить воронку"));
        remove->setStyleSheet(QStringLiteral(
                                  "QPushButton { color: %1; background: transparent; border: none; font-size: 14px; }"
                                  "QPushButton:hover { color: %2; }")
                                  .arg(m_palette.textMuted.name(), m_palette.danger.name()));
        rowLayout->addWidget(open, 1);
        rowLayout->addWidget(remove);
        connect(open, &QPushButton::clicked, this, [this, id]() {
            if (id != m_currentId) {
                pullCanvas();
                if (current())
                    saveFunnel(*current());
                openFunnel(id);
            }
        });
        connect(remove, &QPushButton::clicked, this, [this, id]() { deleteFunnel(id); });
        m_listLayout->insertWidget(m_listLayout->count() - 1, row);
    }
}

void WorkflowCanvas::rebuildPalette()
{
    while (m_paletteLayout->count() > 1) {
        QLayoutItem *item = m_paletteLayout->takeAt(0);
        if (item->widget())
            delete item->widget();
        delete item;
    }
    const QString mode = current() ? current()->mode : QStringLiteral("both");
    auto addHeading = [&](const QString &text) {
        auto *label = new QLabel(text, m_paletteLayout->parentWidget());
        label->setStyleSheet(QStringLiteral("color: %1; font-size: 10px; font-weight: 700; letter-spacing: 1px; background: transparent; border: none; margin-top: 6px;")
                                 .arg(m_palette.textMuted.name()));
        m_paletteLayout->insertWidget(m_paletteLayout->count() - 1, label);
    };
    auto accepts = [&](const QString &group) {
        return mode == QLatin1String("both") || group == QLatin1String("any") || group == mode;
    };
    bool dialogHeading = false;
    bool serviceHeading = false;
    bool anyHeading = false;
    QWidget *host = m_paletteLayout->parentWidget();
    for (const TypeSpec &spec : typeCatalog()) {
        if (!accepts(spec.group))
            continue;
        if (spec.group == QLatin1String("dialog") && !dialogHeading) {
            addHeading(QStringLiteral("ДИАЛОГ"));
            dialogHeading = true;
        }
        if (spec.group == QLatin1String("service") && !serviceHeading) {
            addHeading(QStringLiteral("СЕРВИСЫ"));
            serviceHeading = true;
        }
        if (spec.group == QLatin1String("any") && !anyHeading) {
            addHeading(QStringLiteral("ОБЩЕЕ"));
            anyHeading = true;
        }
        m_paletteLayout->insertWidget(m_paletteLayout->count() - 1,
                                      new PaletteChip(spec, QJsonObject(), spec.title, m_palette, host));
    }
    if (accepts(QStringLiteral("dialog")) && !m_agents.isEmpty()) {
        addHeading(QStringLiteral("АГЕНТЫ"));
        const TypeSpec *handoff = specFor(QStringLiteral("handoff"));
        for (const QString &agent : m_agents) {
            QJsonObject preset;
            preset.insert(QStringLiteral("agent"), agent);
            m_paletteLayout->insertWidget(m_paletteLayout->count() - 1,
                                          new PaletteChip(*handoff, preset, agent, m_palette, host));
        }
    }
    if (accepts(QStringLiteral("service")) && !m_plugins.isEmpty()) {
        addHeading(QStringLiteral("ПЛАГИНЫ"));
        const TypeSpec *plugin = specFor(QStringLiteral("plugin"));
        for (const QString &name : m_plugins) {
            QJsonObject preset;
            preset.insert(QStringLiteral("plugin"), name);
            m_paletteLayout->insertWidget(m_paletteLayout->count() - 1,
                                          new PaletteChip(*plugin, preset, name, m_palette, host));
        }
    }
}
