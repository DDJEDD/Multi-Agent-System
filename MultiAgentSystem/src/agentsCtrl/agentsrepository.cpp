#include "agentsrepository.h"
#include "agentconstants.h"
#include "../core/filemanager.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QRegularExpression>

AgentRepository::AgentRepository(QObject *parent) : QObject(parent) {}

QString AgentRepository::rootPath()
{
    return QString(APP_SRC_DIR) + "/Agents";
}

const QStringList &AgentRepository::agentFiles()
{
    static const QStringList files = {"soul", "min_info", "system_prompt", "stickers"};
    return files;
}

bool AgentRepository::isValidName(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("^[\\p{L}\\p{N}_ -]{1,64}$"));
    return re.match(name).hasMatch() && name == name.trimmed();
}

QString AgentRepository::path(const QString &name) const
{
    if (!isValidName(name))
        return QString();
    return rootPath() + "/" + name;
}

QStringList AgentRepository::list() const
{
    QDir root(rootPath());
    if (!root.exists())
        return {};
    return root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
}

bool AgentRepository::exists(const QString &name) const
{
    const QString p = path(name);
    return !p.isEmpty() && QDir(p).exists();
}

bool AgentRepository::create(const QString &name, const QString &purpose)
{
    const QString dirPath = path(name);
    if (dirPath.isEmpty()) {
        qWarning() << "[AgentRepository] create: недопустимое имя:" << name;
        return false;
    }
    if (QDir(dirPath).exists()) {
        qWarning() << "[AgentRepository] create: агент уже существует:" << name;
        return false;
    }

    QDir agentDir = FileManager::createDirectory(dirPath);

    for (const QString &fileName : agentFiles()) {
        QString content = "# Файл: " + fileName + ".md\n";
        if (fileName == "min_info")
            content += "Назначение агента: " + purpose + "\n";
        FileManager::createAndEditFile(content, agentDir, fileName + ".md");
    }

    if (!QDir(dirPath).exists())
        return false;

    emit agentCreated(name);
    return true;
}

bool AgentRepository::remove(const QString &name)
{
    const QString dirPath = path(name);
    if (dirPath.isEmpty() || name == Constants::kMainAgentName) {
        qWarning() << "[AgentRepository] remove: недопустимое имя или главный агент:" << name;
        return false;
    }
    if (!QDir(dirPath).exists())
        return false;

    QDir agentDir(dirPath);
    FileManager::deleteRepo(name, agentDir);

    if (QDir(dirPath).exists())     // не удалилось
        return false;

    emit agentRemoved(name);
    return true;
}

bool AgentRepository::rename(const QString &oldName, const QString &newName)
{
    const QString oldPath = path(oldName);
    const QString newPath = path(newName);
    if (oldPath.isEmpty() || newPath.isEmpty()) {
        qWarning() << "[AgentRepository] rename: недопустимое имя";
        return false;
    }
    if (oldName == Constants::kMainAgentName || newName == Constants::kMainAgentName) {
        qWarning() << "[AgentRepository] rename: главного агента переименовывать нельзя";
        return false;
    }
    if (!QDir(oldPath).exists()) {
        qWarning() << "[AgentRepository] rename: агента нет:" << oldName;
        return false;
    }
    if (QDir(newPath).exists()) {
        qWarning() << "[AgentRepository] rename: имя занято:" << newName;
        return false;
    }

    FileManager::renameDirectory(oldPath, newPath);

    if (QDir(oldPath).exists() || !QDir(newPath).exists())
        return false;

    emit agentRenamed(oldName, newName);
    return true;
}

bool AgentRepository::writeFile(const QString &name, const QString &file, const QString &content)
{
    const QString dirPath = path(name);
    if (dirPath.isEmpty() || !agentFiles().contains(file) || !QDir(dirPath).exists()) {
        qWarning() << "[AgentRepository] writeFile: недопустимый агент или файл:" << name << file;
        return false;
    }
    QDir agentDir(dirPath);
    FileManager::createAndEditFile(content, agentDir, file + ".md");
    return true;
}

QString AgentRepository::readFile(const QString &name, const QString &file) const
{
    const QString dirPath = path(name);
    if (dirPath.isEmpty() || !agentFiles().contains(file))
        return QString();
    if (!QFile::exists(dirPath + "/" + file + ".md"))
        return QString();
    QDir agentDir(dirPath);
    return FileManager::getFile(file + ".md", agentDir);
}

QString AgentRepository::fullPrompt(const QString &name) const
{
    QStringList parts;
    for (const QString &f : agentFiles()) {
        const QString content = readFile(name, f).trimmed();
        if (!content.isEmpty())
            parts << content;
    }
    return parts.join("\n\n");
}
