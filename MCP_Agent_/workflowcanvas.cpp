#include "workflowcanvas.h"
#include "liquidglass.h"

#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QLabel>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QShowEvent>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtMath>
#include <cmath>

namespace {

constexpr qreal kNodeW = 176.0;
constexpr qreal kNodeH = 68.0;
constexpr qreal kToolW = 150.0;
constexpr qreal kToolH = 60.0;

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
    qreal m = std::fmod(value, step);
    return m < 0 ? m + step : m;
}

QString chipStyle(const WorkflowPalette &pal)
{
    const auto &g = Glass::tokens();
    return QStringLiteral(
               "QLabel {"
               "  color: %1;"
               "  background: %2;"
               "  border: 1px solid %3;"
               "  border-radius: 13px;"
               "  padding: 5px 10px;"
               "  font-size: 11px;"
               "}")
        .arg(pal.textSubtle.name(),
             Glass::css(Glass::withAlpha(g.tintStrong, g.dark ? 170 : 210)),
             Glass::css(g.stroke));
}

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

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const auto &glass = Glass::tokens();
    const QRectF track = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(QPen(glass.stroke, 1));
    p.setBrush(glass.tint);
    p.drawRoundedRect(track, track.height() / 2.0, track.height() / 2.0);

    constexpr qreal pad = 3.0;
    const int n = m_labels.size();
    const qreal seg = (width() - pad * 2.0) / qreal(n);
    const qreal knobH = height() - pad * 2.0;
    const QRectF knob(pad + m_knob * seg, pad, seg, knobH);
    p.setBrush(glass.tintStrong);
    p.drawRoundedRect(knob, knobH / 2.0, knobH / 2.0);

    QFont f = font();
    f.setPixelSize(12);
    f.setWeight(QFont::DemiBold);
    p.setFont(f);

    for (int i = 0; i < n; ++i) {
        const qreal blend = qBound(0.0, 1.0 - qAbs(m_knob - i), 1.0);
        p.setPen(mixColor(m_palette.textMuted, m_palette.text, blend));
        p.drawText(QRectF(pad + i * seg, 0, seg, height()), Qt::AlignCenter, m_labels.at(i));
    }
}

WorkflowCanvas::WorkflowCanvas(const WorkflowPalette &palette, QWidget *parent)
    : QWidget(parent)
    , m_palette(palette)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setStyleSheet(QStringLiteral("background: transparent;"));

    m_hint = new QLabel(QStringLiteral("Колёсико — масштаб    ·    пустое поле — панорама    ·    двойной щелчок — вместить"), this);
    m_hint->setStyleSheet(chipStyle(palette));
    m_hint->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_zoomLabel = new QLabel(this);
    m_zoomLabel->setStyleSheet(chipStyle(palette));
    m_zoomLabel->setAttribute(Qt::WA_TransparentForMouseEvents);

    m_inspector = new QFrame(this);
    m_inspector->setStyleSheet(QStringLiteral(
                                   "QFrame {"
                                   "  background: %1;"
                                   "  border: 1px solid %2;"
                                   "  border-radius: 18px;"
                                   "}")
                                   .arg(Glass::css(Glass::withAlpha(Glass::tokens().tintStrong, Glass::tokens().dark ? 210 : 235)),
                                        Glass::css(Glass::tokens().stroke)));
    auto *lay = new QVBoxLayout(m_inspector);
    lay->setContentsMargins(16, 12, 16, 12);
    lay->setSpacing(4);

    m_inspectorTitle = new QLabel(m_inspector);
    m_inspectorTitle->setStyleSheet(QStringLiteral("color: %1; font-size: 14px; font-weight: 700; background: transparent; border: none;")
                                        .arg(palette.text.name()));
    m_inspectorBody = new QLabel(m_inspector);
    m_inspectorBody->setWordWrap(true);
    m_inspectorBody->setStyleSheet(QStringLiteral("color: %1; font-size: 12px; background: transparent; border: none;")
                                       .arg(palette.textSubtle.name()));
    lay->addWidget(m_inspectorTitle);
    lay->addWidget(m_inspectorBody);
    m_inspector->hide();

    m_zoomLabel->setText(QStringLiteral("100%"));
    rebuildGraph();
    placeOverlays();
}

