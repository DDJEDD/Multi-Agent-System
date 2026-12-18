#ifndef AGENTREPOSITORY_H
#define AGENTREPOSITORY_H

#include <QObject>
#include <QString>
#include <QStringList>
class AgentRepository : public QObject
{
    Q_OBJECT
public:
    explicit AgentRepository(QObject *parent = nullptr);
    static bool isValidName(const QString &name);

    static const QStringList &agentFiles();

    QStringList list() const;
    bool exists(const QString &name) const;
    QString path(const QString &name) const;

    bool create(const QString &name, const QString &purpose);
    bool remove(const QString &name);
    bool rename(const QString &oldName, const QString &newName);

    bool writeFile(const QString &name, const QString &file, const QString &content);
    QString readFile(const QString &name, const QString &file) const;

    QString fullPrompt(const QString &name) const;

signals:
    void agentCreated(const QString &name);
    void agentRemoved(const QString &name);
    void agentRenamed(const QString &oldName, const QString &newName);

private:
    static QString rootPath();
};

#endif // AGENTREPOSITORY_H
