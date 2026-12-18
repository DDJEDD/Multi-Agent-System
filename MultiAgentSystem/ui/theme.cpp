#include "theme.h"
#include "liquidglass.h"
#include <QSettings>

namespace Theme {

namespace {

ThemePalette buildPalette(const QColor &bg, const QColor &panel, const QColor &card, const QColor &border,
                          const QColor &text, const QColor &accent, const QColor &accent2,
                          const QColor &success, const QColor &danger)
{
    const bool dark = bg.lightness() < 128;
    const QColor cardHover  = dark ? card.lighter(112) : card.darker(104);
    const QColor textSubtle = dark ? text.darker(120)  : text.lighter(140);
    const QColor textMuted  = dark ? text.darker(160)  : text.lighter(180);

    return { bg.name(), panel.name(), card.name(), card.name(), cardHover.name(), border.name(), accent.name(),
            text.name(), textSubtle.name(), textMuted.name(),
            accent.name(), accent2.name(), success.name(), danger.name(),
            textMuted.name(), success.name(), "#f9e2af", danger.name() };
}

} // namespace

QString kBgWindow;
QString kBgPanel;
QString kBgCard;
QString kBgInput;
QString kBgCardHover;
QString kBorder;
QString kBorderSel;
QString kTextMain;
QString kTextSubtle;
QString kTextMuted;
QString kAccent;
QString kAccent2;
QString kAccentGreen;
QString kAccentRed;

QString kStatusIdle;
QString kStatusActive;
QString kStatusBusy;
QString kStatusError;

QList<ThemeFamily> themeFamilies()
{
    return {
            {"neutral", "Обычная", "light", "dark"},
            {"pink",    "Pink",    "pink",  "pinkdark"},
            {"nord",    "Nord",    "nordlight", "nord"},
            {"sunset",  "Sunset",  "sunsetlight", "sunset"},
            };
}

QString themeDisplayName(const QString &themeId)
{
    if (themeId == "light")      return "Daylight";
    if (themeId == "nord")       return "Nord";
    if (themeId == "nordlight")  return "Nord Light";
    if (themeId == "sunset")     return "Sunset";
    if (themeId == "sunsetlight") return "Sunrise";
    if (themeId == "pink")       return "Sakura";
    if (themeId == "pinkdark")   return "Yozakura";
    if (themeId == "custom")     return "Пользовательская";
    return "Midnight";
}

BaseColors builtinBaseColors(const QString &themeId)
{
    if (themeId == "light")
        return { "#eef0f7", "#ffffff", "#ffffff", "#dfe2ee", "#1c1e2b", "#4c6fff", "#9c5cff", "#1fa971", "#e0446f" };
    if (themeId == "nord")
        return { "#242933", "#2e3440", "#333a47", "#434c5e", "#eceff4", "#88c0d0", "#b48ead", "#a3be8c", "#bf616a" };
    if (themeId == "nordlight")
        return { "#eceff4", "#ffffff", "#f7f9fc", "#d8dee9", "#2e3440", "#5e81ac", "#88c0d0", "#6a9955", "#b1414d" };
    if (themeId == "sunset")
        return { "#1a1420", "#241a2e", "#2b1f38", "#40304d", "#f7e9f7", "#ff8a5c", "#ff5c8a", "#7ed6a5", "#ff5c7a" };
    if (themeId == "sunsetlight")
        return { "#fdf3ea", "#ffffff", "#fff8f1", "#f0dcc8", "#3d2b1f", "#d9642a", "#c23f6e", "#4e9e6f", "#d9455f" };
    if (themeId == "pink")
        return { "#fdf0f5", "#ffffff", "#fff6fa", "#f2d7e3", "#3d1f2b", "#e0568c", "#a565c9", "#2e9e6b", "#e0483f" };
    if (themeId == "pinkdark")
        return { "#1c0f16", "#26141d", "#301a25", "#4a2536", "#f7dce8", "#ff6fa8", "#c77dff", "#4fd18f", "#ff4d6d" };
    return { "#11111b", "#181825", "#1e1e2e", "#313244", "#cdd6f4", "#89b4fa", "#cba6f7", "#a6e3a1", "#f38ba8" };
}

QString themeOverrideGroup(const QString &themeId)
{
    return themeId == "custom" ? "custom_theme" : QString("theme_%1").arg(themeId);
}

ThemePalette paletteFor(const QString &themeName)
{
    const BaseColors base = builtinBaseColors(themeName);

    QSettings settings(QString(APP_SRC_DIR) + "/config.ini", QSettings::IniFormat);
    settings.beginGroup(themeOverrideGroup(themeName));
    const QColor bg      = QColor(settings.value("bg", base.bg).toString());
    const QColor panel   = QColor(settings.value("panel", base.panel).toString());
    const QColor card    = QColor(settings.value("card", base.card).toString());
    const QColor border  = QColor(settings.value("border", base.border).toString());
    const QColor text    = QColor(settings.value("text", base.text).toString());
    const QColor accent  = QColor(settings.value("accent", base.accent).toString());
    const QColor accent2 = QColor(settings.value("accent2", base.accent2).toString());
    const QColor success = QColor(settings.value("success", base.success).toString());
    const QColor danger  = QColor(settings.value("danger", base.danger).toString());
    settings.endGroup();

    return buildPalette(bg, panel, card, border, text, accent, accent2, success, danger);
}

void loadPalette(const QString &themeName)
{
    const ThemePalette p = paletteFor(themeName);

    kBgWindow = p.bgWindow; kBgPanel = p.bgPanel; kBgCard = p.bgCard; kBgInput = p.bgInput;
    kBgCardHover = p.bgCardHover; kBorder = p.border; kBorderSel = p.borderSel;
    kTextMain = p.textMain; kTextSubtle = p.textSubtle; kTextMuted = p.textMuted;
    kAccent = p.accent; kAccent2 = p.accent2; kAccentGreen = p.accentGreen; kAccentRed = p.accentRed;
    kStatusIdle = p.statusIdle; kStatusActive = p.statusActive; kStatusBusy = p.statusBusy; kStatusError = p.statusError;

    Glass::update(QColor(p.bgWindow), QColor(p.accent));
}

QColor lerpColor(const QColor &a, const QColor &b, qreal t)
{
    return QColor::fromRgbF(a.redF()   + (b.redF()   - a.redF())   * t,
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF()  + (b.blueF()  - a.blueF())  * t,
                            a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

QString iconButtonStyle(const QString &hoverColor, int fontSizePx, int radiusPx)
{
    const QString hoverBg = Glass::css(Glass::withAlpha(QColor(hoverColor), 46));
    return QString(
               "QPushButton {"
               "   background: transparent;"
               "   border: none;"
               "   color: %1;"
               "   font-size: %4px;"
               "   border-radius: %5px;"
               "}"
               "QPushButton:hover {"
               "   background: %2;"
               "   color: %3;"
               "}"
               ).arg(kTextMuted, hoverBg, hoverColor).arg(fontSizePx).arg(radiusPx);
}

QString glassCardStyle(const char *selector, bool selected, bool hovered)
{
    const auto &g = Glass::tokens();
    QString bg = "transparent";
    QString border = "1px solid transparent";
    if (selected) {
        bg = Glass::css(g.selected);
        border = "1px solid " + Glass::css(g.stroke);
    } else if (hovered) {
        bg = Glass::css(g.hover);
    }
    return QString("%1 { background-color: %2; border: %3; border-radius: 18px; }")
        .arg(QString::fromLatin1(selector), bg, border);
}

} // namespace Theme
