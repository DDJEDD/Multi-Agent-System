#ifndef CRONTOOLS_H
#define CRONTOOLS_H

#include <QObject>

class AgentRepository;
class CronWorker;
class ToolDispatcher;
struct ToolContext;

// Функции cronAdd / cronList / cronRemove поверх CronWorker.
class CronTools : public QObject
{
    Q_OBJECT
public:
    CronTools(CronWorker *cron, AgentRepository *repo, QObject *parent = nullptr);
    void registerTo(ToolDispatcher &dispatcher);

private:
    void add(const ToolContext &c);
    void list(const ToolContext &c);
    void remove(const ToolContext &c);

    CronWorker *m_cron;
    AgentRepository *m_repo;
};

#endif // CRONTOOLS_H
