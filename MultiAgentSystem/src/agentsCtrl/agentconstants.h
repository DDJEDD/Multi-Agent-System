#pragma once
#include <QString>
#include <QStringView>
#include <QList>
#include "../core/appconfig.h"
#include "../ai/jsonparser.h"
namespace Constants {
inline constexpr QStringView RoleOrchestrator = u"orchestrator";
inline constexpr QStringView RoleSubagent = u"subagent";
inline const QString kMainAgentName = QStringLiteral("Главный агент");
}

struct AggregatedMessages {
    QList<DelayedMessage> messages;
    QString fullAiResponse;
};

inline QString roleFor(const QString &agentName)
{
    return agentName == Constants::kMainAgentName ? Constants::RoleOrchestrator.toString()
                                                  : Constants::RoleSubagent.toString();
}
