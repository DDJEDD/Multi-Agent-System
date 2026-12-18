#include "mainwindow.h"
#include "agentsCtrl/agents.h"      // поправь пути под свою структуру
#include "telegramCtrl/tgbot.h"
#include <QApplication>
#include <QDebug>
#include <QSslSocket>

int main(int argc, char *argv[])
{
    qputenv("QT_ASSUME_STDERR_HAS_CONSOLE", "1");

    QApplication a(argc, argv);

    qInfo() << "SSL:" << QSslSocket::supportsSsl() << QSslSocket::sslLibraryVersionString();
    if (!QSslSocket::supportsSsl())
        qCritical() << "Нет поддержки SSL: не будут работать ни AI-провайдеры, ни Telegram Bot API";

    agents ag;
    TgBot bot(&ag);
    MainWindow w(&ag);

    QObject::connect(&w, &MainWindow::appAiKeyChanged, &ag, &agents::setAiKey);
    QObject::connect(&w, &MainWindow::appTelegramTokenChanged, &bot, &TgBot::setToken);

    w.show();
    return a.exec();
}