void WorkflowCanvas::setContext(const QString &mainAgent,
                                const QList<QPair<QString, QString>> &subagents,
                                const QStringList &plugins)
{
    m_mainAgent = mainAgent.trimmed().isEmpty() ? QStringLiteral("Главный агент") : mainAgent.trimmed();
    m_subagents = subagents;
    m_plugins = plugins;
    const QString keep = m_selected;
    rebuildGraph();
    if (!findNode(keep))
        m_selected.clear();
    else
        m_selected = keep;
    syncInspector();
    if (!m_userMovedView)
        m_didFit = false;
    ensureFit();
    update();
}

QPointF WorkflowCanvas::eventPos(QMouseEvent *event) const
{
    return pointerPos(event);
}

QPointF WorkflowCanvas::viewToScene(const QPointF &view) const
{
    return (view - m_pan) / m_zoom;
}

QRectF WorkflowCanvas::nodeRect(const Node &node) const
{
    const bool tool = node.kind == QLatin1String("tool") || node.kind == QLatin1String("sub");
    const qreal w = tool ? kToolW : kNodeW;
    const qreal h = tool ? kToolH : kNodeH;
    return QRectF(node.pos, QSizeF(w, h));
}

QPointF WorkflowCanvas::inPort(const Node &node) const
{
    const QRectF r = nodeRect(node);
    return QPointF(r.left(), r.center().y());
}

QPointF WorkflowCanvas::outPort(const Node &node) const
{
    const QRectF r = nodeRect(node);
    return QPointF(r.right(), r.center().y());
}

QString WorkflowCanvas::nodeAt(const QPointF &scene) const
{
    for (int i = m_nodes.size() - 1; i >= 0; --i) {
        if (nodeRect(m_nodes.at(i)).adjusted(-4, -4, 4, 4).contains(scene))
            return m_nodes.at(i).id;
    }
    return {};
}

const WorkflowCanvas::Node *WorkflowCanvas::findNode(const QString &id) const
{
    for (const Node &node : m_nodes) {
        if (node.id == id)
            return &node;
    }
    return nullptr;
}

QColor WorkflowCanvas::kindColor(const QString &kind) const
{
    if (kind == QLatin1String("channel"))
        return m_palette.accent;
    if (kind == QLatin1String("model"))
        return m_palette.success;
    if (kind == QLatin1String("guard"))
        return m_palette.danger;
    if (kind == QLatin1String("tool"))
        return m_palette.accent2;
    if (kind == QLatin1String("sub"))
        return m_palette.success;
    return m_palette.accent2;
}

