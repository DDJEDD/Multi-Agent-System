#pragma once
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QString>
#include <QEvent>

class QPropertyAnimation;
class QMouseEvent;
class QPaintEvent;

class ToggleSwitch : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal knobPos READ knobPos WRITE setKnobPos)
public:
    explicit ToggleSwitch(QWidget *parent = nullptr);

    bool isChecked() const { return m_checked; }
    void setChecked(bool checked, bool animate = true);

    qreal knobPos() const { return m_knobPos; }
    void setKnobPos(qreal pos);

signals:
    void toggled(bool checked);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_checked = false;
    qreal m_knobPos = 0.0;
    QPropertyAnimation *m_anim = nullptr;
};

class AnimatedIconButton : public QPushButton
{
    Q_OBJECT
    Q_PROPERTY(qreal spin READ spin WRITE setSpin)
public:
    AnimatedIconButton(const QString &glyph, const QString &baseColor,
                       const QString &hoverColor, QWidget *parent = nullptr);

    qreal spin() const { return m_spin; }
    void setSpin(qreal degrees);

protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent *event) override;
#else
    void enterEvent(QEvent *event) override;
#endif
    void leaveEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_glyph;
    QString m_baseColor;
    QString m_hoverColor;
    QPropertyAnimation *m_anim = nullptr;
    qreal m_spin = 0.0;
};

class AgentAvatar : public QWidget
{
    Q_OBJECT
public:
    explicit AgentAvatar(QWidget *parent = nullptr);
    void setAgentName(const QString &name);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_initials;
    int m_paletteIndex = 0;
};

class ClickableLabel : public QLabel
{
    Q_OBJECT
public:
    explicit ClickableLabel(QWidget *parent = nullptr);
    explicit ClickableLabel(const QString &text, QWidget *parent = nullptr);

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;
};

class ClickableFrame : public QFrame
{
    Q_OBJECT
public:
    explicit ClickableFrame(QWidget *parent = nullptr);
    void setSelected(bool selected);

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent *event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent *event) override;
#else
    void enterEvent(QEvent *event) override;
#endif
    void leaveEvent(QEvent *event) override;

private:
    void applyStyle();
    bool m_selected = false;
    bool m_hovered = false;
};
