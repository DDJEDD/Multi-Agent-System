#ifndef TGBOT_H
#define TGBOT_H

#include <QHash>
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QQueue>
#include <QSet>
#include <QString>
#include <functional>

#include "../agentsCtrl/agents.h"   // agents, DelayedMessage, MessageSource

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

// Telegram Bot API адаптер: входящие -> agents::reqAgent, исходящие <- agents::requestSendMessagesDelayed.
class TgBot : public QObject
{
    Q_OBJECT
public:
    explicit TgBot(agents *ag, QObject *parent = nullptr);
    void setToken(const QString &token);

private:
    using Done = std::function<void()>;
    using Run = std::function<void(Done)>;
    using ApiCb = std::function<void(const QJsonObject &)>;

    struct Task { int delayMs = 0; Run run; };
    struct ChatQueue { QQueue<Task> tasks; bool busy = false; };
    struct Typing { QTimer *timer = nullptr; int ticks = 0; };

    // --- вход ---
    void poll();
    void handleMessage(const QJsonObject &msg);
    void downloadFile(const QString &fileId, std::function<void(const QByteArray &)> cb);

    // --- выход: очередь на чат, задачи идут строго по одной ---
    void sendMessagesDelayed(qint64 chatId, const QList<DelayedMessage> &messages);
    void sendText(qint64 chatId, const QString &text);
    void enqueue(qint64 chatId, int delayMs, Run run);
    void pump(qint64 chatId);

    void sendChunk(qint64 chatId, const QString &html, const QString &plain, Done done);
    void sendSticker(qint64 chatId, const QString &stickerId, Done done);
    void sendMedia(qint64 chatId, const QString &ref, const QString &caption, Done done);

    void startTyping(qint64 chatId);
    void stopTyping(qint64 chatId);
    void sendChatAction(qint64 chatId);

    // --- HTTP ---
    QUrl apiUrl(const QString &method) const;
    void call(const QString &method, const QJsonObject &body, ApiCb cb,
              int timeoutMs = 20000, int attempt = 0);
    void upload(const QString &method, const QString &field, const QString &path,
                const QMap<QString, QString> &params, ApiCb cb);
    void watch(QNetworkReply *reply, ApiCb cb);
    QString redact(QString s) const;

    agents *m_agents = nullptr;
    QNetworkAccessManager *m_net = nullptr;

    QString m_token;
    QSet<qint64> m_allowed;
    QString m_startText;

    qint64 m_offset = 0;
    int m_fails = 0;
    bool m_polling = false;
    bool m_skipOld = true;

    QHash<qint64, ChatQueue> m_queues;
    QHash<qint64, Typing> m_typing;
};

#endif // TGBOT_H