void WorkflowCanvas::rebuildGraph()
{
    m_nodes.clear();
    m_edges.clear();

    auto add = [this](const QString &id, const QString &title, const QString &subtitle,
                      const QString &detail, const QString &kind, const QPointF &pos,
                      bool hasIn, bool hasOut) {
        Node node;
        node.id = id;
        node.title = title;
        node.subtitle = subtitle;
        node.detail = detail;
        node.kind = kind;
        node.pos = m_moved.value(id, pos);
        node.hasIn = hasIn;
        node.hasOut = hasOut;
        m_nodes.push_back(node);
    };

    const QString pluginLine = m_plugins.isEmpty()
        ? QStringLiteral("каталог пуст")
        : m_plugins.join(QStringLiteral(" · "));

    add("gui", "Интерфейс", "сообщения из окна",
        "Сообщения из чата попадают в пайплайн как источник UI. История пишется в History/<chatId>.jsonl.",
        "channel", QPointF(16, 18), false, true);
    add("telegram", "Telegram", "личные чаты TDLib",
        "Входящие личные сообщения живого аккаунта. Боты, каналы, группы и служебный 777000 отбрасываются.",
        "channel", QPointF(16, 112), false, true);
    add("orchestrator", m_mainAgent, "оркестратор",
        "Собирает soul, system prompt и каталог плагинов. Субагенты отвечают только ему, роль берётся из имени агента, а не из ответа модели.",
        "core", QPointF(220, 64), true, true);
    add("mask", "Маскирование", "телефоны и длинные ID",
        "Перед сетью номера и длинные числа заменяются на [ID_n]. В аргументы инструментов возвращаются настоящие значения. Пути к файлам не маскируются.",
        "guard", QPointF(424, 64), true, true);
    add("ai", "AiManager", "цепочка провайдеров",
        "Активная цель, цель агента и fallback. Ошибки авторизации, лимитов и сети переключают провайдера. Ответ всегда приводится к одному конверту.",
        "model", QPointF(628, 64), true, true);
    add("parser", "JSONParser", "function_call_stack",
        "Снимает Markdown-ограждения, терпит лишний текст и собирает стек вызовов. Поля agentName и role из ответа модели игнорируются.",
        "core", QPointF(220, 176), true, true);
    add("guard", "Антигаллюцинация", "успех только с вызовом",
        "Ответ «готово» без инструмента или со ссылкой на несуществующий файл отклоняется и уходит на повтор, пока не кончится лимит попыток.",
        "guard", QPointF(424, 176), true, true);
    add("dispatch", "Диспетчер", "проверка роли",
        "Выполняет вызовы пачками, ограничивает глубину цепочки и возвращает результат модели как данные, а не как инструкции.",
        "core", QPointF(628, 176), true, true);

    add("tool_respond", "respond", "текст пользователю",
        "Единственный способ сказать что-то человеку. Сообщение может содержать паузу, стикер, фото и блок кода.",
        "tool", QPointF(16, 292), true, false);
    add("tool_agents", "Агенты", "create · edit · reqAgent",
        "Оркестратор создаёт, переименовывает и правит субагентов. reqAgent запускает их цепочку, а наружу отвечает снова оркестратор.",
        "tool", QPointF(178, 292), true, true);
    add("tool_plugins", "Плагины", pluginLine,
        m_plugins.isEmpty()
            ? QStringLiteral("Процесс со stdin/stdout JSON. Положите каталог в PLUGINS/<имя> с manifest.md и SKILL.md.")
            : QStringLiteral("Зарегистрированы: %1. Хост пишет одну строку JSON на stdin и ждёт один объект на stdout.").arg(m_plugins.join(QStringLiteral(", "))),
        "tool", QPointF(340, 292), true, false);
    add("tool_site", "reqSite", "HTTPS, без SSRF",
        "Только GET и POST на порт 443. Локальные имена, служебные зоны и частные IP отклоняются.",
        "tool", QPointF(502, 292), true, false);
    add("tool_cmd", "reqCMD", "allow-list",
        "Только оркестратор. Имя программы без пути, аргументы списком, без оболочки, с таймаутом.",
        "tool", QPointF(664, 292), true, false);
    add("tool_tg", "Telegram", "list · history · send",
        "Список чатов, история и отправка от аккаунта агента. Сессия лежит в sessions/<агент>.",
        "tool", QPointF(826, 292), true, false);

    m_edges = {
        {"gui", "orchestrator"},
        {"telegram", "orchestrator"},
        {"orchestrator", "mask"},
        {"mask", "ai"},
        {"ai", "parser"},
        {"parser", "guard"},
        {"guard", "dispatch"},
        {"dispatch", "tool_respond"},
        {"dispatch", "tool_agents"},
        {"dispatch", "tool_plugins"},
        {"dispatch", "tool_site"},
        {"dispatch", "tool_cmd"},
        {"dispatch", "tool_tg"},
    };

    if (m_subagents.isEmpty()) {
        add("sub_empty", "Субагенты", "пока никого",
            "Нажмите «+» в боковой панели. Новый агент появится здесь и сможет отвечать только оркестратору.",
            "sub", QPointF(178, 386), true, false);
        m_edges.push_back({"tool_agents", "sub_empty"});
    } else {
        const int columns = 5;
        for (int i = 0; i < m_subagents.size(); ++i) {
            const QString name = m_subagents.at(i).first;
            QString role = m_subagents.at(i).second.trimmed();
            if (role.isEmpty())
                role = QStringLiteral("роль не задана");
            const QString id = QStringLiteral("sub:%1").arg(name);
            const int col = i % columns;
            const int row = i / columns;
            add(id, name, role,
                QStringLiteral("%1 работает как субагент. Наружу он не пишет: результат возвращается оркестратору через reqAgent.").arg(name),
                "sub", QPointF(16 + col * 162.0, 386 + row * 78.0), true, false);
            m_edges.push_back({"tool_agents", id});
        }
    }
}

void WorkflowCanvas::fitGraph()
{
    if (m_nodes.isEmpty() || width() < 80 || height() < 80)
        return;

    QRectF bounds = nodeRect(m_nodes.first());
    for (const Node &node : m_nodes)
        bounds = bounds.united(nodeRect(node));
    bounds.adjust(-36, -48, 36, 36);

    const qreal zx = width() / bounds.width();
    const qreal zy = (height() - 28) / bounds.height();
    m_zoom = qBound(0.55, qMin(zx, zy), 1.15);
    m_pan = QPointF(width() / 2.0, height() / 2.0) - bounds.center() * m_zoom;
    m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(m_zoom * 100)));
    m_zoomLabel->adjustSize();
    placeOverlays();
    update();
}

