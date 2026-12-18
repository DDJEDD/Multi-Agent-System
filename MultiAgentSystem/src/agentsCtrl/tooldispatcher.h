#ifndef TOOLDISPATCHER_H
#define TOOLDISPATCHER_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <functional>
#include "agentconstants.h"
#include "../core/appconfig.h"

class ChatStateStore;
class SkillManager;
class ToolChain;
class ToolDispatcher;


struct ToolContext {
    QString function;
    QString caller;
    QVariantMap args;
    QString role;
    qint64 chatId = 0;
    MessageSource source{};
    ToolDispatcher *dispatcher = nullptr;

    bool isOrchestrator() const { return role == Constants::RoleOrchestrator; }

    QString str(const QString &camel, const QString &snake = QString(),
                const QString &def = QString()) const;

    void result(const QString &label, const QString &text) const;
    void ok(const QString &label, const QString &msg) const;
    void fail(const QString &label, const QString &msg) const;
    void thinking(const QString &type, const QString &message) const;
};


class ToolDispatcher : public QObject
{
    Q_OBJECT
public:
    using Handler = std::function<void(const ToolContext &)>;

    ToolDispatcher(ToolChain *chain, ChatStateStore *state, SkillManager *skills,
                   QObject *parent = nullptr);

    void registerTool(const QString &name, Handler handler, bool orchestratorOnly = false);

    void setPluginHandler(Handler handler) { m_pluginHandler = std::move(handler); }

    void execute(const QString &functionName, const QString &caller, const QVariantMap &args,
                 const QString &role, qint64 chatId, MessageSource source);

    ToolChain *chain() const { return m_chain; }

signals:
    void thinkingContext(const QString &type, const QString &message);
    void messagesReady(const QVariantMap &args, qint64 chatId, const QString &caller,
                       MessageSource source);

private:
    struct Entry {
        Handler handler;
        bool orchestratorOnly = false;
    };

    ToolChain *m_chain;
    ChatStateStore *m_state;
    SkillManager *m_skills;
    QHash<QString, Entry> m_tools;
    Handler m_pluginHandler;
};

#endif // TOOLDISPATCHER_H
