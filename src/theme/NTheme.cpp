#include <QApplication>
#include <QImage>
#include <QPaintEngine>
#include <QPainterPath>
#include <QPalette>
#include <QRadialGradient>
#include <QStyleHints>
#include <QtNativeUI/NTheme.h>
#include "../private/ntheme_p.h"

Q_SINGLETON_CREATE_CPP(NTheme)
NTheme::NTheme(QObject* parent) : QObject(parent), d_ptr(new NThemePrivate(this)) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(qApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme) {
        d_ptr->invalidateSystemCache();
        d_ptr->invalidateColorCache();

        updateThemeState();
        if (d_ptr->_themeMode == NThemeType::ThemeMode::System) {
            emit themeModeChanged(d_ptr->_themeMode);
        }
    });
    connect(qApp, &QApplication::paletteChanged, this, [this]() {
        d_ptr->invalidateSystemCache();
        d_ptr->invalidateColorCache();

        if (d_ptr->_useSystemAccentColor) {
            QColor newAccentColor = d_ptr->detectSystemAccentColor();
            if (newAccentColor.isValid() && newAccentColor != d_ptr->_systemAccentColor) {
                d_ptr->_systemAccentColor = newAccentColor;
                setAccentColor(newAccentColor);
                emit systemAccentColorChanged(newAccentColor);
            }
        }
    });
#else
    connect(qApp, &QApplication::paletteChanged, this, [this]() {
        d_ptr->invalidateSystemCache();
        d_ptr->invalidateColorCache();
        d_ptr->invalidateShadowCache();

        updateThemeState();
        if (d_ptr->_themeMode == NThemeType::ThemeMode::System) {
            emit themeModeChanged(d_ptr->_themeMode);
        }
        if (d_ptr->_useSystemAccentColor) {
            QColor newAccentColor = d_ptr->detectSystemAccentColor();
            if (newAccentColor.isValid() && newAccentColor != d_ptr->_systemAccentColor) {
                d_ptr->_systemAccentColor = newAccentColor;
                setAccentColor(newAccentColor);
                emit systemAccentColorChanged(newAccentColor);
            }
        }
    });
#endif

    useSystemAccentColor();
}

NTheme::~NTheme() {}

bool NTheme::isDarkMode() const {
    Q_D(const NTheme);
    return d->_isDark;
}

