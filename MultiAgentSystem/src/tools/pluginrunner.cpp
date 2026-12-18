#include "pluginrunner.h"
#include "../agentsCtrl/tooldispatcher.h"
#include "../core/appconfig.h"
#include "../core/skillmanager.h"
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QTimer>
#include <memory>

static QString pluginDataRoot() { return QString(APP_SRC_DIR) + "/PluginData"; }

static QString normPath(QString p)
{
    p = QDir::fromNativeSeparators(p.trimmed());
    static const QRegularExpression multi(QStringLiteral("/{2,}"));
    p.replace(multi, QStringLiteral("/"));
    return p;
}

static QString iniString(const QVariant &v)
{
    return v.typeId() == QMetaType::QStringList ? v.toStringList().join(",") : v.toString();
}

PluginRunner::PluginRunner(SkillManager *skills, QObject *parent)
    : QObject(parent), m_skills(skills)
{
}

void PluginRunner::registerTo(ToolDispatcher &d)
{
    d.setPluginHandler([this](const ToolContext &c) { run(c); });
}

// ---------------------------------------------------------------------------
// пути к медиафайлам
// ---------------------------------------------------------------------------

QString PluginRunner::findFileByName(const QString &fileName)
{
    if (fileName.isEmpty())
        return QString();

    QString best;
    QDateTime bestTime;
    QDirIterator it(pluginDataRoot(), QStringList{fileName}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo fi = it.fileInfo();
        if (best.isEmpty() || fi.lastModified() > bestTime) {
            best = fi.absoluteFilePath();
            bestTime = fi.lastModified();
        }
    }
    return best;
}

QJsonValue PluginRunner::resolveMediaPaths(const QJsonValue &v, const QString &key)
{
    static const QStringList skipKeys = {"output", "filename", "file_name", "outfile", "out",
                                         "name", "title", "text", "prompt"};
    // jpe?g: в исходном коде здесь было только jpeg, и пути с .jpg не исправлялись
    static const QRegularExpression extRe(
        QStringLiteral(R"RX(\.(mp4|mov|mp3|wav|m4a|ogg|png|jpe?g|webp|srt)$)RX"),
        QRegularExpression::CaseInsensitiveOption);

    if (v.isString()) {
        if (skipKeys.contains(key, Qt::CaseInsensitive))
            return v;
        const QString s = v.toString().trimmed();
        if (!extRe.match(s).hasMatch())
            return v;
        const QString n = normPath(s);
        const QFileInfo fi(n);
        if (fi.isAbsolute() && fi.exists())
            return QDir::toNativeSeparators(n);
        const QString found = findFileByName(fi.fileName());
        if (!found.isEmpty()) {
            qInfo() << "[PluginRunner] путь в аргументах исправлен:" << s << "->" << found;
            return QDir::toNativeSeparators(found);
        }
        return v;
    }
    if (v.isArray()) {
        QJsonArray out;
        for (const QJsonValue &e : v.toArray())
            out.append(resolveMediaPaths(e, key));
        return out;
    }
    if (v.isObject()) {
        QJsonObject o = v.toObject();
        for (auto it = o.begin(); it != o.end(); ++it)
            it.value() = resolveMediaPaths(it.value(), it.key());
        return o;
    }
    return v;
}

// ---------------------------------------------------------------------------
// запуск
// ---------------------------------------------------------------------------

void PluginRunner::run(const ToolContext &c)
{
    const QString fn = c.function;
    const PluginInfo info = m_skills->pluginForFunction(fn);
    auto report = [c, fn](const QString &text) { c.result("plugin " + fn, text); };

    if (info.exec.isEmpty()) {
        report("Ошибка: в manifest плагина '" + info.name + "' не указан exec");
        return;
    }

    // Путь к исполняемому файлу: внутри папки плагина, не выше неё
    QString program;
    if (info.exec.contains('/') || info.exec.contains('\\')) {
        const QString root = QFileInfo(info.dir).canonicalFilePath();
        const QString p = QFileInfo(info.dir + "/" + info.exec).canonicalFilePath();
        if (p.isEmpty() || root.isEmpty() || !p.startsWith(root + "/")) {
            report("Ошибка: исполняемый файл плагина не найден или лежит вне папки плагина");
            return;
        }
        program = p;
    } else if (QFileInfo::exists(info.dir + "/" + info.exec)) {
        program = QFileInfo(info.dir + "/" + info.exec).absoluteFilePath();
    } else {
        program = info.exec;
    }

    // Настройки плагина из config.ini, секция [plugin_<имя>]
    QSettings cfg(AppConfig::configPath(), QSettings::IniFormat);
    QJsonObject settingsObj;
    cfg.beginGroup("plugin_" + info.name);
    for (const QString &k : cfg.childKeys())
        settingsObj[k] = iniString(cfg.value(k));
    cfg.endGroup();

    const QString dataDir = pluginDataRoot() + "/" + info.name;
    QDir().mkpath(dataDir);

    QJsonObject context;
    context["chatId"] = QString::number(c.chatId);
    context["dataDir"] = dataDir;
    context["settings"] = settingsObj;

    QJsonObject payload;
    payload["function"] = fn;
    payload["args"] = resolveMediaPaths(QJsonObject::fromVariantMap(c.args), QString()).toObject();
    payload["context"] = context;
    const QByteArray input = QJsonDocument(payload).toJson(QJsonDocument::Compact) + "\n";

    auto *proc = new QProcess(this);
    auto *timer = new QTimer(proc);
    timer->setSingleShot(true);
    auto done = std::make_shared<bool>(false);

    auto finish = [proc, timer, done, report](const QString &text) {
        if (*done)
            return;
        *done = true;
        timer->stop();
        report(text);
        proc->deleteLater();
    };

    connect(proc, &QProcess::started, proc, [proc, input]() {
        proc->write(input);
        proc->closeWriteChannel();
    });
    connect(proc, &QProcess::errorOccurred, proc, [proc, finish](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            finish("Ошибка запуска плагина: " + proc->errorString());
    });
    connect(proc, &QProcess::finished, proc, [proc, finish](int code, QProcess::ExitStatus) {
        const QString out = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
        const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
        const QJsonObject res = QJsonDocument::fromJson(out.toUtf8()).object();
        qDebug() << "[PluginRunner] код:" << code << "stdout bytes:" << out.size()
                 << "stderr bytes:" << err.size();
        if (res.isEmpty())
            finish("Ошибка: плагин вернул не JSON (код " + QString::number(code) + "). " + err);
        else
            finish(res["ok"].toBool() ? res["message"].toString()
                                      : "Ошибка: " + res["message"].toString());
    });
    connect(timer, &QTimer::timeout, proc, [proc, finish, info]() {
        proc->kill();
        finish("Ошибка: плагин не ответил за " + QString::number(info.timeoutMs) + " мс");
    });

    proc->setWorkingDirectory(info.dir);
    timer->start(info.timeoutMs);
    proc->start(program, info.args);
}
