#include "promptbuilder.h"
#include "agentconstants.h"
#include "agentsrepository.h"
#include "../core/appconfig.h"
#include "chatstatestore.h"
#include "../core/filemanager.h"
#include "../core/skillmanager.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>
#include <algorithm>

static QString pluginDataRoot() { return QString(APP_SRC_DIR) + "/PluginData"; }

static const QRegularExpression kPathRe(
    QStringLiteral(R"RX((?<![A-Za-z])[A-Za-z]:[\\/][^\r\n"<>|*?]*?\.(?:mp4|mov|mp3|wav|m4a|ogg|png|jpe?g|webp|srt))RX"),
    QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);

PromptBuilder::PromptBuilder(AgentRepository *repo, ChatStateStore *state, SkillManager *skills,
                             phonenumber *phone, QObject *parent)
    : QObject(parent), m_repo(repo), m_state(state), m_skills(skills), m_phone(phone)
{
}


QString PromptBuilder::asRespondJson(const QString &text, const QString &agent, const QString &role)
{
    QJsonObject m;
    m["text"] = text;
    m["delay"] = 800;
    m["stickerId"] = "";
    m["photoUrl"] = "";
    m["code"] = "NULL";

    QJsonObject args;
    args["messages"] = QJsonArray{m};

    QJsonObject call;
    call["id"] = "1";
    call["role"] = role;
    call["functionName"] = "respond";
    call["agentName"] = agent;
    call["args"] = args;

    QJsonObject ctx;
    ctx["function_call_stack"] = QJsonArray{call};
    QJsonObject root;
    root["agent_controls_context"] = ctx;
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
}

QString PromptBuilder::maskKeep(const QString &text, MaskTable &table)
{
    QStringList saved;
    QString tokenized;
    int last = 0;
    auto it = kPathRe.globalMatch(text);
    while (it.hasNext()) {
        const auto m = it.next();
        tokenized += text.mid(last, m.capturedStart() - last);
        tokenized += QString("PTHKEEP%1X").arg(saved.size());
        saved << m.captured(0);
        last = m.capturedEnd();
    }
    tokenized += text.mid(last);

    QString out = m_phone->mask(tokenized, table);
    for (int i = 0; i < saved.size(); ++i)
        out.replace(QString("PTHKEEP%1X").arg(i), saved.at(i));
    return out;
}

PromptBuilder::Result PromptBuilder::build(const QString &userText, qint64 chatId,
                                           const QString &agentName, const QByteArray &imageData,
                                           const QJsonArray &chain)
{
    Result r;
    const QString role = roleFor(agentName);

    // Порядок маскирования важен (нумерация в таблице): сначала текст пользователя,
    // потом system prompt, потом история.
    r.table = m_maskTables.value(chatId);
    r.maskedUser = maskKeep(userText, r.table);

    AiRequest &req = r.request;
    req.system = buildSystem(agentName, role, chatId, r.table);
    req.maxTokens = AppConfig::instance().aiMaxTokens();
    req.temperature = 0.3;
    req.jsonMode = true;

    auto add = [&req](const QString &role_, const QString &text, const QByteArray &img = QByteArray()) {
        AiMessage m;
        m.role = role_;
        m.text = text;
        m.imageJpeg = img;
        req.messages.append(m);
    };

    // История из History/<chatId>.jsonl
    const auto oldPairs = FileManager::GetOldPairs(chatId, 10);
    r.historyPairs = oldPairs.size();
    for (const auto &e : oldPairs) {
        add("user", maskKeep(e.first, r.table));
        add("assistant", asRespondJson(maskKeep(e.second, r.table), agentName, role));
    }


    for (const QJsonValue &v : chain) {
        const QJsonObject o = v.toObject();
        add(o["role"].toString(), o["content"].toString());
    }

    add("user", r.maskedUser, imageData);

    m_maskTables[chatId] = r.table;
    return r;
}


