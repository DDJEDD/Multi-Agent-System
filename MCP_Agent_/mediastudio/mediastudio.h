#pragma once

#include "workflowcanvas.h"

#include <QStringList>
#include <QWidget>

class QKeyEvent;
class QDragEnterEvent;
class QDropEvent;

// Отдельный модуль студии: медиатека, монтаж фото и видео, экспорт.
class MediaStudio : public QWidget
{
    Q_OBJECT
public:
    explicit MediaStudio(const WorkflowPalette &palette, QWidget *parent = nullptr);
    ~MediaStudio() override;

    void applyTheme(const WorkflowPalette &palette);
    void activate();

    // Принять файлы из чата любого агента: кладёт в медиатеку и на таймлайн.
    int openFromChat(const QStringList &paths, const QString &sourceLabel = QString());
    static QStringList mediaPathsInText(const QString &text);

signals:
    void statusMessage(const QString &text);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    class Impl;
    Impl *d = nullptr;
};
