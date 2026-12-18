#pragma once
#include <QString>
#include <QStringList>

inline QString extractRoleFromMinInfo(const QString &minInfo)
{
    QStringList roleLines;
    for (const QString &line : minInfo.split('\n')) {
        if (line.startsWith("Имя агента:"))
            continue;
        roleLines << line;
    }
    return roleLines.join('\n').trimmed();
}

inline QString buildMinInfo(const QString &name, const QString &role)
{
    QString result = "Имя агента: " + name;
    const QString trimmedRole = role.trimmed();
    if (!trimmedRole.isEmpty())
        result += "\n" + trimmedRole;
    return result;
}


