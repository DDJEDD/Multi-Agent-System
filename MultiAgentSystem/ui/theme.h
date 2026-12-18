#pragma once
#include <QString>
#include <QColor>
#include <QList>

// Палитры и цветовые токены приложения.
// Использование в .cpp:  #include "theme.h"  +  using namespace Theme;
namespace Theme {

extern QString kBgWindow, kBgPanel, kBgCard, kBgInput, kBgCardHover, kBorder, kBorderSel;
extern QString kTextMain, kTextSubtle, kTextMuted;
extern QString kAccent, kAccent2, kAccentGreen, kAccentRed;
extern QString kStatusIdle, kStatusActive, kStatusBusy, kStatusError;

struct ThemePalette {
    QString bgWindow, bgPanel, bgCard, bgInput, bgCardHover, border, borderSel;
    QString textMain, textSubtle, textMuted;
    QString accent, accent2, accentGreen, accentRed;
    QString statusIdle, statusActive, statusBusy, statusError;
};

struct ThemeFamily { QString id; QString label; QString lightId; QString darkId; };

struct BaseColors { QString bg, panel, card, border, text, accent, accent2, success, danger; };

QList<ThemeFamily> themeFamilies();
QString      themeDisplayName(const QString &themeId);
BaseColors   builtinBaseColors(const QString &themeId);
QString      themeOverrideGroup(const QString &themeId);
ThemePalette paletteFor(const QString &themeName);
void         loadPalette(const QString &themeName);

QColor  lerpColor(const QColor &a, const QColor &b, qreal t);
QString iconButtonStyle(const QString &hoverColor, int fontSizePx = 12, int radiusPx = 10);
QString glassCardStyle(const char *selector, bool selected, bool hovered);

} // namespace Theme
