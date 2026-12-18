#include "appconfig.h"
#include <QSettings>
#include <QVariant>
#include <QMetaType>
#include <QtGlobal>

namespace Key {
constexpr auto AiMaxTokens = "ai_max_tokens";
constexpr auto TgAllowedUsers = "tg_allowed_users";
constexpr auto CmdAllowlist = "cmd_allowlist";

constexpr auto MaxRetries = "limits/max_retries";
constexpr auto RetryBaseDelayMs = "limits/retry_base_delay_ms";
constexpr auto MaxToolDepth = "limits/max_tool_depth";
constexpr auto MaxToolResultChars = "limits/max_tool_result_chars";
constexpr auto MaxMessageDelayMs = "limits/max_message_delay_ms";

constexpr auto PinMinChars = "chat/pin_min_chars";
constexpr auto PinMaxChars = "chat/pin_max_chars";
constexpr auto MaxActionLog = "chat/max_action_log";
constexpr auto FilesCatalogLimit = "chat/files_catalog_limit";

constexpr auto TgTimeoutMs = "telegram/timeout_ms";
constexpr auto TgMaxHistory = "telegram/max_history";
constexpr auto TgDefaultLimit = "telegram/default_limit";

constexpr auto CmdTimeoutMs = "tools/cmd_timeout_ms";

constexpr auto MaxCronJobs = "cron/max_jobs";
constexpr auto CronMinIntervalSec = "cron/min_interval_sec";
constexpr auto CronMaxPromptChars = "cron/max_prompt_chars";
}

static const QStringList kDefaultCmdAllowlist = {"ls", "echo", "pwd", "whoami", "date", "hostname", "gflow"};

static QStringList toList(const QVariant &v)
{
    const QStringList raw = v.typeId() == QMetaType::QStringList
                                ? v.toStringList()
                                : v.toString().split(',', Qt::SkipEmptyParts);
    QStringList out;
    for (const QString &s : raw) {
        const QString t = s.trimmed();
        if (!t.isEmpty())
            out << t;
    }
    return out;
}

AppConfig &AppConfig::instance()
{
    static AppConfig inst;
    if (!inst.m_loaded)
        inst.load();
    return inst;
}

QString AppConfig::configPath()
{
    return QString(APP_SRC_DIR) + "/config.ini";
}

void AppConfig::load()
{
    m_loaded = true;

    QSettings s(configPath(), QSettings::IniFormat);
    auto rd = [&s](const char *key, int def, int lo, int hi) {
        return qBound(lo, s.value(key, def).toInt(), hi);
    };

    m_aiMaxTokens = rd(Key::AiMaxTokens, m_aiMaxTokens, 1, 1000000);

    m_maxRetries = rd(Key::MaxRetries, m_maxRetries, 0, 20);
    m_retryBaseDelayMs = rd(Key::RetryBaseDelayMs, m_retryBaseDelayMs, 100, 60000);
    m_maxToolDepth = rd(Key::MaxToolDepth, m_maxToolDepth, 1, 500);
    m_maxToolResultChars = rd(Key::MaxToolResultChars, m_maxToolResultChars, 200, 200000);
    m_maxMessageDelayMs = rd(Key::MaxMessageDelayMs, m_maxMessageDelayMs, 0, 300000);

    m_pinMinChars = rd(Key::PinMinChars, m_pinMinChars, 1, 100000);
    m_pinMaxChars = rd(Key::PinMaxChars, m_pinMaxChars, 1, 200000);
    m_maxActionLog = rd(Key::MaxActionLog, m_maxActionLog, 0, 200);
    m_filesCatalogLimit = rd(Key::FilesCatalogLimit, m_filesCatalogLimit, 0, 500);

    m_tgTimeoutMs = rd(Key::TgTimeoutMs, m_tgTimeoutMs, 1000, 300000);
    m_tgMaxHistory = rd(Key::TgMaxHistory, m_tgMaxHistory, 1, 500);
    m_tgDefaultLimit = rd(Key::TgDefaultLimit, m_tgDefaultLimit, 1, 500);

    m_cmdTimeoutMs = rd(Key::CmdTimeoutMs, m_cmdTimeoutMs, 1000, 300000);

    m_maxCronJobs = rd(Key::MaxCronJobs, m_maxCronJobs, 1, 1000);
    m_cronMinIntervalSec = rd(Key::CronMinIntervalSec, m_cronMinIntervalSec, 1, 86400);
    m_cronMaxPromptChars = rd(Key::CronMaxPromptChars, m_cronMaxPromptChars, 10, 10000);

    m_tgAllowedUsers.clear();
    for (const QString &u : toList(s.value(Key::TgAllowedUsers)))
        m_tgAllowedUsers.insert(u.toLongLong());

    m_cmdAllowlist = s.contains(Key::CmdAllowlist) ? toList(s.value(Key::CmdAllowlist))
                                                   : kDefaultCmdAllowlist;
}

