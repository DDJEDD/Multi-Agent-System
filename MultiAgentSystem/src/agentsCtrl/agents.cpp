#include "agents.h"
#include "agentsrepository.h"
#include "chatstatestore.h"
#include "promptbuilder.h"
#include "toolchain.h"
#include "tooldispatcher.h"
#include "../ai/aimanager.h"
#include "../ai/jsonparser.h"
#include "../core/appconfig.h"
#include "../core/filemanager.h"
#include "../core/skillmanager.h"
#include "../tools/cmdtool.h"
#include "../tools/coretools.h"
#include "../tools/crontools.h"
#include "../tools/pluginrunner.h"
#include "../tools/sitetool.h"
#include "../tools/telegramtools.h"
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QTimer>

// Текст ответа модели из конверта AiResult::toEnvelope()
static QString responseText(const QJsonObject &r)
{
    return r["choices"].toArray().at(0).toObject()["message"].toObject()["content"].toString();
}

// Пока здесь; позже уедет в ResponseDispatcher вместе с handleMessagesPayload
static AggregatedMessages MessageAggregator(const QVariantList &msgList)
{
    AggregatedMessages result;
    const int maxDelay = AppConfig::instance().maxMessageDelayMs();

    for (const QVariant &item : msgList) {
        const QVariantMap msgMap = item.toMap();

        const QString text = msgMap.value("text").toString().trimmed();
        const int delay = qBound(0, msgMap.value("delay", 0).toInt(), maxDelay);

        QString stickerId;
        if (msgMap.contains("stickerId"))
            stickerId = msgMap.value("stickerId").toString().trimmed();
        else if (msgMap.contains("sticker"))
            stickerId = msgMap.value("sticker").toString().trimmed();

        const QString photoUrl = msgMap.value("photoUrl").toString().trimmed();

        if (text.isEmpty() && stickerId.isEmpty() && photoUrl.isEmpty())
            continue;

        QString code = msgMap.value("code").toString().trimmed();
        if (code.compare("NULL", Qt::CaseInsensitive) == 0)
            code.clear();

        DelayedMessage dMsg;
        dMsg.text = text;
        dMsg.stickerId = stickerId;
        dMsg.delay = delay;
        dMsg.photoUrl = photoUrl;
        dMsg.code = code;
        result.messages.append(dMsg);

        if (!text.isEmpty()) {
            if (!result.fullAiResponse.isEmpty())
                result.fullAiResponse += "\n";
            result.fullAiResponse += text;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// создание и связывание компонентов
// ---------------------------------------------------------------------------

agents::agents(QObject *parent) : QObject(parent)
{
    qInfo() << "[Agents] создан:" << this;

    m_phone = new phonenumber(this);
    m_skills = new SkillManager(this);

    m_ai = new AiManager(AppConfig::configPath(), this);
    if (!m_ai->isConfigured())
        qWarning() << "ВНИМАНИЕ: ни у одного AI-провайдера нет api_key (config.ini / переменные окружения)";

    m_repo = new AgentRepository(this);
    m_state = new ChatStateStore(this);
    m_chain = new ToolChain(this);
    m_prompt = new PromptBuilder(m_repo, m_state, m_skills, m_phone, this);
    m_dispatcher = new ToolDispatcher(m_chain, m_state, m_skills, this);
    m_cron = new CronWorker(this);

    // Инструменты регистрируются в диспетчере
    m_core = new CoreTools(m_repo, m_state, m_skills, m_chain, this);
    m_core->registerTo(*m_dispatcher);
    m_cmd = new CmdTool(this);
    m_cmd->registerTo(*m_dispatcher);
    m_site = new SiteTool(this);
    m_site->registerTo(*m_dispatcher);
    m_cronTools = new CronTools(m_cron, m_repo, this);
    m_cronTools->registerTo(*m_dispatcher);
    m_plugins = new PluginRunner(m_skills, this);
    m_plugins->registerTo(*m_dispatcher);
    m_tg = new TelegramTools(this);
    m_tg->registerTo(*m_dispatcher);

    // Цепочка просит новый запрос к модели
    connect(m_chain, &ToolChain::nextRequest, this,
            [this](const QString &text, qint64 chatId, const QString &agent,
                   MessageSource src, const QByteArray &img) {
                sendRequest(text, chatId, agent, src, 0, img);
            });
    connect(m_chain, &ToolChain::errorOccurred, this, &agents::requestError);

    // Диспетчер
    connect(m_dispatcher, &ToolDispatcher::thinkingContext, this, &agents::requestThinkingContext);
    connect(m_dispatcher, &ToolDispatcher::messagesReady, this,
            [this](const QVariantMap &args, qint64 chatId, const QString &caller, MessageSource src) {
                handleMessagesPayload(args, chatId, caller, m_state->lastUserText(chatId), src);
            });

    // Входящие от Telegram-юзербота.
    // TODO: заменить Telegram на отдельный MessageSource::TelegramUser, иначе respond уйдёт в TgBot
    connect(m_tg, &TelegramTools::incoming, this,
            [this](const QString &agent, qint64 chatId, const QString &prompt) {
                reqAgent(prompt, chatId, agent, MessageSource::Telegram, 0);
            });

    // Репозиторий -> закрыть Telegram-клиентов удалённых и переименованных агентов
    connect(m_repo, &AgentRepository::agentRemoved, m_tg, &TelegramTools::dropClient);
    connect(m_repo, &AgentRepository::agentRenamed, this,
            [this](const QString &oldName, const QString &) { m_tg->dropClient(oldName); });

    connect(m_cron, &CronWorker::jobDue, this, &agents::onCronJobDue);

    // Запускаем только когда всё создано и связано
    m_tg->start(m_repo->list());
    m_cron->start();
}

// ---------------------------------------------------------------------------
// настройки AI и делегаты для UI
// ---------------------------------------------------------------------------

void agents::reloadAi()
{
    if (m_ai)
        m_ai->reload();
}

void agents::setAiModel(const QString &model)
{
    const QString m = model.trimmed();
    if (m.isEmpty())
        return;
    const QString provider = m_ai->activeTarget().section(':', 0, 0);
    QSettings s(AppConfig::configPath(), QSettings::IniFormat);
    s.setValue("provider_" + provider + "/model", m);
    s.sync();
    m_ai->reload();
}

void agents::SetkAiMaxTokens(int tokenum)
{
    if (tokenum <= 0)
        return;
    AppConfig::instance().setAiMaxTokens(tokenum);
}

bool agents::isValidName(const QString &name) { return AgentRepository::isValidName(name); }
QStringList agents::listAgents() const { return m_repo->list(); }
void agents::createAgent(const QString &name, const QString &purpose) { m_repo->create(name, purpose); }
bool agents::deleteAgent(const QString &name) { return m_repo->remove(name); }
void agents::changeAgentName(const QString &o, const QString &n) { m_repo->rename(o, n); }
QString agents::getAgentPath(const QString &a) const { return m_repo->path(a); }
QString agents::getFile(const QString &a, const QString &f) const { return m_repo->readFile(a, f); }
QString agents::getFullPrompt(const QString &a) const { return m_repo->fullPrompt(a); }

void agents::editFile(const QString &agentName, const QString &content, const QString &fileToEdit)
{
    m_repo->writeFile(agentName, fileToEdit, content);
}

// ---------------------------------------------------------------------------
// доставка пользователю
// ---------------------------------------------------------------------------

// Единственное место, где решается, в какой канал уходит ответ.
// Неизвестный источник молча ничего не отправляет.
void agents::deliver(qint64 chatId, MessageSource src, const QList<DelayedMessage> &msgs)
{
    if (chatId == 0 || msgs.isEmpty())
        return;
    if (src == MessageSource::Telegram)
        emit requestSendMessagesDelayed(chatId, msgs);
    else if (src == MessageSource::UI)
        emit requestSendMessagesToUIDelayed(chatId, msgs);
}

// Ошибку видят и логи/сигнал, и пользователь в UI
void agents::reportError(const QString &type, const QString &msg, qint64 chatId, MessageSource src)
{
    qWarning() << "[Agents]" << type << msg;
    emit requestError(type, msg);

    if (src == MessageSource::UI) {
        DelayedMessage m;
        m.text = "⚠ " + msg;
        deliver(chatId, src, {m});
    }
}

// ---------------------------------------------------------------------------
// конвейер запроса
// ---------------------------------------------------------------------------

void agents::reqAgent(const QString &userText, qint64 chatId, const QString &agentName,
                      MessageSource source, int retryCount, const QByteArray &imageData)
{
    if (retryCount == 0) {
        m_chain->beginTurn(chatId, agentName);
        m_state->clearPendingCode(chatId);
        m_state->setLastUserText(chatId, userText);

        if (agentName == Constants::kMainAgentName) {
            if (userText.trimmed().compare(QStringLiteral("/reset"), Qt::CaseInsensitive) == 0) {
                m_state->reset(chatId);
                DelayedMessage m;
                m.text = "Закреплённая инструкция и журнал вызовов этого чата сброшены.";
                m.delay = 300;
                deliver(chatId, source, {m});
                return;
            }
            m_state->pinIfLong(chatId, userText);
        }
    }
    sendRequest(userText, chatId, agentName, source, retryCount, imageData);
}

void agents::sendRequest(const QString &userText, qint64 chatId, const QString &agentName,
                         MessageSource source, int retryCount, const QByteArray &imageData)
{
    if (!m_ai->isConfigured()) {
        reportError("AI_KEY_NOT_FOUND", "Не настроен ни один AI-провайдер (api_key в config.ini)!",
                    chatId, source);
        return;
    }
    if (!m_repo->exists(agentName)) {
        reportError("AGENT_NOT_FOUND", "Агент не найден: " + agentName, chatId, source);
        return;
    }

    const auto built = m_prompt->build(userText, chatId, agentName, imageData,
                                       m_chain->messages(chatId, agentName));

    qDebug() << "[Agents] system prompt:" << built.request.system.size()
             << "символов; сообщений в запросе:" << built.request.messages.size()
             << "(история" << built.historyPairs << "пар)";
    qDebug() << "[Agents] текущее сообщение:" << built.maskedUser.left(300);

    const MaskTable table = built.table;
    const QString maskedUser = built.maskedUser;

    m_ai->request(built.request, agentName,
                  [this, chatId, userText, maskedUser, agentName, source, imageData, table, retryCount]
                  (const QJsonObject &response) {
                      if (RetryReq(response, retryCount, userText, chatId, agentName, source, imageData))
                          return;

                      if (response.contains("error")) {
                          QString msg = response["error"].toObject()["message"].toString();
                          if (msg.isEmpty())
                              msg = QStringLiteral("Неизвестная ошибка AI");
                          reportError("AI_ERROR", msg, chatId, source);
                          return;
                      }

                      m_chain->appendExchange(chatId, agentName, maskedUser, responseText(response));

                      checkreq(response, chatId, table, source, agentName);
                  });
}

bool agents::RetryReq(const QJsonObject &response, int retryCount, const QString &userText,
                      qint64 chatId, const QString &agentName, MessageSource source,
                      const QByteArray &imageData)
{
    if (!response.contains("error"))
        return false;

    const QJsonValue errVal = response["error"];
    QString type, code, message;
    int httpCode = 0;

    if (errVal.isObject()) {
        const QJsonObject err = errVal.toObject();
        type = err["type"].toString();
        message = err["message"].toString();
        if (err["code"].isString())
            code = err["code"].toString();
        else
            httpCode = err["code"].toInt();
    } else if (errVal.isString()) {
        code = errVal.toString();
    }

    const QString errLabel = !code.isEmpty() ? code
                             : !type.isEmpty() ? type
                                               : QString::number(httpCode);

    if (httpCode == 401) {
        reportError("AI_AUTH_ERROR", "Неверный API key. " + message, chatId, source);
        return true;
    }
    if (httpCode == 402) {
        reportError("AI_NO_CREDITS", "На аккаунте закончились кредиты. " + message, chatId, source);
        return true;
    }

    const bool isRetryable = (code == "rate_limit_exceeded"
                              || type == "server_error"
                              || type == "overloaded_error"
                              || httpCode == 408 || httpCode == 429
                              || httpCode == 500 || httpCode == 502
                              || httpCode == 503 || httpCode == 504);
    if (!isRetryable)
        return false;

    const auto &cfg = AppConfig::instance();
    if (retryCount < cfg.maxRetries()) {
        const int delayMs = cfg.retryBaseDelayMs() * (1 << retryCount);
        qWarning() << "[Agents] Ошибка" << errLabel << "от AI, повтор через" << delayMs
                   << "мс. Попытка №" << (retryCount + 1) << "из" << cfg.maxRetries();

        QTimer::singleShot(delayMs, this,
                           [this, userText, chatId, agentName, source, imageData, retryCount]() {
                               sendRequest(userText, chatId, agentName, source, retryCount + 1, imageData);
                           });
        return true;
    }

    qWarning() << "[Agents] Исчерпаны попытки повтора после ошибки" << errLabel;
    reportError("AI_UNAVAILABLE", "Сервис AI временно недоступен, попробуйте позже.", chatId, source);
    return true;
}

void agents::checkreq(const QJsonObject &response, qint64 chatId, const MaskTable &table,
                      MessageSource source, const QString &agentName)
{
    QString err;
    auto optCalls = JSONParser::parse(response, table, *m_phone, &err);

    if (!optCalls.has_value() || optCalls->isEmpty()) {
        qWarning() << "Ответ AI:"
                   << QJsonDocument(response).toJson(QJsonDocument::Compact).left(500);
        reportError("AI_ERROR",
                    err.isEmpty() ? QStringLiteral("Не удалось разобрать ответ модели или стек вызовов пуст.")
                                  : err,
                    chatId, source);
        return;
    }

    qDebug().noquote() << "Ответ от модели (текст):" << responseText(response).left(1000);

    const QString role = roleFor(agentName);
    const QList<AgentCall> &calls = *optCalls;

    // Сколько результатов инструментов ждать, прежде чем снова спросить модель
    int expected = 0;
    for (const AgentCall &c : calls)
        if (c.functionName != "respond")
            ++expected;
    m_chain->expectResults(chatId, agentName, expected);

    for (const AgentCall &call : calls) {
        if (call.agentName != agentName || call.role != role)
            qDebug() << "[Agents] модель указала agentName/role" << call.agentName << call.role
                     << "— проигнорировано, используется" << agentName << role;
        m_dispatcher->execute(call.functionName, agentName, call.args, role, chatId, source);
    }
}

void agents::handleMessagesPayload(const QVariantMap &args, qint64 chatId,
                                   const QString &callerAgentName, const QString &userText,
                                   MessageSource source)
{
    if (!args.contains("messages"))
        return;

    if (m_chain->isDelegated(chatId, callerAgentName)) {
        qDebug() << "[Agents] respond делегированного агента подавлен:" << callerAgentName;
        return;
    }

    AggregatedMessages agg = MessageAggregator(args.value("messages").toList());

    if (callerAgentName == Constants::kMainAgentName
        && m_state->hasPendingCode(chatId) && !agg.messages.isEmpty()) {
        const QString code = m_state->takePendingCode(chatId);
        bool hasCode = false;
        for (const auto &m : std::as_const(agg.messages))
            if (!m.code.isEmpty())
                hasCode = true;
        if (!hasCode)
            agg.messages.first().code = code;
    }

    deliver(chatId, source, agg.messages);

    if (!agg.fullAiResponse.isEmpty() && chatId != 0) {
        QString saved = agg.fullAiResponse;
        for (const auto &m : std::as_const(agg.messages))
            if (!m.code.isEmpty())
                saved += "\n\n```\n" + m.code + "\n```";
        QString lastUser = m_state->lastUserText(chatId);
        if (lastUser.isEmpty())
            lastUser = userText;
        FileManager::SaveMessage(chatId, lastUser, saved);
    }
}

void agents::onCronJobDue(const CronJob &j)
{
    if (!m_repo->exists(j.agentName)) {
        qWarning() << "[Cron] агент не найден, задача пропущена:" << j.id << j.agentName;
        return;
    }
    qInfo() << "[Cron] запуск" << j.id << j.expr << "->" << j.agentName;
    const QString prompt = QString("[CRON %1] Сработала запланированная задача. Выполни её сейчас: %2")
                               .arg(j.id, j.prompt);
    reqAgent(prompt, j.chatId, j.agentName, j.source, 0);
}