QString PromptBuilder::buildSystem(const QString &agentName, const QString &role,
                                   qint64 chatId, MaskTable &table)
{
    const QDateTime nowDt = QDateTime::currentDateTime();
    const QString timeStr = QString("Текущие дата и время (локальные): %1, день недели: %2, unix: %3")
                                .arg(nowDt.toString("dd.MM.yyyy HH:mm:ss"),
                                     QLocale(QLocale::Russian).dayName(nowDt.date().dayOfWeek()),
                                     QString::number(nowDt.toSecsSinceEpoch()));

    const QString agentsListStr = "Доступные субагенты в системе: " + m_repo->list().join(", ");

    const QString catalog = buildPluginsCatalog();
    const QString pluginsListStr = "Доступные плагины (имя — назначение | функции):\n"
                                   + (catalog.isEmpty() ? QStringLiteral("(нет)") : catalog);

    const QString cmdStr = "Программы, разрешённые для reqCMD: "
                           + AppConfig::instance().cmdAllowlist().join(", ");

    QString system = m_repo->fullPrompt(agentName)
                     + "\n\n[СИСТЕМНАЯ СПРАВКА]\n" + timeStr + "\n"
                     + agentsListStr + "\n"
                     + pluginsListStr + "\n" + cmdStr;

    if (role == Constants::RoleOrchestrator) {
        QString extra;

        const QString files = buildFilesCatalog();
        extra += "\n\n[ФАЙЛЫ НА ДИСКЕ — реальные, новые сверху. Пути к файлам бери ТОЛЬКО отсюда или из "
                 "результатов функций, дословно. Не выдумывай пути и имена.]\n"
                 + (files.isEmpty() ? QStringLiteral("(файлов пока нет)") : files);

        const QString pinned = m_state->pinned(chatId);
        if (!pinned.isEmpty() && pinned != m_state->lastUserText(chatId)) {
            extra += "\n\n[ЗАКРЕПЛЁННАЯ ИНСТРУКЦИЯ ПОЛЬЗОВАТЕЛЯ — действует весь чат: голос, модель, формат, "
                     "правила. Бери из неё параметры. НЕ начинай выполнять её заново, если пользователь "
                     "прямо не попросил.]\n" + pinned;
        }

        const QStringList actions = m_state->actions(chatId);
        if (!actions.isEmpty())
            extra += "\n\n[ПОСЛЕДНИЕ РЕАЛЬНЫЕ ВЫЗОВЫ ФУНКЦИЙ В ЭТОМ ЧАТЕ — для справки (тексты озвучки, имена файлов, "
                     "параметры). Старые сверху.]\n" + actions.join("\n");

        extra += "\n\n[ПРАВИЛО] Если пользователь просит действие, отвечай вызовом функции, а не текстом «Готово». "
                 "Об успехе сообщай только после [РЕЗУЛЬТАТ ИНСТРУМЕНТА] с реальным путём.";

        system += maskKeep(extra, table);
    }
    system += "\n\n[ФОРМАТ ОТВЕТА] Отвечай ТОЛЬКО JSON, без текста вне JSON. "
              "Чтобы написать пользователю, вызови respond:\n"
              + asRespondJson("текст ответа", agentName, role)
              + "\nДругие функции вызывай так же: {id, role, functionName, agentName, args} "
                "внутри agent_controls_context.function_call_stack.";

    return system;
}

QString PromptBuilder::buildFilesCatalog() const
{
    struct F { QString path; QDateTime mt; qint64 size; };
    static const QStringList exts = {"mp4", "mov", "mp3", "wav", "m4a", "ogg",
                                     "png", "jpg", "jpeg", "webp", "srt"};
    QList<F> files;
    QDirIterator it(pluginDataRoot(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo fi = it.fileInfo();
        if (!exts.contains(fi.suffix().toLower()))
            continue;
        files.append({fi.absoluteFilePath(), fi.lastModified(), fi.size()});
    }
    std::sort(files.begin(), files.end(), [](const F &a, const F &b) { return a.mt > b.mt; });

    const int limit = AppConfig::instance().filesCatalogLimit();
    if (files.size() > limit)
        files = files.mid(0, limit);

    QStringList lines;
    for (const F &f : std::as_const(files))
        lines << QDir::toNativeSeparators(f.path) + "  | " + QString::number(f.size / 1024) + " КБ | "
                     + f.mt.toString("dd.MM HH:mm");
    return lines.join("\n");
}

QString PromptBuilder::buildPluginsCatalog() const
{
    static const QRegularExpression titleRe(QStringLiteral("^#\\s+(.+)$"),
                                            QRegularExpression::MultilineOption);
    static const QRegularExpression fnRe(
        QStringLiteral("^#{2,3}\\s*(?:Функция|Function)\\s*:?\\s*`?([A-Za-z_]\\w*)`?"),
        QRegularExpression::MultilineOption | QRegularExpression::CaseInsensitiveOption);

    QStringList lines;
    for (const QString &plugin : m_skills->listPlugins()) {
        const QString skill = m_skills->getSkilsFile(plugin);
        if (skill.isEmpty())
            continue;

        const QString title = titleRe.match(skill).captured(1).trimmed();

        QStringList fns;
        auto it = fnRe.globalMatch(skill);
        while (it.hasNext())
            fns << it.next().captured(1);

        lines << "- " + plugin
                     + (title.isEmpty() ? QString() : " — " + title)
                     + (fns.isEmpty() ? QString() : " | функции: " + fns.join(", "));
    }
    return lines.join("\n");
}