bool AppConfig::setInt(int &field, int v, int lo, int hi, const char *key)
{
    v = qBound(lo, v, hi);
    if (field == v)
        return false;
    field = v;
    QSettings(configPath(), QSettings::IniFormat).setValue(key, v);
    emit changed(QString::fromLatin1(key));
    return true;
}

void AppConfig::setAiMaxTokens(int v) { setInt(m_aiMaxTokens, v, 1, 1000000, Key::AiMaxTokens); }

void AppConfig::setMaxRetries(int v) { setInt(m_maxRetries, v, 0, 20, Key::MaxRetries); }
void AppConfig::setRetryBaseDelayMs(int v) { setInt(m_retryBaseDelayMs, v, 100, 60000, Key::RetryBaseDelayMs); }
void AppConfig::setMaxToolDepth(int v) { setInt(m_maxToolDepth, v, 1, 500, Key::MaxToolDepth); }
void AppConfig::setMaxToolResultChars(int v) { setInt(m_maxToolResultChars, v, 200, 200000, Key::MaxToolResultChars); }
void AppConfig::setMaxMessageDelayMs(int v) { setInt(m_maxMessageDelayMs, v, 0, 300000, Key::MaxMessageDelayMs); }


void AppConfig::setPinMinChars(int v) { setInt(m_pinMinChars, v, 1, 100000, Key::PinMinChars); }
void AppConfig::setPinMaxChars(int v) { setInt(m_pinMaxChars, v, 1, 200000, Key::PinMaxChars); }
void AppConfig::setMaxActionLog(int v) { setInt(m_maxActionLog, v, 0, 200, Key::MaxActionLog); }
void AppConfig::setFilesCatalogLimit(int v) { setInt(m_filesCatalogLimit, v, 0, 500, Key::FilesCatalogLimit); }

void AppConfig::setTgTimeoutMs(int v) { setInt(m_tgTimeoutMs, v, 1000, 300000, Key::TgTimeoutMs); }
void AppConfig::setTgMaxHistory(int v) { setInt(m_tgMaxHistory, v, 1, 500, Key::TgMaxHistory); }
void AppConfig::setTgDefaultLimit(int v) { setInt(m_tgDefaultLimit, v, 1, 500, Key::TgDefaultLimit); }

void AppConfig::setTgAllowedUsers(const QSet<qint64> &users)
{
    if (m_tgAllowedUsers == users)
        return;
    m_tgAllowedUsers = users;
    QStringList ids;
    for (qint64 id : users)
        ids << QString::number(id);
    QSettings(configPath(), QSettings::IniFormat).setValue(Key::TgAllowedUsers, ids.join(","));
    emit changed(QString::fromLatin1(Key::TgAllowedUsers));
}

void AppConfig::setCmdTimeoutMs(int v) { setInt(m_cmdTimeoutMs, v, 1000, 300000, Key::CmdTimeoutMs); }

void AppConfig::setCmdAllowlist(const QStringList &list)
{
    QStringList clean;
    for (const QString &s : list) {
        const QString t = s.trimmed().toLower();

        if (!t.isEmpty() && !t.contains('/') && !t.contains('\\') && !clean.contains(t))
            clean << t;
    }
    if (m_cmdAllowlist == clean)
        return;
    m_cmdAllowlist = clean;
    QSettings(configPath(), QSettings::IniFormat).setValue(Key::CmdAllowlist, clean.join(","));
    emit changed(QString::fromLatin1(Key::CmdAllowlist));
}


void AppConfig::setMaxCronJobs(int v) { setInt(m_maxCronJobs, v, 1, 1000, Key::MaxCronJobs); }
void AppConfig::setCronMinIntervalSec(int v) { setInt(m_cronMinIntervalSec, v, 1, 86400, Key::CronMinIntervalSec); }
void AppConfig::setCronMaxPromptChars(int v) { setInt(m_cronMaxPromptChars, v, 10, 10000, Key::CronMaxPromptChars); }
