#ifndef AGENTS_H
#define AGENTS_H

#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <functional>
#include "agentconstants.h"
#include "../core/appconfig.h"
#include "../core/cronworker.h"     // CronJob
#include "../core/phonenumber.h"    // MaskTable

class AiManager;
class SkillManager;
class AgentRepository;
class ChatStateStore;
class PromptBuilder;
class ToolChain;
class ToolDispatcher;
class CoreTools;
class CmdTool;
class SiteTool;
class CronTools;
class PluginRunner;
class TelegramAccountClient;
class TelegramTools;
struct ToolContext;
class agents : public QObject
{
    Q_OBJECT
public:
    explicit agents(QObject *parent = nullptr);

    void reqAgent(const QString &userText, qint64 chatId, const QString &agentName,
                  MessageSource source, int retryCount = 0,
                  const QByteArray &imageData = QByteArray());

    void reloadAi();
    void setAiKey(const QString &) { reloadAi(); }
    void setAiToken(const QString &) { reloadAi(); }
    void setAiModel(const QString &model);
    void SetkAiMaxTokens(int tokenum);


    static bool isValidName(const QString &name);
    QStringList listAgents() const;
    void createAgent(const QString &name, const QString &purpose);
    bool deleteAgent(const QString &name);
    void changeAgentName(const QString &oldName, const QString &newName);
    QString getAgentPath(const QString &agentName) const;
    void editFile(const QString &agentName, const QString &content, const QString &fileToEdit);
    QString getFile(const QString &agentName, const QString &fileToGet) const;
    QString getFullPrompt(const QString &agentName) const;

signals:
    void requestSendMessagesDelayed(qint64 chatId, const QList<DelayedMessage> &messages);
    void requestThinkingContext(const QString &type, const QString &message);
    void requestSendPhoto(qint64 chatId, const QString &photoUrl, const QString &caption);
    void requestSendSticker(qint64 chatId, const QString &stickerId);
    void requestError(const QString &ErrorType, const QString &ErrorMsg);
    void requestMessageToUI(const QList<DelayedMessage> &messages);
    void requestSendMessagesToUIDelayed(qint64 chatId, const QList<DelayedMessage> delayedMsgs);

private:

    void sendRequest(const QString &userText, qint64 chatId, const QString &agentName,
                     MessageSource source, int retryCount, const QByteArray &imageData);
    bool RetryReq(const QJsonObject &response, int retryCount, const QString &userText,
                  qint64 chatId, const QString &agentName, MessageSource source,
                  const QByteArray &imageData);
    void checkreq(const QJsonObject &response, qint64 chatId, const MaskTable &table,
                  MessageSource source, const QString &agentName);
    void handleMessagesPayload(const QVariantMap &args, qint64 chatId,
                               const QString &callerAgentName, const QString &userText,
                               MessageSource source);
    void onCronJobDue(const CronJob &j);

    void deliver(qint64 chatId, MessageSource src, const QList<DelayedMessage> &msgs);
    void reportError(const QString &type, const QString &msg, qint64 chatId, MessageSource src);


    TelegramAccountClient *tgClientFor(const QString &agentName);
    void dropTgClient(const QString &agentName);
    void startTelegramListening();
    void registerTelegramTools();
    void withTelegram(const ToolContext &c, std::function<void(TelegramAccountClient *)> action);
    void tgHistory(const ToolContext &c);
    void tgChatList(const ToolContext &c);
    void tgSend(const ToolContext &c);

    AiManager *m_ai = nullptr;
    phonenumber *m_phone = nullptr;
    SkillManager *m_skills = nullptr;
    CronWorker *m_cron = nullptr;

    AgentRepository *m_repo = nullptr;
    ChatStateStore *m_state = nullptr;
    PromptBuilder *m_prompt = nullptr;
    ToolChain *m_chain = nullptr;
    ToolDispatcher *m_dispatcher = nullptr;

    CoreTools *m_core = nullptr;
    CmdTool *m_cmd = nullptr;
    SiteTool *m_site = nullptr;
    CronTools *m_cronTools = nullptr;
    PluginRunner *m_plugins = nullptr;
    TelegramTools *m_tg = nullptr;

    QHash<QString, TelegramAccountClient *> m_tgClients;
};

#endif // AGENTS_H