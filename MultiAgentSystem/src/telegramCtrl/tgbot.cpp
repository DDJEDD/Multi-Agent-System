#include "tgbot.h"
#include "../agentsCtrl/agentconstants.h"
#include "../core/appconfig.h"
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTimer>

namespace {

constexpr int kMaxAgeSec = 60;
constexpr int kTextLimit = 4000;
constexpr int kCodeChunk = 3000;
constexpr int kCaptionLimit = 1024;
constexpr qint64 kMaxFileBytes = 50LL * 1024 * 1024;
constexpr int kPollTimeoutSec = 30;

bool isOk(const QJsonObject &r) { return r.value("ok").toBool(); }

QString iniString(const QVariant &v)
{
    return v.typeId() == QMetaType::QStringList ? v.toStringList().join(",") : v.toString();
}


QStringList splitText(const QString &text, int maxLen)
{
    QStringList out;
    QString rest = text;
    while (rest.size() > maxLen) {
        int cut = rest.lastIndexOf('\n', maxLen);
        if (cut < maxLen / 2)
            cut = rest.lastIndexOf(' ', maxLen);
        if (cut < maxLen / 2)
            cut = maxLen;
        out << rest.left(cut);
        rest = rest.mid(cut);
        if (rest.startsWith('\n'))
            rest.remove(0, 1);
    }
    out << rest;

    QStringList clean;
    for (const QString &p : std::as_const(out))
        if (!p.trimmed().isEmpty())
            clean << p;
    return clean;
}


QString allowedMediaPath(const QString &raw)
{
    static const QStringList exts = {"mp4", "mov", "mp3", "wav", "m4a", "ogg",
                                     "png", "jpg", "jpeg", "webp", "srt"};
    const QFileInfo fi(QDir::fromNativeSeparators(raw.trimmed()));
    if (!fi.isAbsolute() || !fi.isFile() || !exts.contains(fi.suffix().toLower())
        || fi.size() > kMaxFileBytes)
        return QString();

    const QString root = QFileInfo(QString(APP_SRC_DIR) + "/PluginData").canonicalFilePath();
    const QString canon = fi.canonicalFilePath();
    if (root.isEmpty() || !canon.startsWith(root + "/"))
        return QString();
    return canon;
}

// URL или file_id (но не путь на диске)
bool looksRemote(const QString &ref)
{
    return ref.startsWith("http://", Qt::CaseInsensitive)
    || ref.startsWith("https://", Qt::CaseInsensitive)
        || (!ref.contains('/') && !ref.contains('\\') && !ref.contains('.'));
}

void mediaKind(const QString &suffix, QString &method, QString &field)
{
    const QString s = suffix.toLower();
    if (s == "png" || s == "jpg" || s == "jpeg" || s == "webp") { method = "sendPhoto"; field = "photo"; }
    else if (s == "mp4" || s == "mov")                          { method = "sendVideo"; field = "video"; }
    else if (s == "mp3" || s == "m4a")                          { method = "sendAudio"; field = "audio"; }
    else if (s == "ogg")                                        { method = "sendVoice"; field = "voice"; }
    else                                                        { method = "sendDocument"; field = "document"; }
}

}
TgBot::TgBot(agents *ag, QObject *parent)
    : QObject(parent), m_agents(ag), m_net(new QNetworkAccessManager(this))
{
    QSettings s(AppConfig::configPath(), QSettings::IniFormat);

    // Белый список: пустой = никому нельзя
    const QStringList ids = iniString(s.value("tg_bot_allowed_users")).split(',', Qt::SkipEmptyParts);
    for (const QString &id : ids)
        if (const qint64 v = id.trimmed().toLongLong())
            m_allowed.insert(v);
    if (m_allowed.isEmpty())
        qWarning() << "[TgBot] tg_bot_allowed_users пуст: бот никому не ответит. "
                      "ID отправителей будут выведены в лог.";

    m_startText = iniString(s.value("telegram/bot_start_text",
                                    "На связи Олег Сигмов, senior AI-ассистент по разработке, DevOps и системной инженерии из Sigmov LTD.")).trimmed();

    connect(m_agents, &agents::requestSendMessagesDelayed, this, &TgBot::sendMessagesDelayed);

    setToken(iniString(s.value("telegram_token")));
    if (m_token.isEmpty())
        qWarning() << "[TgBot] telegram_token не найден в config.ini";
}

void TgBot::setToken(const QString &token)
{
    m_token = token.trimmed();
    if (!m_token.isEmpty() && !m_polling) {
        m_polling = true;
        poll();
    }
}

QUrl TgBot::apiUrl(const QString &method) const
{
    return QUrl(QStringLiteral("https://api.telegram.org/bot%1/%2").arg(m_token, method));
}

