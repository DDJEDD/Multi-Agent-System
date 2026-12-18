#ifndef CRONWORKER_H
#define CRONWORKER_H
#include <QString>
#include <QObject>
#include <QHash>
#include <QList>
#include <QTimer>
#include "../core/appconfig.h"

struct AddResult {
    bool ok;
    QString message;
    QString id;
    qint64 firstRun = 0;
};

struct CronJob {
    QString id;
    QString expr;
    QString prompt;
    QString agentName;
    qint64 chatId = 0;
    MessageSource source = MessageSource::Telegram;
    bool once = false;
    qint64 nextRun = 0;
};

class CronWorker : public QObject
{
    Q_OBJECT
public:
    explicit CronWorker(QObject *parent = nullptr);
    void loadCronJobs();
    AddResult addJob(const QString &expr, const QString &prompt, const QString &agent,
                     qint64 chatId, MessageSource source, bool once);
    void saveCronJobs() const;
    QString cronStorePath() const;
    QList<CronJob> jobsForChat(qint64 chatId) const;
    bool deleteCronJob(const QString &id, qint64 chatId);
    void start();

signals:
    void jobDue(const CronJob &job);

private slots:
    void onTimer();

private:
    QHash<QString, CronJob> m_cronJobs;
    QTimer *m_timer = nullptr;
};

#endif // CRONWORKER_H
