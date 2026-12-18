#pragma once
#include <QFrame>
#include <QString>
#include <QLabel>
#include <QLineEdit>
#include "customwidgets.h"

class QVBoxLayout;
class QMouseEvent;

class SubagentCard : public QFrame
{
    Q_OBJECT
public:
    enum class Status { Idle, Active, Busy, Error };

    SubagentCard(const QString &id, const QString &name, QWidget *parent = nullptr);

    QString id() const { return m_id; }
    QString name() const;
    void setName(const QString &name);

    QString role() const { return m_role; }
    void setRole(const QString &role);

    void setStatus(Status status);
    void setAgentEnabled(bool enabled);
    void setCollapsed(bool collapsed);
    void setSelected(bool selected);

signals:
    void clicked(const QString &id);
    void nameEdited(const QString &id, const QString &newName);
    void enabledToggled(const QString &id, bool enabled);
    void settingsRequested(const QString &id);

protected:
    void mousePressEvent(QMouseEvent *event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent *event) override;
#else
    void enterEvent(QEvent *event) override;
#endif
    void leaveEvent(QEvent *event) override;

private:
    void applyCardStyle();
    void applyStatusStyle();
    void refreshRolePreview();

    QString m_id;
    QString m_role;
    Status m_status = Status::Idle;
    bool m_enabled = true;
    bool m_selected = false;
    bool m_hovered = false;
    bool m_collapsed = false;

    QVBoxLayout *m_outer = nullptr;
    AgentAvatar *m_avatar = nullptr;
    QLabel *m_statusDot = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    ToggleSwitch *m_toggleSwitch = nullptr;
    AnimatedIconButton *m_settingsButton = nullptr;
    ClickableLabel *m_roleLabel = nullptr;
    ClickableLabel *m_statusLabel = nullptr;
};