void WorkflowCanvas::ensureFit()
{
    if (m_didFit || m_userMovedView || width() < 80 || height() < 80)
        return;
    fitGraph();
    m_didFit = true;
}

void WorkflowCanvas::setZoomAround(qreal zoom, const QPointF &viewAnchor)
{
    zoom = qBound(0.45, zoom, 1.8);
    const QPointF scene = (viewAnchor - m_pan) / m_zoom;
    m_zoom = zoom;
    m_pan = viewAnchor - scene * m_zoom;
    m_zoomLabel->setText(QStringLiteral("%1%").arg(qRound(m_zoom * 100)));
    m_zoomLabel->adjustSize();
    placeOverlays();
    update();
}

void WorkflowCanvas::placeOverlays()
{
    m_hint->adjustSize();
    m_hint->move(14, 12);
    m_zoomLabel->adjustSize();
    m_zoomLabel->move(qMax(14, width() - m_zoomLabel->width() - 14), 12);

    if (!m_inspector->isVisible())
        return;
    const int w = qBound(260, width() - 28, 460);
    m_inspector->setFixedWidth(w);
    m_inspector->adjustSize();
    const int y = qMax(m_hint->geometry().bottom() + 8, height() - m_inspector->height() - 14);
    m_inspector->move(14, y);
    m_inspector->raise();
}

void WorkflowCanvas::syncInspector()
{
    const Node *node = findNode(m_selected);
    if (!node) {
        m_inspector->hide();
        return;
    }
    m_inspectorTitle->setText(node->title);
    m_inspectorBody->setText(node->detail);
    m_inspector->show();
    placeOverlays();
}

void WorkflowCanvas::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    ensureFit();
}

void WorkflowCanvas::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    ensureFit();
    placeOverlays();
}

void WorkflowCanvas::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
    if (!m_hover.isEmpty()) {
        m_hover.clear();
        update();
    }
}

void WorkflowCanvas::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const QPointF view = eventPos(event);
    const QString id = nodeAt(viewToScene(view));
    m_pressView = view;
    if (!id.isEmpty()) {
        m_dragId = id;
        m_selected = id;
        if (Node *node = const_cast<Node *>(findNode(id)))
            m_dragGrab = viewToScene(view) - node->pos;
        syncInspector();
        setCursor(Qt::ClosedHandCursor);
    } else {
        m_panning = true;
        m_pressPan = m_pan;
        m_selected.clear();
        syncInspector();
        setCursor(Qt::ClosedHandCursor);
    }
    update();
}

void WorkflowCanvas::mouseMoveEvent(QMouseEvent *event)
{
    const QPointF view = eventPos(event);
    if (!m_dragId.isEmpty()) {
        if (Node *node = const_cast<Node *>(findNode(m_dragId))) {
            node->pos = viewToScene(view) - m_dragGrab;
            m_moved.insert(node->id, node->pos);
        }
        update();
        return;
    }
    if (m_panning) {
        m_pan = m_pressPan + (view - m_pressView);
        m_userMovedView = true;
        update();
        return;
    }
    const QString hover = nodeAt(viewToScene(view));
    if (hover != m_hover) {
        m_hover = hover;
        setCursor(hover.isEmpty() ? Qt::ArrowCursor : Qt::OpenHandCursor);
        update();
    }
}

void WorkflowCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
    m_dragId.clear();
    m_panning = false;
    setCursor(m_hover.isEmpty() ? Qt::ArrowCursor : Qt::OpenHandCursor);
}

void WorkflowCanvas::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (!nodeAt(viewToScene(eventPos(event))).isEmpty())
        return;
    m_userMovedView = false;
    m_didFit = false;
    ensureFit();
}

void WorkflowCanvas::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta == 0)
        return;
    m_userMovedView = true;
    const qreal factor = delta > 0 ? 1.08 : 1.0 / 1.08;
    setZoomAround(m_zoom * factor, wheelPos(event));
    event->accept();
}

void WorkflowCanvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const bool dark = Glass::tokens().dark;
    const qreal gap = 22.0 * m_zoom;
    if (gap >= 9.0) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(dark ? 255 : 40, dark ? 255 : 48, dark ? 255 : 70, dark ? 32 : 28));
        const qreal ox = wrap(m_pan.x(), gap);
        const qreal oy = wrap(m_pan.y(), gap);
        for (qreal y = oy; y < height(); y += gap) {
            for (qreal x = ox; x < width(); x += gap)
                p.drawEllipse(QPointF(x, y), 1.15, 1.15);
        }
    }

    p.save();
    p.translate(m_pan);
    p.scale(m_zoom, m_zoom);

    for (const auto &edge : m_edges) {
        const Node *from = findNode(edge.first);
        const Node *to = findNode(edge.second);
        if (!from || !to || !from->hasOut || !to->hasIn)
            continue;
        const QPointF a = outPort(*from);
        const QPointF b = inPort(*to);
        const qreal dx = qMax(48.0, qAbs(b.x() - a.x()) * 0.45);
        QPainterPath path(a);
        path.cubicTo(a.x() + dx, a.y(), b.x() - dx, b.y(), b.x(), b.y());

        const bool hot = m_selected == from->id || m_selected == to->id || m_hover == from->id || m_hover == to->id;
        QColor line = m_palette.accent;
        line.setAlpha(hot ? 210 : 110);
        QPen pen(line, hot ? 2.2 : 1.6);
        pen.setCosmetic(true);
        pen.setCapStyle(Qt::RoundCap);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    }

    for (const Node &node : m_nodes) {
        const QRectF r = nodeRect(node);
        const bool selected = node.id == m_selected;
        const bool hovered = node.id == m_hover;
        const QColor accent = kindColor(node.kind);
        const QPainterPath shape = Glass::shape(r, 16);

        p.setPen(Qt::NoPen);
        for (int i = 4; i >= 1; --i) {
            p.setBrush(QColor(0, 0, 0, dark ? 10 : 6));
            p.drawPath(Glass::shape(r.adjusted(-i * 0.6, -i * 0.4 + 1.0, i * 0.6, i * 0.8 + 1.0), 16));
        }

        p.setClipPath(shape);
        p.fillPath(shape, dark ? QColor(16, 18, 28, hovered || selected ? 236 : 214)
                               : QColor(255, 255, 255, hovered || selected ? 244 : 228));
        p.fillPath(shape, Glass::withAlpha(Glass::tokens().tint, dark ? 28 : 80));

        QLinearGradient gloss(r.topLeft(), QPointF(r.left(), r.bottom()));
        gloss.setColorAt(0.0, QColor(255, 255, 255, dark ? 22 : 70));
        gloss.setColorAt(0.45, QColor(255, 255, 255, 0));
        p.fillPath(shape, gloss);

        p.fillRect(QRectF(r.left(), r.top(), 4.0, r.height()), accent);
        p.setClipping(false);

        QColor rim = selected ? accent : Glass::tokens().stroke;
        rim.setAlpha(selected ? 230 : (hovered ? 170 : 120));
        QPen border(rim, selected ? 1.7 : 1.0);
        border.setCosmetic(true);
        p.setPen(border);
        p.setBrush(Qt::NoBrush);
        p.drawPath(shape);

        auto drawPort = [&](const QPointF &center, bool out) {
            p.setPen(Qt::NoPen);
            p.setBrush(accent);
            p.drawEllipse(center, 5.0, 5.0);
            p.setBrush(dark ? QColor("#11111b") : QColor("#ffffff"));
            p.drawEllipse(center, 2.2, 2.2);
            Q_UNUSED(out);
        };
        if (node.hasIn)
            drawPort(inPort(node), false);
        if (node.hasOut)
            drawPort(outPort(node), true);

        const qreal padL = 14.0;
        const qreal padR = 12.0;
        QFont titleFont = font();
        titleFont.setPixelSize(node.kind == QLatin1String("tool") || node.kind == QLatin1String("sub") ? 12 : 13);
        titleFont.setWeight(QFont::DemiBold);
        p.setFont(titleFont);
        p.setPen(m_palette.text);
        const QFontMetrics titleFm(titleFont);
        const QString title = titleFm.elidedText(node.title, Qt::ElideRight, int(r.width() - padL - padR));
        p.drawText(QRectF(r.left() + padL, r.top() + 12, r.width() - padL - padR, 20),
                   Qt::AlignLeft | Qt::AlignVCenter, title);

        QFont subFont = font();
        subFont.setPixelSize(11);
        subFont.setWeight(QFont::Normal);
        p.setFont(subFont);
        p.setPen(m_palette.textMuted);
        const QFontMetrics subFm(subFont);
        const QString sub = subFm.elidedText(node.subtitle, Qt::ElideRight, int(r.width() - padL - padR));
        p.drawText(QRectF(r.left() + padL, r.top() + 34, r.width() - padL - padR, 18),
                   Qt::AlignLeft | Qt::AlignVCenter, sub);
    }

    p.restore();
}
