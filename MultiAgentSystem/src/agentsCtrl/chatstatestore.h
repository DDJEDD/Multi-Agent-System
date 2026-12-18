#ifndef CHATSTATESTORE_H
#define CHATSTATESTORE_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class ChatStateStore : public QObject
{
    Q_OBJECT
public:
    explicit ChatStateStore(QObject *parent = nullptr);

    QString pinned(qint64 chatId);
    void setPinned(qint64 chatId, const QString &text);
    bool pinIfLong(qint64 chatId, const QString &userText);

    void logAction(qint64 chatId, const QString &functionName, const QVariantMap &args);
    QStringList actions(qint64 chatId) const;

    void setLastUserText(qint64 chatId, const QString &text);
    QString lastUserText(qint64 chatId) const;

    void setPendingCode(qint64 chatId, const QString &code);
    bool hasPendingCode(qint64 chatId) const;
    QString takePendingCode(qint64 chatId);
    void clearPendingCode(qint64 chatId);

    void reset(qint64 chatId);

private:
    static QString pinnedPath(qint64 chatId);

    QHash<qint64, QString> m_pinned;
    QHash<qint64, bool> m_pinnedLoaded;
    QHash<qint64, QStringList> m_actionLog;
    QHash<qint64, QString> m_lastUserText;
    QHash<qint64, QString> m_pendingCode;
};

#endif // CHATSTATESTORE_H
