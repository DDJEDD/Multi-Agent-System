#include "cmdtool.h"
#include "../agentsCtrl/tooldispatcher.h"
#include "../core/appconfig.h"
#include <QDebug>
#include <QProcess>
#include <QTimer>
#include <memory>

CmdTool::CmdTool(QObject *parent) : QObject(parent) {}

void CmdTool::registerTo(ToolDispatcher &d)
{
    d.registerTool("reqCMD", [this](const ToolContext &c) { run(c); }, true);
}

void CmdTool::run(const ToolContext &c)
{
    const QString program = c.str("program");
    QStringList cmdArgs;
    for (const QVariant &a : c.args.value("cmdArgs").toList())
        cmdArgs << a.toString();

    if (program.isEmpty())
        return c.fail("cmd", "не указана программа (program)");
    if (program.contains('/') || program.contains('\\'))
        return c.fail("cmd", "указывайте только имя программы, без пути");

    const auto &cfg = AppConfig::instance();
    if (!cfg.cmdAllowlist().contains(program.toLower())) {
        qWarning() << "[CmdTool] reqCMD заблокирована (нет в белом списке):" << program;
        return c.fail("cmd", "программа не разрешена политикой безопасности. Разрешены: "
                                 + cfg.cmdAllowlist().join(", "));
    }

    c.thinking("reqCMD", "[Agents] CMD: " + program + " " + cmdArgs.join(" "));

    start(program, cmdArgs, cfg.cmdTimeoutMs(),
          [c](QString result) { c.result("cmd output", result); });
}

void CmdTool::start(const QString &program, const QStringList &args, int timeoutMs,
                    std::function<void(QString)> callback)
{
    auto *proc = new QProcess(this);
    auto *timer = new QTimer(proc);
    timer->setSingleShot(true);
    auto done = std::make_shared<bool>(false);

    auto finish = [proc, timer, done, callback](const QString &text) {
        if (*done)
            return;
        *done = true;
        timer->stop();
        callback(text);
        proc->deleteLater();
    };

    connect(proc, &QProcess::errorOccurred, proc, [proc, finish](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            finish("ERROR: не удалось запустить программу: " + proc->errorString());
    });

    connect(proc, &QProcess::finished, proc, [proc, finish](int code, QProcess::ExitStatus) {
        const QString out = QString::fromLocal8Bit(proc->readAllStandardOutput()).trimmed();
        const QString err = QString::fromLocal8Bit(proc->readAllStandardError()).trimmed();
        QString res = out;
        if (!err.isEmpty())
            res += "\nSTDERR: " + err;
        res += "\n[exit code: " + QString::number(code) + "]";
        finish(res);
    });

    connect(timer, &QTimer::timeout, proc, [proc, finish]() {
        proc->kill();
        finish("ERROR: команда не завершилась вовремя (timeout)");
    });

    timer->start(timeoutMs);
    proc->start(program, args);
}
