#ifndef PLUGINRUNNER_H
#define PLUGINRUNNER_H

#include <QObject>
#include <QJsonValue>

class SkillManager;
class ToolDispatcher;
struct ToolContext;

class PluginRunner : public QObject
{
    Q_OBJECT
public:
    PluginRunner(SkillManager *skills, QObject *parent = nullptr);


    void registerTo(ToolDispatcher &dispatcher);

private:
    void run(const ToolContext &c);

    static QJsonValue resolveMediaPaths(const QJsonValue &v, const QString &key);
    static QString findFileByName(const QString &fileName);

    SkillManager *m_skills;
};

#endif // PLUGINRUNNER_H
