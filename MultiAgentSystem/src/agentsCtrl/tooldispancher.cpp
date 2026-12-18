#include "tooldispatcher.h"
#include "chatstatestore.h"
#include "../core/skillmanager.h"
#include "toolchain.h"
#include <QDebug>


QString ToolContext::str(const QString &camel, const QString &snake, const QString &def) const
{
    const QVariant fallback = snake.isEmpty() ? QVariant(def) : args.value(snake, def);
    return args.value(camel, fallback).toString().trimmed();
}

void ToolContext::result(const QString &label, const QString &text) const
{
    dispatcher->chain()->toolResult(label, text, chatId, caller, source);
}

void ToolContext::ok(const QString &label, const QString &msg) const
{
    result(label, "OK: " + msg);
}

void ToolContext::fail(const QString &label, const QString &msg) const
{
    result(label, "ERROR: " + msg);
}

void ToolContext::thinking(const QString &type, const QString &message) const
{
    emit dispatcher->thinkingContext(type, message);
}


ToolDispatcher::ToolDispatcher(ToolChain *chain, ChatStateStore *state, SkillManager *skills,
                               QObject *parent)
    : QObject(parent), m_chain(chain), m_state(state), m_skills(skills)
{
    registerTool("respond", [](const ToolContext &) {});
}

void ToolDispatcher::registerTool(const QString &name, Handler handler, bool orchestratorOnly)
{
    if (m_tools.contains(name))
        qWarning() << "[ToolDispatcher] функция зарегистрирована повторно, заменяю:" << name;
    m_tools.insert(name, Entry{std::move(handler), orchestratorOnly});
}

void ToolDispatcher::execute(const QString &functionName, const QString &caller,
                             const QVariantMap &args, const QString &role,
                             qint64 chatId, MessageSource source)
{
    ToolContext ctx;
    ctx.function = functionName;
    ctx.caller = caller;
    ctx.args = args;
    ctx.role = role;
    ctx.chatId = chatId;
    ctx.source = source;
    ctx.dispatcher = this;

    emit thinkingContext("executeCall",
                         "[Agents] Вызов функции: " + functionName + " от агента: " + caller);

    if (functionName != "respond" && functionName != "getPluginSkill")
        m_state->logAction(chatId, functionName, args);

    const auto it = m_tools.constFind(functionName);
    if (it != m_tools.constEnd()) {
        if (it->orchestratorOnly && !ctx.isOrchestrator())
            ctx.fail(functionName, "функция доступна только главному агенту");
        else
            it->handler(ctx);
    } else if (m_pluginHandler && m_skills->hasFunction(functionName)) {
        emit thinkingContext("plugin", "[Agents] Плагин: " + m_skills->getPluginForFunction(functionName)
                                           + " | функция: " + functionName);
        m_pluginHandler(ctx);
    } else {
        qWarning() << "[ToolDispatcher] Неизвестная функция" << functionName;
        ctx.result("error", "ERROR: неизвестная функция '" + functionName
                                + "' или она недоступна для роли " + role
                                + ". Используй только функции из своего списка и справки.");
    }

    emit messagesReady(args, chatId, caller, source);
}
