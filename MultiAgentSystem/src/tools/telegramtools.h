#ifndef TELEGRAMTOOLS_H
#define TELEGRAMTOOLS_H

#include "../agentsCtrl/tooldispatcher.h"   // ToolContext, ToolDispatcher
#include <QHash>
#include <QObject>
#include <QStringList>
#include <functional>

class TelegramAccountClient;


class TelegramTools : public QObject
{
    Q_OBJECT
public:
    explicit TelegramTools(QObject *parent = nullptr);

    void registerTo(ToolDispatcher &d);

    void start(const QStringList &agentNames);

    void dropClient(const QString &agentName);

signals:
    void incoming(const QString &agentName, qint64 chatId, const QString &prompt);

private:
    TelegramAccountClient *clientFor(const QString &agentName);
    void onUserMessage(const QString &agentName, qint64 tgChatId, qint64 userId, const QString &text);

    void withClient(const ToolContext &c, std::function<void(TelegramAccountClient *)> action);

    void history(const ToolContext &c);
    void chatList(const ToolContext &c);
    void send(const ToolContext &c);

    QHash<QString, TelegramAccountClient *> m_clients;
};

#endif // TELEGRAMTOOLS_H