// Токен лежит в URL, а QNetworkReply::errorString() его печатает. В лог только без токена.
QString TgBot::redact(QString s) const
{
    if (!m_token.isEmpty())
        s.replace(m_token, QStringLiteral("<token>"));
    return s;
}

void TgBot::watch(QNetworkReply *reply, ApiCb cb)
{
    connect(reply, &QNetworkReply::finished, this, [this, reply, cb]() {
        reply->deleteLater();
        QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object();
        if (obj.isEmpty()) {            // сеть / таймаут / не JSON
            obj["ok"] = false;
            obj["error_code"] = 0;
            obj["description"] = redact(reply->errorString());
        }
        cb(obj);
    });
}

void TgBot::call(const QString &method, const QJsonObject &body, ApiCb cb, int timeoutMs, int attempt)
{
    QNetworkRequest req(apiUrl(method));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setTransferTimeout(timeoutMs);

    QNetworkReply *reply = m_net->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    watch(reply, [this, method, body, cb, timeoutMs, attempt](const QJsonObject &r) {
        if (r.value("error_code").toInt() == 429 && attempt < 3) {
            const int wait = qBound(1, r["parameters"].toObject()["retry_after"].toInt(1), 30);
            qWarning() << "[TgBot] 429 на" << method << "- повтор через" << wait << "с";
            QTimer::singleShot(wait * 1000, this, [this, method, body, cb, timeoutMs, attempt]() {
                call(method, body, cb, timeoutMs, attempt + 1);
            });
            return;
        }
        cb(r);
    });
}

void TgBot::upload(const QString &method, const QString &field, const QString &path,
                   const QMap<QString, QString> &params, ApiCb cb)
{
    auto *mp = new QHttpMultiPart(QHttpMultiPart::FormDataType);

    for (auto it = params.cbegin(); it != params.cend(); ++it) {
        QHttpPart p;
        p.setHeader(QNetworkRequest::ContentDispositionHeader,
                    QStringLiteral("form-data; name=\"%1\"").arg(it.key()));
        p.setBody(it.value().toUtf8());
        mp->append(p);
    }

    auto *file = new QFile(path, mp);
    if (!file->open(QIODevice::ReadOnly)) {
        delete mp;
        cb(QJsonObject{{"ok", false}, {"error_code", 0},
                       {"description", QStringLiteral("не удалось открыть файл")}});
        return;
    }

    QHttpPart fp;
    fp.setHeader(QNetworkRequest::ContentDispositionHeader,
                 QStringLiteral("form-data; name=\"%1\"; filename=\"%2\"")
                     .arg(field, QFileInfo(path).fileName()));
    fp.setBodyDevice(file);
    mp->append(fp);

    QNetworkRequest req(apiUrl(method));
    req.setTransferTimeout(180000);
    QNetworkReply *reply = m_net->post(req, mp);
    mp->setParent(reply);
    watch(reply, std::move(cb));
}

void TgBot::downloadFile(const QString &fileId, std::function<void(const QByteArray &)> cb)
{
    call("getFile", QJsonObject{{"file_id", fileId}}, [this, cb](const QJsonObject &r) {
        const QString filePath = r["result"].toObject()["file_path"].toString();
        if (!isOk(r) || filePath.isEmpty()) {
            qWarning() << "[TgBot] getFile:" << r.value("description").toString();
            cb(QByteArray());
            return;
        }

        QNetworkRequest req(QUrl(QStringLiteral("https://api.telegram.org/file/bot%1/%2")
                                     .arg(m_token, filePath)));
        req.setTransferTimeout(60000);
        QNetworkReply *rep = m_net->get(req);
        connect(rep, &QNetworkReply::finished, this, [this, rep, cb]() {
            rep->deleteLater();
            const int status = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (rep->error() != QNetworkReply::NoError || status != 200) {
                qWarning() << "[TgBot] скачивание файла:" << status << redact(rep->errorString());
                cb(QByteArray());
                return;
            }
            cb(rep->readAll());
        });
    });
}

void TgBot::poll()
{
    if (m_token.isEmpty()) {
        m_polling = false;
        return;
    }

    const QJsonObject body{{"timeout", kPollTimeoutSec},
                           {"offset", m_offset},
                           {"allowed_updates", QJsonArray{"message"}}};

    call("getUpdates", body, [this](const QJsonObject &r) {
        if (!isOk(r)) {
            const int code = r.value("error_code").toInt();
            if (code == 401) {
                qCritical() << "[TgBot] неверный telegram_token, опрос остановлен";
                m_polling = false;
                return;
            }
            if (code == 409)
                qWarning() << "[TgBot] 409: этот токен уже опрашивает другой экземпляр (или стоит webhook)";

            m_fails = qMin(m_fails + 1, 6);
            const int delay = 1000 << m_fails;
            qWarning() << "[TgBot] getUpdates:" << code << r.value("description").toString()
                       << "- повтор через" << delay << "мс";
            QTimer::singleShot(delay, this, &TgBot::poll);
            return;
        }

        m_fails = 0;
        for (const QJsonValue &v : r.value("result").toArray()) {
            const QJsonObject update = v.toObject();
            m_offset = update["update_id"].toInteger() + 1;
            handleMessage(update["message"].toObject());
        }
        m_skipOld = false;
        QTimer::singleShot(0, this, &TgBot::poll);
    }, (kPollTimeoutSec + 15) * 1000);
}

