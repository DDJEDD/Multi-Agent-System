#include "coretools.h"
#include "../agentsCtrl/agentsrepository.h"
#include "../agentsCtrl/chatstatestore.h"
#include "../core/skillmanager.h"
#include "../agentsCtrl/toolchain.h"
#include "../agentsCtrl/tooldispatcher.h"
#include <QDebug>

CoreTools::CoreTools(AgentRepository *repo, ChatStateStore *state, SkillManager *skills,
                     ToolChain *chain, QObject *parent)
    : QObject(parent), m_repo(repo), m_state(state), m_skills(skills), m_chain(chain)
{
}

void CoreTools::registerTo(ToolDispatcher &d)
{
    d.registerTool("createAgent", [this](const ToolContext &c) { createAgent(c); }, true);
    d.registerTool("deleteAgent", [this](const ToolContext &c) { deleteAgent(c); }, true);
    d.registerTool("changeAgentName", [this](const ToolContext &c) { changeAgentName(c); }, true);
    d.registerTool("editFile", [this](const ToolContext &c) { editFile(c); }, true);
    d.registerTool("getFile", [this](const ToolContext &c) { getFile(c); }, true);
    d.registerTool("getPluginSkill", [this](const ToolContext &c) { getPluginSkill(c); });
    d.registerTool("reqAgent", [this](const ToolContext &c) { reqAgent(c); });
}


void CoreTools::createAgent(const ToolContext &c)
{
    const QString target = c.str("agentName", "agent_name");
    const QString purpose = c.str("purpose");

    if (!AgentRepository::isValidName(target))
        return c.fail("createAgent", "имя агента не указано или недопустимо: '" + target + "'");
    if (m_repo->exists(target))
        return c.fail("createAgent", "агент уже существует: " + target);

    c.thinking("agentCreate", "[Agents] Создание агента: " + target + " | Цель: " + purpose);

    if (!m_repo->create(target, purpose))
        return c.fail("createAgent", "не удалось создать агента " + target);

    c.ok("createAgent", "агент '" + target
                            + "' создан. Файлы system_prompt, soul, min_info пока содержат только заготовки.");
}

void CoreTools::deleteAgent(const ToolContext &c)
{
    const QString target = c.str("agentName", "agent_name");
    if (target.isEmpty())
        return c.fail("deleteAgent", "имя агента не указано");

    c.thinking("deleteAgent", "[Agents] Удаление агента: " + target);

    if (!m_repo->remove(target))
        return c.fail("deleteAgent", "не удалось удалить агента " + target);
    c.ok("deleteAgent", "агент '" + target + "' удалён");
}

void CoreTools::changeAgentName(const ToolContext &c)
{
    const QString oldName = c.str("oldName", "old_name");
    const QString newName = c.str("newName", "new_name");

    if (oldName.isEmpty() || newName.isEmpty())
        return c.fail("changeAgentName", "старое или новое имя не указано");

    c.thinking("changeAgentName", "[Agents] Переименование агента с " + oldName + " на " + newName);

    if (!m_repo->rename(oldName, newName))
        return c.fail("changeAgentName",
                      "переименование не выполнено (имя недопустимо, занято или агент не найден)");
    c.ok("changeAgentName", "агент '" + oldName + "' переименован в '" + newName + "'");
}

void CoreTools::editFile(const ToolContext &c)
{
    const QString target = c.str("agentName", "agent_name", c.caller);
    const QString file = c.str("fileToEdit", "file_to_edit");
    const QString content = c.args.value("content").toString();   // без trim: это содержимое файла

    if (!AgentRepository::isValidName(target) || !m_repo->exists(target))
        return c.fail("editFile", "агент не найден: " + target);
    if (!AgentRepository::agentFiles().contains(file))
        return c.fail("editFile", "недопустимый файл '" + file + "'. Допустимы: "
                                      + AgentRepository::agentFiles().join(", "));

    c.thinking("editFile", "[Agents] Изменение файла " + file + " у агента: " + target);

    if (!m_repo->writeFile(target, file, content))
        return c.fail("editFile", "не удалось записать файл " + file);
    c.ok("editFile", "файл " + file + " агента '" + target + "' перезаписан");
}

