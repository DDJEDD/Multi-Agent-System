#ifndef TOOLCHAIN_H
#define TOOLCHAIN_H

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include "../core/appconfig.h"


class ToolChain : public QObject
{
    Q_OBJECT
public:
    explicit ToolChain(QObject *parent = nullptr);


    void beginTurn(qint64 chatId, const QString &agentName);

    void resetAgent(qint64 chatId, const QString &agentName);

    void finishAgent(qint64 chatId, const QString &agentName);

    QJsonArray messages(qint64 chatId, const QString &agentName) const;

    void appendExchange(qint64 chatId, const QString &agentName,
                        const QString &maskedUser, const QString &aiText);


    void expectResults(qint64 chatId, const QString &agentName, int count);


    void deliver(const QString &block, qint64 chatId, const QString &agentName, MessageSource source);

    void toolResult(const QString &label, const QString &text, qint64 chatId,
                    const QString &agentName, MessageSource source);

    void continueChain(const QString &text, qint64 chatId, const QString &agentName,
                       MessageSource source, const QByteArray &imageData = QByteArray());

    void setDelegated(qint64 chatId, const QString &agentName, bool delegated);
    bool isDelegated(qint64 chatId, const QString &agentName) const;

signals:

    void nextRequest(const QString &text, qint64 chatId, const QString &agentName,
                     MessageSource source, const QByteArray &imageData);

    void errorOccurred(const QString &type, const QString &message);

private:
    static QString keyFor(qint64 chatId, const QString &agentName);
    void clearBatch(const QString &key);

    QHash<qint64, int> m_depth;
    QHash<QString, QJsonArray> m_messages;
    QHash<QString, int> m_batchPending;
    QHash<QString, QStringList> m_batchResults;
    QSet<QString> m_delegated;
    QSet<QString> m_finished;
};

#endif // TOOLCHAIN_H
