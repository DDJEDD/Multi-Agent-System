#ifndef CORETOOLS_H
#define CORETOOLS_H

#include <QObject>

class AgentRepository;
class ChatStateStore;
class SkillManager;
class ToolChain;
class ToolDispatcher;
struct ToolContext;

// Базовые инструменты ядра: управление агентами, инструкция плагина, делегирование.
class CoreTools : public QObject
{
    Q_OBJECT
public:
    CoreTools(AgentRepository *repo, ChatStateStore *state, SkillManager *skills,
              ToolChain *chain, QObject *parent = nullptr);

    void registerTo(ToolDispatcher &dispatcher);

private:
    void createAgent(const ToolContext &c);
    void deleteAgent(const ToolContext &c);
    void changeAgentName(const ToolContext &c);
    void editFile(const ToolContext &c);
    void getFile(const ToolContext &c);
    void getPluginSkill(const ToolContext &c);
    void reqAgent(const ToolContext &c);

    AgentRepository *m_repo;
    ChatStateStore *m_state;
    SkillManager *m_skills;
    ToolChain *m_chain;
};

#endif // CORETOOLS_H