void CoreTools::getFile(const ToolContext &c)
{
    const QString target = c.str("agentName", "agent_name", c.caller);
    const QString file = c.str("fileToGet", "file_to_get");

    if (!AgentRepository::isValidName(target) || !AgentRepository::agentFiles().contains(file))
        return c.fail("getFile", "недопустимый агент или имя файла");

    const QString content = m_repo->readFile(target, file);
    c.result("getFile " + target + "/" + file,
             content.isEmpty() ? QStringLiteral("(файл пуст или не найден)") : content);
}

// ---------------------------------------------------------------------------
// плагины
// ---------------------------------------------------------------------------

void CoreTools::getPluginSkill(const ToolContext &c)
{
    const QString plugin = c.str("pluginName", "plugin_name");
    if (plugin.isEmpty())
        return c.fail("getPluginSkill", "имя плагина не указано");

    c.thinking("getPluginSkill", "[Agents] Запрос инструкции для плагина: " + plugin);

    const QString skill = m_skills->getSkilsFile(plugin);
    if (skill.isEmpty())
        return c.fail("getPluginSkill",
                      QString("плагин '%1' не найден или у него нет файла SKILL.").arg(plugin));

    m_chain->deliver(QString("[ИНСТРУКЦИЯ ПЛАГИНА '%1']\n%2\n\n"
                             "Инструкция получена. Теперь вызови функцию этого плагина для исходного запроса "
                             "(getPluginSkill повторно не вызывай, respond между вызовами не используй).")
                         .arg(plugin, skill),
                     c.chatId, c.caller, c.source);
}


void CoreTools::reqAgent(const ToolContext &c)
{
    const bool isOrch = c.isOrchestrator();
    const QString target = c.str("agentName", "agent_name", c.caller);

    if (!isOrch && target != Constants::kMainAgentName) {
        qWarning() << "[CoreTools] Ошибка безопасности: субагент" << c.caller
                   << "пытается вызвать другого субагента (" << target
                   << "). Разрешено вызывать только главного агента!";
        return c.fail("reqAgent", "субагент может вызывать только главного агента");
    }
    if (target.isEmpty() || target == c.caller)
        return c.fail("reqAgent", "агент не указан или вызывает сам себя");
    if (!m_repo->exists(target))
        return c.fail("reqAgent", "агент не найден: " + target);

    const QString prompt = c.str("prompt");
    if (prompt.isEmpty())
        return c.fail("reqAgent", "пустой prompt");

    const QByteArray imageData = QByteArray::fromBase64(c.str("photoB64", "photo_b64").toLatin1());

    qint64 targetChat = c.chatId;
    if (isOrch) {
        const qint64 requested = c.args.value("chatId", c.args.value("chat_id")).toLongLong();
        if (requested != 0)
            targetChat = requested;
    }

    m_chain->resetAgent(targetChat, target);

    QString fullPrompt = prompt;
    if (isOrch) {
        m_chain->setDelegated(targetChat, target, true);
    } else {
        m_chain->setDelegated(targetChat, target, false);
        const QString code = c.str("code");
        fullPrompt = QString("[РЕЗУЛЬТАТ ПОДАГЕНТА: %1]\n%2").arg(c.caller, prompt);
        if (!code.isEmpty()) {
            m_state->setPendingCode(targetChat, code);
            fullPrompt += "\n\n```\n" + code + "\n```";
        }
        fullPrompt += "\n\nПерешли результат пользователю через respond. "
                      "Код будет приложен автоматически, в поле code его копировать не нужно.";
    }

    m_chain->continueChain(fullPrompt, targetChat, target, c.source, imageData);

    if (!isOrch) {
        // Субагент отработал: его дальнейшие результаты игнорируются
        m_chain->finishAgent(c.chatId, c.caller);
        return;
    }

    c.ok("reqAgent", "задача передана агенту '" + target + "'. Его ответ придёт отдельно.");
}
