#ifndef CMDTOOL_H
#define CMDTOOL_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>

class ToolDispatcher;
struct ToolContext;

class CmdTool : public QObject
{
    Q_OBJECT
public:
    explicit CmdTool(QObject *parent = nullptr);
    void registerTo(ToolDispatcher &dispatcher);

private:
    void run(const ToolContext &c);
    void start(const QString &program, const QStringList &args, int timeoutMs,
               std::function<void(QString)> callback);
};

#endif // CMDTOOL_H
