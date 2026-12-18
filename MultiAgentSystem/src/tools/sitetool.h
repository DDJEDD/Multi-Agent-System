#ifndef SITETOOL_H
#define SITETOOL_H

#include <QObject>

class ToolDispatcher;
struct ToolContext;

class SiteTool : public QObject
{
    Q_OBJECT
public:
    explicit SiteTool(QObject *parent = nullptr);
    void registerTo(ToolDispatcher &dispatcher);


    static bool isForbiddenHost(const QString &host);

private:
    void run(const ToolContext &c);
};

#endif // SITETOOL_H
