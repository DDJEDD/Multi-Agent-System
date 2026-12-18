#include "crontools.h"
#include "../agentsCtrl/agentsrepository.h"
#include "../agentsCtrl/tooldispatcher.h"
#include "../core/appconfig.h"
#include "../core/cronworker.h"
#include <QDateTime>

static QString normalizeCronExpr(const QString &in)
{
    QStringList f = in.simplified().split(' ', Qt::SkipEmptyParts);
    if (f.size() == 5)
        f.prepend(QStringLiteral("0"));
    return f.join(' ');
}

CronTools::CronTools(CronWorker *cron, AgentRepository *repo, QObject *parent)
    : QObject(parent), m_cron(cron), m_repo(repo)
{
}

void CronTools::registerTo(ToolDispatcher &d)
{
    d.registerTool("cronAdd", [this](const ToolContext &c) { add(c); }, true);
    d.registerTool("cronList", [this](const ToolContext &c) { list(c); }, true);
    d.registerTool("cronRemove", [this](const ToolContext &c) { remove(c); }, true);
}

void CronTools::add(const ToolContext &c)
{
    const QString expr = normalizeCronExpr(c.str("expr"));
    const QString prompt = c.str("prompt");
    const QString target = c.str("agentName", "agent_name", c.caller);
    const int maxPrompt = AppConfig::instance().cronMaxPromptChars();

    if (expr.isEmpty() || prompt.isEmpty())
        return c.fail("cron", "нужны expr и prompt");
    if (prompt.size() > maxPrompt)
        return c.fail("cron", QString("prompt длиннее %1 символов").arg(maxPrompt));
    if (!m_repo->exists(target))
        return c.fail("cron", "агент не найден: " + target);

    const auto r = m_cron->addJob(expr, prompt, target, c.chatId, c.source,
                                  c.args.value("once").toBool());
    if (!r.ok)
        return c.fail("cron", r.message);

    c.ok("cronAdd", QString("задача %1 создана, ближайший запуск: %2")
                        .arg(r.id, QDateTime::fromSecsSinceEpoch(r.firstRun)
                                       .toString("dd.MM.yyyy HH:mm:ss")));
}

void CronTools::list(const ToolContext &c)
{
    QStringList lines;
    for (const CronJob &j : m_cron->jobsForChat(c.chatId)) {
        lines << QString("%1 | %2 | агент: %3 | след. запуск: %4%5 | %6")
                     .arg(j.id, j.expr, j.agentName,
                          QDateTime::fromSecsSinceEpoch(j.nextRun).toString("dd.MM HH:mm:ss"),
                          j.once ? " (однократно)" : "", j.prompt.left(80));
    }
    c.result("cronList", lines.isEmpty() ? QStringLiteral("(задач нет)") : lines.join("\n"));
}

void CronTools::remove(const ToolContext &c)
{
    const QString id = c.str("id");
    if (!m_cron->deleteCronJob(id, c.chatId))
        return c.fail("cron", "задача не найдена в этом чате: " + id);
    c.ok("cronRemove", "задача " + id + " удалена");
}
