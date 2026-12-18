#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
enum class MessageSource {
    UI,
    Telegram
};

class AppConfig : public QObject
{
    Q_OBJECT
public:
    static AppConfig &instance();

    static QString configPath();
    void load();


    int aiMaxTokens() const { return m_aiMaxTokens; }
    void setAiMaxTokens(int v);


    int maxRetries() const { return m_maxRetries; }
    int retryBaseDelayMs() const { return m_retryBaseDelayMs; }
    int maxToolDepth() const { return m_maxToolDepth; }
    int maxToolResultChars() const { return m_maxToolResultChars; }
    int maxMessageDelayMs() const { return m_maxMessageDelayMs; }
    void setMaxRetries(int v);
    void setRetryBaseDelayMs(int v);
    void setMaxToolDepth(int v);
    void setMaxToolResultChars(int v);
    void setMaxMessageDelayMs(int v);

    int pinMinChars() const { return m_pinMinChars; }
    int pinMaxChars() const { return m_pinMaxChars; }
    int maxActionLog() const { return m_maxActionLog; }
    int filesCatalogLimit() const { return m_filesCatalogLimit; }
    void setPinMinChars(int v);
    void setPinMaxChars(int v);
    void setMaxActionLog(int v);
    void setFilesCatalogLimit(int v);

    int tgTimeoutMs() const { return m_tgTimeoutMs; }
    int tgMaxHistory() const { return m_tgMaxHistory; }
    int tgDefaultLimit() const { return m_tgDefaultLimit; }
    const QSet<qint64> &tgAllowedUsers() const { return m_tgAllowedUsers; }
    void setTgTimeoutMs(int v);
    void setTgMaxHistory(int v);
    void setTgDefaultLimit(int v);
    void setTgAllowedUsers(const QSet<qint64> &users);

    int cmdTimeoutMs() const { return m_cmdTimeoutMs; }
    const QStringList &cmdAllowlist() const { return m_cmdAllowlist; }
    void setCmdTimeoutMs(int v);
    void setCmdAllowlist(const QStringList &list);

    int maxCronJobs() const { return m_maxCronJobs; }
    int cronMinIntervalSec() const { return m_cronMinIntervalSec; }
    int cronMaxPromptChars() const { return m_cronMaxPromptChars; }
    void setMaxCronJobs(int v);
    void setCronMinIntervalSec(int v);
    void setCronMaxPromptChars(int v);

signals:
    void changed(const QString &key);

private:
    AppConfig() = default;

    bool setInt(int &field, int v, int lo, int hi, const char *key);

    bool m_loaded = false;

    int m_aiMaxTokens = 4096;

    int m_maxRetries = 5;
    int m_retryBaseDelayMs = 1000;
    int m_maxToolDepth = 50;
    int m_maxToolResultChars = 4000;
    int m_maxMessageDelayMs = 30000;

    int m_pinMinChars = 1500;
    int m_pinMaxChars = 12000;
    int m_maxActionLog = 12;
    int m_filesCatalogLimit = 30;

    int m_tgTimeoutMs = 20000;
    int m_tgMaxHistory = 50;
    int m_tgDefaultLimit = 20;
    QSet<qint64> m_tgAllowedUsers;

    int m_cmdTimeoutMs = 15000;
    QStringList m_cmdAllowlist;

    int m_maxCronJobs = 20;
    int m_cronMinIntervalSec = 60;
    int m_cronMaxPromptChars = 500;
};

#endif // APPCONFIG_H