void TgBot::handleMessage(const QJsonObject &msg)
{
    if (msg.isEmpty() || !m_agents)
        return;

    const QJsonObject chat = msg["chat"].toObject();
    const QJsonObject from = msg["from"].toObject();
    const qint64 chatId = chat["id"].toInteger();
    const qint64 userId = from["id"].toInteger();

    if (chatId == 0 || chat["type"].toString() != "private" || from["is_bot"].toBool())
        return;

    if (!m_allowed.contains(userId)) {
        qWarning() << "[TgBot] сообщение от неразрешённого userId" << userId
                   << "@" + from["username"].toString() << "- проигнорировано";
        return;
    }

    if (m_skipOld && QDateTime::currentSecsSinceEpoch() - msg["date"].toInteger() > kMaxAgeSec)
        return;

    const QString caption = msg["caption"].toString();
    const QString text = (caption.isEmpty() ? msg["text"].toString() : caption).trimmed();

    if (text == "/start" || text.startsWith("/start ") || text.startsWith("/start@")) {
        sendText(chatId, m_startText);
        return;
    }

    const QJsonArray photos = msg["photo"].toArray();
    if (!photos.isEmpty()) {
        const QString fileId = photos.last().toObject()["file_id"].toString();
        const QString prompt = text.isEmpty() ? QStringLiteral("Что на этой картинке?") : text;

        startTyping(chatId);
        downloadFile(fileId, [this, chatId, prompt](const QByteArray &img) {
            if (img.isEmpty()) {
                stopTyping(chatId);
                sendText(chatId, QStringLiteral("Ошибка при обработке изображения."));
                return;
            }
            m_agents->reqAgent(prompt, chatId, Constants::kMainAgentName,
                               MessageSource::Telegram, 0, img);
        });
        return;
    }

    if (text.isEmpty())
        return;

    startTyping(chatId);
    m_agents->reqAgent(text, chatId, Constants::kMainAgentName, MessageSource::Telegram);
}

void TgBot::sendChatAction(qint64 chatId)
{
    call("sendChatAction", QJsonObject{{"chat_id", chatId}, {"action", "typing"}},
         [](const QJsonObject &) {}, 10000);
}

void TgBot::startTyping(qint64 chatId)
{
    Typing &t = m_typing[chatId];
    if (!t.timer) {
        t.timer = new QTimer(this);
        connect(t.timer, &QTimer::timeout, this, [this, chatId]() {
            Typing &tt = m_typing[chatId];
            if (++tt.ticks > 15) {          // ~60 с, дальше не держим
                tt.timer->stop();
                return;
            }
            sendChatAction(chatId);
        });
    }
    t.ticks = 0;
    t.timer->start(4000);                   // Telegram гасит индикатор через ~5 с
    sendChatAction(chatId);
}

void TgBot::stopTyping(qint64 chatId)
{
    const auto it = m_typing.constFind(chatId);
    if (it != m_typing.constEnd() && it->timer)
        it->timer->stop();
}

void TgBot::enqueue(qint64 chatId, int delayMs, Run run)
{
    Task t;
    t.delayMs = delayMs;
    t.run = std::move(run);
    m_queues[chatId].tasks.enqueue(std::move(t));
}

void TgBot::pump(qint64 chatId)
{
    ChatQueue &q = m_queues[chatId];
    if (q.busy || q.tasks.isEmpty())
        return;

    q.busy = true;
    const Task t = q.tasks.dequeue();

    QTimer::singleShot(qMax(0, t.delayMs), this, [this, chatId, t]() {
        t.run([this, chatId]() {
            m_queues[chatId].busy = false;
            pump(chatId);
        });
    });
}

void TgBot::sendText(qint64 chatId, const QString &text)
{
    for (const QString &part : splitText(text, kTextLimit))
        enqueue(chatId, 0, [this, chatId, part](Done done) { sendChunk(chatId, part, part, done); });
    pump(chatId);
}

