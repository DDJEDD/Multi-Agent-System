#include "sitetool.h"
#include "../agentsCtrl/tooldispatcher.h"
#include "../core/requests.h"
#include <QDebug>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QPair>

SiteTool::SiteTool(QObject *parent) : QObject(parent) {}

void SiteTool::registerTo(ToolDispatcher &d)
{
    d.registerTool("reqSite", [this](const ToolContext &c) { run(c); });
}

bool SiteTool::isForbiddenHost(const QString &hostIn)
{
    QString host = hostIn.trimmed().toLower();
    if (host.isEmpty() || host.contains('/') || host.contains('@') || host.contains(' '))
        return true;

    if (host.startsWith('[')) {
        const int e = host.indexOf(']');
        if (e > 0)
            host = host.mid(1, e - 1);
    } else if (host.count(':') == 1) {
        host = host.section(':', 0, 0);
    }
    while (host.endsWith('.'))
        host.chop(1);

    if (host.isEmpty() || host == "localhost" || host.endsWith(".localhost")
        || host.endsWith(".local") || host.endsWith(".internal"))
        return true;

    QHostAddress addr;
    if (addr.setAddress(host)) {
        if (addr.isNull() || addr.isLoopback() || addr.isLinkLocal() || addr.isMulticast()
            || addr.isUniqueLocalUnicast())
            return true;
        static const QList<QPair<QHostAddress, int>> nets = {
                                                             {QHostAddress("0.0.0.0"), 8},      {QHostAddress("10.0.0.0"), 8},
                                                             {QHostAddress("100.64.0.0"), 10},  {QHostAddress("127.0.0.0"), 8},
                                                             {QHostAddress("169.254.0.0"), 16}, {QHostAddress("172.16.0.0"), 12},
                                                             {QHostAddress("192.168.0.0"), 16}};
        for (const auto &n : nets)
            if (addr.isInSubnet(n.first, n.second))
                return true;
    }
    return false;
}

void SiteTool::run(const ToolContext &c)
{
    const QString host = c.str("host");
    QString path = c.str("path");
    QString method = c.str("method").toUpper();
    if (method.isEmpty())
        method = "POST";
    if (path.isEmpty() || !path.startsWith('/'))
        path.prepend('/');

    if (isForbiddenHost(host))
        return c.fail("site", "доступ к этому хосту запрещён политикой безопасности");
    if (method != "GET" && method != "POST")
        return c.fail("site", "разрешены только GET и POST");

    const QJsonObject body = QJsonObject::fromVariantMap(c.args.value("body").toMap());
    const QJsonObject headersObj = QJsonObject::fromVariantMap(c.args.value("headers").toMap());
    QMap<QString, QString> headers;
    for (auto it = headersObj.constBegin(); it != headersObj.constEnd(); ++it)
        headers.insert(it.key(), it.value().toString());

    Requests::apiCall(this, host, path, method, body, headers,
                      [c](const QJsonObject &response) {
                          QString content;
                          if (response.contains("is_html")) {
                              content = response.value("raw_content").toString();
                              qDebug() << "[SiteTool] получен HTML страницы";
                          } else {
                              content = QString::fromUtf8(
                                  QJsonDocument(response).toJson(QJsonDocument::Compact));
                          }
                          c.result("site info", content);
                      });
}
