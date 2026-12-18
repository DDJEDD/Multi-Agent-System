#include "cronworker.h"
#include "appconfig.h"
#include "filemanager.h"
#include "../tools/croncpp.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
static qint64 cronNextAfter(const QString &expr, qint64 after, QString *err = nullptr)
{
    try {
        const std::string text = expr.toStdString();
        const cron::cronexpr cex = cron::make_cron<cron::cron_standard_traits>(text);
        const std::time_t next =
            cron::cron_next<cron::cron_standard_traits>(cex, static_cast<std::time_t>(after));
        if (next == cron::INVALID_TIME) {
            if (err) *err = QStringLiteral("нет ближайшего времени запуска");
            return 0;
        }
        return static_cast<qint64>(next);
    } catch (const cron::bad_cronexpr &e) {
        if (err) *err = QString::fromUtf8(e.what());
        return 0;
    }
}
CronWorker::CronWorker(QObject *parent) : QObject(parent)
{
    loadCronJobs();
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &CronWorker::onTimer);
}

QString CronWorker::cronStorePath() const
{
    return QString(APP_SRC_DIR) + "/_cron/jobs.json";
}

void CronWorker::start() { m_timer->start(); }

void CronWorker::onTimer()
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();

    QList<CronJob> toFire;
    for (auto it = m_cronJobs.begin(); it != m_cronJobs.end(); ) {
        if (it->nextRun > 0 && it->nextRun <= now) {
            toFire << it.value();
            it->nextRun = it->once ? 0 : cronNextAfter(it->expr, now);
            if (it->nextRun <= 0) {
                it = m_cronJobs.erase(it);
                continue;
            }
        }
        ++it;
    }

    if (toFire.isEmpty())
        return;

    saveCronJobs();
    for (const CronJob &j : std::as_const(toFire))
        emit jobDue(j);
}

void CronWorker::saveCronJobs() const
{
    QJsonArray arr;
    for (const CronJob &j : m_cronJobs) {
        QJsonObject o;
        o["id"] = j.id;
        o["expr"] = j.expr;
        o["prompt"] = j.prompt;
        o["nextRun"] = QString::number(j.nextRun);
        o["agent"] = j.agentName;
        o["chatId"] = QString::number(j.chatId);
        o["source"] = j.source == MessageSource::Telegram ? "telegram" : "ui";
        o["once"] = j.once;
        arr.append(o);
    }
    FileManager::SaveCronTask(cronStorePath(), arr);
}

AddResult CronWorker::addJob(const QString &expr, const QString &prompt,
                             const QString &agent, qint64 chatId,
                             MessageSource source, bool once)
{
    const auto &cfg = AppConfig::instance();

    if (m_cronJobs.size() >= cfg.maxCronJobs())
        return {false, QString("достигнут лимит задач (%1)").arg(cfg.maxCronJobs())};

    QString err;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const qint64 first = cronNextAfter(expr, now, &err);
    if (first == 0)
        return {false, "некорректное cron-выражение: " + err};

    const qint64 second = cronNextAfter(expr, first);
    if (second != 0 && second - first < cfg.cronMinIntervalSec())
        return {false, QString("слишком частое расписание, минимальный интервал %1 сек")
                           .arg(cfg.cronMinIntervalSec())};

    CronJob j;
    j.id = QUuid::createUuid().toString(QUuid::Id128).left(8);
    j.expr = expr;
    j.prompt = prompt;
    j.agentName = agent;
    j.chatId = chatId;
    j.source = source;
    j.once = once;
    j.nextRun = first;
    m_cronJobs.insert(j.id, j);
    saveCronJobs();
    return {true, {}, j.id, first};
}

QList<CronJob> CronWorker::jobsForChat(qint64 chatId) const
{
    QList<CronJob> out;
    for (const CronJob &j : std::as_const(m_cronJobs))
        if (j.chatId == chatId)
            out << j;
    return out;
}

bool CronWorker::deleteCronJob(const QString &id, qint64 chatId)
{
    auto it = m_cronJobs.find(id);
    if (it == m_cronJobs.end() || it->chatId != chatId)
        return false;
    m_cronJobs.erase(it);
    saveCronJobs();
    return true;
}

void CronWorker::loadCronJobs()
{
    QFile f(cronStorePath());
    if (!f.open(QIODevice::ReadOnly))
        return;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    for (const QJsonValue &v : QJsonDocument::fromJson(f.readAll()).array()) {
        const QJsonObject o = v.toObject();
        CronJob j;
        j.id = o["id"].toString();
        j.expr = o["expr"].toString();
        j.prompt = o["prompt"].toString();
        j.agentName = o["agent"].toString();
        j.chatId = o["chatId"].toString().toLongLong();
        j.source = o["source"].toString() == "ui" ? MessageSource::UI : MessageSource::Telegram;
        j.once = o["once"].toBool();

        j.nextRun = o["nextRun"].toString().toLongLong();
        if (j.id.isEmpty() || j.prompt.isEmpty()) {
            qWarning() << "[Cron] invalid job:" << j.id;
            continue;
        }

        if (j.nextRun <= 0)
            j.nextRun = cronNextAfter(j.expr, now);

        if (j.nextRun <= 0) {
            qWarning() << "[Cron] не удалось восстановить задачу:" << j.id;
            continue;
        }
        m_cronJobs.insert(j.id, j);
    }
    qInfo() << "[Cron] загружено задач:" << m_cronJobs.size();
}
