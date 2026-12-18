#include "chatstatestore.h"
#include "../core/appconfig.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

ChatStateStore::ChatStateStore(QObject *parent) : QObject(parent) {}

QString ChatStateStore::pinnedPath(qint64 chatId)
{
    return QString(APP_SRC_DIR) + "/PluginData/_chat_state/" + QString::number(chatId) + ".pinned.txt";
}



QString ChatStateStore::pinned(qint64 chatId)
{
    if (!m_pinnedLoaded.value(chatId, false)) {
        m_pinnedLoaded[chatId] = true;
        QFile f(pinnedPath(chatId));
        if (f.open(QIODevice::ReadOnly | QIODevice::Text))
            m_pinned[chatId] = QString::fromUtf8(f.readAll());
    }
    return m_pinned.value(chatId);
}

void ChatStateStore::setPinned(qint64 chatId, const QString &text)
{
    m_pinned[chatId] = text;
    m_pinnedLoaded[chatId] = true;

    QDir().mkpath(QFileInfo(pinnedPath(chatId)).absolutePath());
    QSaveFile f(pinnedPath(chatId));   // атомарная запись: файл не останется наполовину записанным
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "[ChatState] не удалось открыть файл закреплённой инструкции для чата" << chatId;
        return;
    }
    f.write(text.toUtf8());
    if (!f.commit())
        qWarning() << "[ChatState] не удалось сохранить закреплённую инструкцию для чата" << chatId;
}

bool ChatStateStore::pinIfLong(qint64 chatId, const QString &userText)
{
    const auto &cfg = AppConfig::instance();
    if (userText.size() < cfg.pinMinChars())
        return false;
    setPinned(chatId, userText.left(cfg.pinMaxChars()));
    return true;
}

// ---------------- журнал вызовов ----------------

void ChatStateStore::logAction(qint64 chatId, const QString &functionName, const QVariantMap &args)
{
    QString a = QString::fromUtf8(
        QJsonDocument(QJsonObject::fromVariantMap(args)).toJson(QJsonDocument::Compact));
    if (a.size() > 600)
        a = a.left(600) + "…";

    QStringList &log = m_actionLog[chatId];
    log << functionName + " " + a;

    const int maxLog = AppConfig::instance().maxActionLog();
    while (log.size() > maxLog)
        log.removeFirst();
}

QStringList ChatStateStore::actions(qint64 chatId) const
{
    return m_actionLog.value(chatId);
}



void ChatStateStore::setLastUserText(qint64 chatId, const QString &text)
{
    m_lastUserText[chatId] = text;
}

QString ChatStateStore::lastUserText(qint64 chatId) const
{
    return m_lastUserText.value(chatId);
}


void ChatStateStore::setPendingCode(qint64 chatId, const QString &code)
{
    m_pendingCode[chatId] = code;
}

bool ChatStateStore::hasPendingCode(qint64 chatId) const
{
    return m_pendingCode.contains(chatId);
}

QString ChatStateStore::takePendingCode(qint64 chatId)
{
    return m_pendingCode.take(chatId);
}

void ChatStateStore::clearPendingCode(qint64 chatId)
{
    m_pendingCode.remove(chatId);
}


void ChatStateStore::reset(qint64 chatId)
{
    m_pinned.remove(chatId);
    m_pinnedLoaded[chatId] = true;
    QFile::remove(pinnedPath(chatId));
    m_actionLog.remove(chatId);
}