void TgBot::sendMessagesDelayed(qint64 chatId, const QList<DelayedMessage> &messages)
{
    if (messages.isEmpty())
        return;
    stopTyping(chatId);

    bool firstMsg = true;
    for (const DelayedMessage &m : messages) {

        int delay = firstMsg ? 0 : m.delay;
        firstMsg = false;
        auto push = [&](Run run) { enqueue(chatId, delay, std::move(run)); delay = 0; };

        const QString text = m.text.trimmed();
        const bool captionFits = !m.photoUrl.isEmpty() && text.size() <= kCaptionLimit;

        if (!m.stickerId.isEmpty()) {
            const QString id = m.stickerId;
            push([this, chatId, id](Done done) { sendSticker(chatId, id, done); });
        }

        if (!m.photoUrl.isEmpty()) {
            const QString ref = m.photoUrl;
            const QString cap = captionFits ? text : QString();
            push([this, chatId, ref, cap](Done done) { sendMedia(chatId, ref, cap, done); });
        }

        if (!text.isEmpty() && !captionFits) {
            for (const QString &part : splitText(text, kTextLimit))
                push([this, chatId, part](Done done) { sendChunk(chatId, part, part, done); });
        }

        // code: раньше для Telegram терялся, теперь уходит отдельным блоком
        if (!m.code.isEmpty()) {
            for (const QString &part : splitText(m.code, kCodeChunk)) {
                const QString html = "<pre>" + part.toHtmlEscaped() + "</pre>";
                push([this, chatId, html, part](Done done) { sendChunk(chatId, html, part, done); });
            }
        }
    }
    pump(chatId);
}

void TgBot::sendChunk(qint64 chatId, const QString &html, const QString &plain, Done done)
{
    QJsonObject body{{"chat_id", chatId}, {"text", html}};
    body["parse_mode"] = "HTML";

    call("sendMessage", body, [this, chatId, plain, done](const QJsonObject &r) {
        if (isOk(r)) {
            done();
            return;
        }
        if (r.value("error_code").toInt() == 400) {
            qWarning() << "[TgBot] HTML не принят, отправляю как текст:" << r.value("description").toString();
            call("sendMessage", QJsonObject{{"chat_id", chatId}, {"text", plain}},
                 [this, done](const QJsonObject &r2) {
                     if (!isOk(r2))
                         qWarning() << "[TgBot] sendMessage:" << r2.value("description").toString();
                     done();
                 });
            return;
        }
        qWarning() << "[TgBot] sendMessage:" << r.value("error_code").toInt()
                   << r.value("description").toString();
        done();
    });
}

void TgBot::sendSticker(qint64 chatId, const QString &stickerId, Done done)
{
    call("sendSticker", QJsonObject{{"chat_id", chatId}, {"sticker", stickerId}},
         [done](const QJsonObject &r) {
             if (!isOk(r))
                 qWarning() << "[TgBot] sendSticker:" << r.value("description").toString();
             done();
         });
}


void TgBot::sendMedia(qint64 chatId, const QString &ref, const QString &caption, Done done)
{
    auto notify = [this, chatId](const QString &msg, Done d) { sendChunk(chatId, msg, msg, d); };

    if (looksRemote(ref)) {
        QJsonObject body{{"chat_id", chatId}, {"photo", ref}};
        if (!caption.isEmpty())
            body["caption"] = caption;
        call("sendPhoto", body, [this, chatId, caption, done](const QJsonObject &r) {
            if (isOk(r)) {
                done();
                return;
            }
            qWarning() << "[TgBot] sendPhoto:" << r.value("description").toString();
            if (!caption.isEmpty())             // как раньше: хотя бы текст дойдёт
                sendChunk(chatId, caption, caption, done);
            else
                done();
        });
        return;
    }

    const QString path = allowedMediaPath(ref);
    if (path.isEmpty()) {
        qWarning() << "[TgBot] файл не отправлен (нет, не из PluginData или >50 МБ):" << ref;
        notify("⚠ Файл недоступен: " + QFileInfo(ref).fileName(), done);
        return;
    }

    QString method, field;
    mediaKind(QFileInfo(path).suffix(), method, field);

    QMap<QString, QString> params{{"chat_id", QString::number(chatId)}};
    if (!caption.isEmpty())
        params["caption"] = caption;

    upload(method, field, path, params,
           [this, chatId, path, params, method, notify, done](const QJsonObject &r) {
               if (isOk(r)) {
                   done();
                   return;
               }
               qWarning() << "[TgBot]" << method << ":" << r.value("description").toString();

               if (method == "sendPhoto") {
                   upload("sendDocument", "document", path, params,
                          [path, notify, done](const QJsonObject &r2) {
                              if (isOk(r2)) {
                                  done();
                                  return;
                              }
                              notify("⚠ Не удалось отправить файл " + QFileInfo(path).fileName(), done);
                          });
                   return;
               }
               notify("⚠ Не удалось отправить файл " + QFileInfo(path).fileName(), done);
           });
}