void NTheme::setThemeMode(NThemeType::ThemeMode mode) {
    Q_D(NTheme);
    if (d->_themeMode != mode) {
        d->_themeMode = mode;
        updateThemeState();
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        if (mode == NThemeType::ThemeMode::Light) {
            qApp->styleHints()->setColorScheme(Qt::ColorScheme::Light);
        } else if (mode == NThemeType::ThemeMode::Dark) {
            qApp->styleHints()->setColorScheme(Qt::ColorScheme::Dark);
        } else if (mode == NThemeType::ThemeMode::System) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
            qApp->styleHints()->unsetColorScheme();
#else
            Qt::ColorScheme systemScheme = d->detectSystemTheme() ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light;
            qApp->styleHints()->setColorScheme(systemScheme);
#endif
        }
#endif
        emit themeModeChanged(mode);
    }
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
void NTheme::setQtColorScheme(Qt::ColorScheme scheme) {
    qApp->styleHints()->setColorScheme(scheme);
    NThemeType::ThemeMode newMode;
    switch (scheme) {
        case Qt::ColorScheme::Light:
            newMode = NThemeType::ThemeMode::Light;
            break;
        case Qt::ColorScheme::Dark:
            newMode = NThemeType::ThemeMode::Dark;
            break;
        default:
            newMode = NThemeType::ThemeMode::System;
            break;
    }

    if (themeMode() != newMode) {
        setThemeMode(newMode);
    }
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
void NTheme::unsetQtColorScheme() {
    qApp->styleHints()->unsetColorScheme();
    if (themeMode() != NThemeType::ThemeMode::System) {
        setThemeMode(NThemeType::ThemeMode::System);
    }
}
#endif
#endif

void NTheme::updateThemeState() {
    Q_D(NTheme);

    bool newIsDark = false;
    switch (d->_themeMode) {
        case NThemeType::ThemeMode::Light:
            newIsDark = false;
            break;
        case NThemeType::ThemeMode::Dark:
            newIsDark = true;
            break;
        case NThemeType::ThemeMode::System:
            newIsDark = d_ptr->detectSystemTheme();
            break;
    }

    if (d->_isDark != newIsDark) {
        d->_isDark = newIsDark;

        d->invalidateColorCache();

        emit darkModeChanged(newIsDark);
    }
}

QColor NTheme::getSystemAccentColor() const {
    Q_D(const NTheme);
    return d->detectSystemAccentColor();
}

void NTheme::useSystemAccentColor() {
    Q_D(NTheme);
    d->_useSystemAccentColor = true;

    QColor systemColor = d->detectSystemAccentColor();

    if (systemColor.isValid() && d->_accentColor.normal() != systemColor) {
        setAccentColor(systemColor);
        emit systemAccentColorChanged(systemColor);
    }
}

NThemeType::ThemeMode NTheme::themeMode() const {
    Q_D(const NTheme);
    return d->_themeMode;
}

NAccentColor NTheme::accentColor() const {
    Q_D(const NTheme);
    return d->_accentColor;
}

void NTheme::setAccentColor(const NAccentColor& color) {
    Q_D(NTheme);
    if (d->_accentColor != color) {
        d->_accentColor = color;
        d->invalidateColorCache();

        emit accentColorChanged(color);
    }
}

void NTheme::setAccentColor(const QColor& color) { setAccentColor(NColorUtils::toAccentColor(color)); }

QColor NTheme::getColor(NFluentColorKey::Key key) const {
    Q_D(const NTheme);
    return d->resolveColor(key);
}

void NTheme::setColor(NFluentColorKey::Key key, const QColor& color) {
    Q_D(NTheme);
    d->_customColors[key] = color;

    d->invalidateColorCache();
}

QColor NTheme::getColorForTheme(NFluentColorKey::Key key, NThemeType::ThemeMode mode) const {
    Q_D(const NTheme);
    bool isDarkForMode = false;
    switch (mode) {
        case NThemeType::ThemeMode::Light:
            isDarkForMode = false;
            break;
        case NThemeType::ThemeMode::Dark:
            isDarkForMode = true;
            break;
        case NThemeType::ThemeMode::System:
            isDarkForMode = d->detectSystemTheme();
            break;
    }
    if (d->_customColors.contains(key)) {
        return d->_customColors[key];
    }
    const QMap<NFluentColorKey::Key, QColor>& themeColors = isDarkForMode ? *d->s_darkColors : *d->s_lightColors;
    if (themeColors.contains(key)) {
        return themeColors[key];
    }
    return QColor(128, 128, 128);
}

NAccentColor NTheme::getAccentColor(NAccentColorType::Type type) const {
    if (type == NAccentColorType::Custom) {
        return accentColor();
    }
    return NColors::getAccentColor(type);
}

QColor NTheme::getThemedAccentColor(NAccentColorType::Type type) const {
    Q_D(const NTheme);
    NAccentColor color = getAccentColor(type);
    return color.defaultBrushFor(d->_isDark);
}

QColor NTheme::getAccentColorVariant(NAccentColorType::Type type, const QString& variant) const {
    NAccentColor color = getAccentColor(type);
    return color[variant];
}

QList<NFluentColorKey::Key> NTheme::getAllColorKeys() const {
    static const auto keys = [] {
        QList<NFluentColorKey::Key> result;
        result.reserve(NFluentColorKey::Count);
        for (int i = 0; i < NFluentColorKey::Count; ++i)
            result.append(static_cast<NFluentColorKey::Key>(i));
        return result;
    }();
    return keys;
}

QMap<NFluentColorKey::Key, QColor> NTheme::getAllColors() const {
    Q_D(const NTheme);
    if (d->_canShareDefaultColors) {
        // A complete built-in palette can be returned by implicit sharing.
        const auto& colors = d->_isDark ? *d->s_darkColors : *d->s_lightColors;
        if (colors.size() == NFluentColorKey::Count && colors.firstKey() == 0 &&
            colors.lastKey() == NFluentColorKey::Count - 1)
            return colors;
    }
    QMap<NFluentColorKey::Key, QColor> result;

    for (int i = 0; i < NFluentColorKey::Count; i++) {
        NFluentColorKey::Key key = static_cast<NFluentColorKey::Key>(i);
        result[key]              = d->resolveColor(key);
    }

    return result;
}

// 泛型设计令牌方法实现
template <typename T>
QVariant NTheme::getToken(const T& key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

template <typename T>
void NTheme::setToken(const T& key, const QVariant& value) {
    // 这里不实现，让特化实现具体功能
}

// 特定类型的设计令牌获取方法
QVariant NTheme::getRadius(NDesignTokenKey::Radius key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

QVariant NTheme::getSpacing(NDesignTokenKey::Spacing key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

QVariant NTheme::getFontSize(NDesignTokenKey::FontSize key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

QVariant NTheme::getFontWeight(NDesignTokenKey::FontWeight key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

QVariant NTheme::getElevation(NDesignTokenKey::Elevation key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

QVariant NTheme::getAnimationDuration(NDesignTokenKey::AnimationDuration key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

QVariant NTheme::getAnimationEasing(NDesignTokenKey::AnimationEasing key) const {
    Q_D(const NTheme);
    return d->resolveToken(key);
}

template <>
void NTheme::setToken(const NDesignTokenKey::Radius& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customRadiusTokens[key] = value;
}

template <>
void NTheme::setToken(const NDesignTokenKey::Spacing& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customSpacingTokens[key] = value;
}

template <>
void NTheme::setToken(const NDesignTokenKey::FontSize& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customFontSizeTokens[key] = value;
}

template <>
void NTheme::setToken(const NDesignTokenKey::FontWeight& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customFontWeightTokens[key] = value;
}

template <>
void NTheme::setToken(const NDesignTokenKey::Elevation& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customElevationTokens[key] = value;
}

template <>
void NTheme::setToken(const NDesignTokenKey::AnimationDuration& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customAnimationDurationTokens[key] = value;
}

template <>
void NTheme::setToken(const NDesignTokenKey::AnimationEasing& key, const QVariant& value) {
    Q_D(NTheme);
    d->_customAnimationEasingTokens[key] = value;
}

static bool canClipShadowRows(const QPainter* painter, const QRect& rect) {
    if (painter->compositionMode() != QPainter::CompositionMode_SourceOver || !painter->brushOrigin().isNull()
        || painter->backgroundMode() != Qt::TransparentMode || painter->hasClipping() || !rect.topLeft().isNull())
        return false;
    const QPaintEngine* engine = painter->paintEngine();
    if (!engine || engine->type() != QPaintEngine::Raster)
        return false;
    // A straight-alpha target can incur rounding even when the source is transparent.
    const auto* target = engine->paintDevice();
    if (!target || target->devType() != QInternal::Image)
        return false;
    const auto* image = static_cast<const QImage*>(target);
    const QRegion clip = engine->systemClip();
    if (!clip.isEmpty() && (clip.rectCount() != 1 || clip.boundingRect() != image->rect()))
        return false;
    const qreal dpr = image->devicePixelRatioF();
    if (dpr < 1 || painter->deviceTransform() != QTransform::fromScale(dpr, dpr) || rect.size() * dpr != image->size())
        return false;
    const auto format = image->format();
    return format == QImage::Format_ARGB32_Premultiplied || format == QImage::Format_RGB32;
}

void NTheme::drawEffectShadow(QPainter*                  painter,
                              QRect                      widgetRect,
                              int                        shadowBorderWidth,
                              int                        borderRadius,
                              NDesignTokenKey::Elevation elevationKey) {
    const QVariantMap elevation = getElevation(elevationKey).toMap();
    const int yOffset = elevation.value(QStringLiteral("yOffset")).toInt();
    if (yOffset == 0)
        return;
    const QColor shadowColor = elevation.value(QStringLiteral("color")).value<QColor>();

    if (shadowColor.alpha() == 0) {
        return;
    }

    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);

    int effectiveShadowWidth = qMax(shadowBorderWidth, yOffset);

    QRectF shadowArea = widgetRect.adjusted(
        -effectiveShadowWidth, -effectiveShadowWidth + yOffset / 4, effectiveShadowWidth, effectiveShadowWidth);

    // All three gradients end in transparent padding. Keep the full horizontal
    // spans: changing their start can change Qt's radial gradient rounding.
    const qreal outerRadius = effectiveShadowWidth * 1.2;
    if (outerRadius > 0 && borderRadius >= 0 && widgetRect.height() > 2 * (outerRadius + borderRadius + 4)
        && canClipShadowRows(painter, widgetRect)) {
        const qreal extent = outerRadius + 2;
        painter->setClipRect(QRectF(shadowArea.left() - 2, widgetRect.center().y() - extent,
                                    shadowArea.width() + 4, 2 * extent), Qt::IntersectClip);
    }

    QRadialGradient outerGradient(widgetRect.center(), outerRadius);
    QColor          outerShadow = shadowColor;
    outerShadow.setAlpha(shadowColor.alpha() * 0.2);
    outerGradient.setColorAt(0, outerShadow);
    outerGradient.setColorAt(
        0.5, QColor(outerShadow.red(), outerShadow.green(), outerShadow.blue(), outerShadow.alpha() * 0.6));
    outerGradient.setColorAt(1, Qt::transparent);

    painter->setBrush(outerGradient);
    painter->setPen(Qt::NoPen);
    painter->drawRoundedRect(
        shadowArea, borderRadius + effectiveShadowWidth * 0.4, borderRadius + effectiveShadowWidth * 0.4);

    QRectF innerShadowArea = widgetRect.adjusted(-effectiveShadowWidth * 0.7,
                                                 -effectiveShadowWidth * 0.7 + yOffset / 4,
                                                 effectiveShadowWidth * 0.7,
                                                 effectiveShadowWidth * 0.7);

    QRadialGradient innerGradient(widgetRect.center(), effectiveShadowWidth * 0.8);
    QColor          innerShadow = shadowColor;
    innerShadow.setAlpha(shadowColor.alpha() * 0.6);
    innerGradient.setColorAt(0, innerShadow);
    innerGradient.setColorAt(
        0.7, QColor(innerShadow.red(), innerShadow.green(), innerShadow.blue(), innerShadow.alpha() * 0.3));
    innerGradient.setColorAt(1, Qt::transparent);

    painter->setBrush(innerGradient);
    painter->drawRoundedRect(
        innerShadowArea, borderRadius + effectiveShadowWidth * 0.2, borderRadius + effectiveShadowWidth * 0.2);

    QRectF coreShadowArea = widgetRect.adjusted(-effectiveShadowWidth * 0.3,
                                                -effectiveShadowWidth * 0.3 + yOffset / 4,
                                                effectiveShadowWidth * 0.3,
                                                effectiveShadowWidth * 0.3);

    QRadialGradient coreGradient(widgetRect.center(), effectiveShadowWidth * 0.4);
    QColor          coreShadow = shadowColor;
    coreShadow.setAlpha(shadowColor.alpha() * 0.8);
    coreGradient.setColorAt(0, coreShadow);
    coreGradient.setColorAt(0.8,
                            QColor(coreShadow.red(), coreShadow.green(), coreShadow.blue(), coreShadow.alpha() * 0.2));
    coreGradient.setColorAt(1, Qt::transparent);

    painter->setBrush(coreGradient);
    painter->drawRoundedRect(coreShadowArea, borderRadius, borderRadius);

    painter->restore();
}

void NTheme::resetToDefaults() {
    Q_D(NTheme);
    d->_customColors.clear();

    d->_customRadiusTokens.clear();
    d->_customSpacingTokens.clear();
    d->_customFontSizeTokens.clear();
    d->_customFontWeightTokens.clear();
    d->_customElevationTokens.clear();
    d->_customAnimationDurationTokens.clear();
    d->_customAnimationEasingTokens.clear();
}

template QVariant NTheme::getToken<NDesignTokenKey::Radius>(const NDesignTokenKey::Radius& key) const;
template QVariant NTheme::getToken<NDesignTokenKey::Spacing>(const NDesignTokenKey::Spacing& key) const;
template QVariant NTheme::getToken<NDesignTokenKey::FontSize>(const NDesignTokenKey::FontSize& key) const;
template QVariant NTheme::getToken<NDesignTokenKey::FontWeight>(const NDesignTokenKey::FontWeight& key) const;
template QVariant NTheme::getToken<NDesignTokenKey::Elevation>(const NDesignTokenKey::Elevation& key) const;
template QVariant
NTheme::getToken<NDesignTokenKey::AnimationDuration>(const NDesignTokenKey::AnimationDuration& key) const;
template QVariant NTheme::getToken<NDesignTokenKey::AnimationEasing>(const NDesignTokenKey::AnimationEasing& key) const;
