#ifndef PROMPTBUILDER_H
#define PROMPTBUILDER_H

#include <QByteArray>
#include <QHash>
#include <QJsonArray>
#include <QObject>
#include <QString>
#include "../ai/aimanager.h"
#include "../core/phonenumber.h"

class AgentRepository;
class ChatStateStore;
class SkillManager;

class PromptBuilder : public QObject
{
    Q_OBJECT
public:
    struct Result {
        AiRequest request;
        MaskTable table;
        QString maskedUser;
        int historyPairs = 0;
    };

    PromptBuilder(AgentRepository *repo, ChatStateStore *state, SkillManager *skills,
                  phonenumber *phone, QObject *parent = nullptr);

    Result build(const QString &userText, qint64 chatId, const QString &agentName,
                 const QByteArray &imageData, const QJsonArray &chain);

    QString maskKeep(const QString &text, MaskTable &table);


    static QString asRespondJson(const QString &text, const QString &agent, const QString &role);

private:
    QString buildSystem(const QString &agentName, const QString &role, qint64 chatId, MaskTable &table);
    QString buildFilesCatalog() const;
    QString buildPluginsCatalog() const;

    AgentRepository *m_repo;
    ChatStateStore *m_state;
    SkillManager *m_skills;
    phonenumber *m_phone;
    QHash<qint64, MaskTable> m_maskTables;
};

#endif // PROMPTBUILDER_H
