//
// Created by Yang1206 on 2025/4/5.
//

#include <QEnterEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QtNativeUI/NToolButton.h>
#include "../private/ntoolbutton_p.h"
#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NTheme.h"

Q_PROPERTY_CREATE_Q_CPP(NToolButton, int, BorderRadius)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, LightDefaultColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, DarkDefaultColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, LightHoverColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, DarkHoverColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, LightPressColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, DarkPressColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, LightTextDefaultColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, DarkTextDefaultColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, LightTextPressColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, DarkTextPressColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, LightBorderColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, QColor, DarkBorderColor)
Q_PROPERTY_CREATE_Q_CPP(NToolButton, bool, TransparentBackground)

NToolButton::NToolButton(QWidget* parent) : QToolButton(parent), d_ptr(new NToolButtonPrivate()) {
    Q_D(NToolButton);
    d->q_ptr = this;
    init();
}

NToolButton::NToolButton(QString text, QWidget* parent) : NToolButton(parent) { setText(text); }

NToolButton::~NToolButton() {}

bool NToolButton::isLoading() const { return d_ptr->loading; }

void NToolButton::setLoading(bool loading) {
    Q_D(NToolButton);
    if (d->loading == loading)
        return;
    d->loading = loading;
    d->loadingAngle = 0;
    updateToolButtonStyle();
    updateGeometry();
    syncLoadingTimer();
    update();
    emit loadingChanged(loading);
}

void NToolButton::syncLoadingTimer() {
    Q_D(NToolButton);
    if (!d->loading || !isVisible() || toolButtonStyle() == Qt::ToolButtonTextOnly) {
        if (d->loadingTimer)
            d->loadingTimer->stop();
        return;
    }
    if (!d->loadingTimer) {
        d->loadingTimer = new QTimer(this);
        d->loadingTimer->setInterval(60);
        connect(d->loadingTimer, &QTimer::timeout, this, [this, d] {
            if (!d->loadingPaintArea.isEmpty()) {
                d->loadingAngle = (d->loadingAngle + 24) % 360;
                update(d->loadingPaintArea);
            }
        });
    }
    d->loadingTimer->start();
}

void NToolButton::showEvent(QShowEvent* event) {
    QToolButton::showEvent(event);
    syncLoadingTimer();
}

void NToolButton::hideEvent(QHideEvent* event) {
    Q_D(NToolButton);
    if (d->loadingTimer)
        d->loadingTimer->stop();
    QToolButton::hideEvent(event);
}

void NToolButton::init() {
    Q_D(NToolButton);

    d->_pBorderRadius          = NDesignToken(NDesignTokenKey::CornerRadiusDefault).toInt();
    d->_themeMode              = nTheme->themeMode();
    d->_isDark                 = nTheme->isDarkMode();
    d->_pLightDefaultColor     = NThemeColor(NFluentColorKey::ControlFillColorDefault, NThemeType::Light);
    d->_pDarkDefaultColor      = NThemeColor(NFluentColorKey::ControlFillColorDefault, NThemeType::Dark);
    d->_pLightHoverColor       = NThemeColor(NFluentColorKey::ControlFillColorSecondary, NThemeType::Light);
    d->_pDarkHoverColor        = NThemeColor(NFluentColorKey::ControlFillColorSecondary, NThemeType::Dark);
    d->_pLightPressColor       = NThemeColor(NFluentColorKey::ControlFillColorTertiary, NThemeType::Light);
    d->_pDarkPressColor        = NThemeColor(NFluentColorKey::ControlFillColorTertiary, NThemeType::Dark);
    d->_pLightTextDefaultColor = NThemeColor(NFluentColorKey::TextFillColorPrimary, NThemeType::Light);
    d->_pDarkTextDefaultColor  = NThemeColor(NFluentColorKey::TextFillColorPrimary, NThemeType::Dark);
    d->_pLightTextPressColor   = NThemeColor(NFluentColorKey::TextFillColorSecondary, NThemeType::Light);
    d->_pDarkTextPressColor    = NThemeColor(NFluentColorKey::TextFillColorSecondary, NThemeType::Dark);
    d->_pLightBorderColor      = NThemeColor(NFluentColorKey::ControlStrokeColorDefault, NThemeType::Light);
    d->_pDarkBorderColor       = NThemeColor(NFluentColorKey::ControlStrokeColorDefault, NThemeType::Dark);
    d->_pTransparentBackground = false;
    updateAccentColors();

    setMouseTracking(true);

    setMinimumHeight(32);

    int horizontalSpacing = NDesignToken(NDesignTokenKey::SpacingS).toInt();
    int verticalSpacing   = NDesignToken(NDesignTokenKey::SpacingNone).toInt();
    setContentsMargins(horizontalSpacing, verticalSpacing, horizontalSpacing, verticalSpacing);

    QFont font = this->font();
    font.setPixelSize(NDesignToken(NDesignTokenKey::FontSizeBody).toInt());
    setFont(font);
    setObjectName("NToolButton");
    setStyleSheet("#NToolButton{background-color:transparent;}");

    connect(nTheme, &NTheme::themeModeChanged, this, [this](NThemeType::ThemeMode themeMode) {
        Q_D(NToolButton);
        d->_themeMode = themeMode;
        d->_isDark    = nTheme->isDarkMode();

        d->invalidateColorCache();

        if (d->_buttonType == NToolButtonPrivate::Accent) {
            updateAccentColors();
        }
        updateFluentIcon();
        update();
    });

    connect(nTheme, &NTheme::accentColorChanged, this, [this](const NAccentColor&) {
        Q_D(NToolButton);
        if (d->_buttonType == NToolButtonPrivate::Accent) {
            d->invalidateColorCache();
            updateAccentColors();
            update();
        }
    });
}

void NToolButton::setButtonType(ButtonType type) {
    Q_D(NToolButton);
    if (static_cast<NToolButtonPrivate::ButtonType>(type) != d->_buttonType) {
        d->_buttonType = static_cast<NToolButtonPrivate::ButtonType>(type);

        if (type == Accent) {
            updateAccentColors();
        }

        updateFluentIcon();

        update();
    }
}

NToolButton::ButtonType NToolButton::buttonType() const {
    Q_D(const NToolButton);
    return static_cast<ButtonType>(d->_buttonType);
}

void NToolButton::enterEvent(QEnterEvent* event) {
    Q_D(NToolButton);
    d->_isHovered = true;
    d->invalidateColorCache();
    update();
    QToolButton::enterEvent(event);
}

void NToolButton::leaveEvent(QEvent* event) {
    Q_D(NToolButton);
    d->_isHovered = false;
    d->invalidateColorCache();
    update();
    QToolButton::leaveEvent(event);
}

void NToolButton::mousePressEvent(QMouseEvent* event) {
    Q_D(NToolButton);
    d->_isPressed = true;
    d->invalidateColorCache();
    updateFluentIcon();
    update();
    QToolButton::mousePressEvent(event);
}

void NToolButton::mouseReleaseEvent(QMouseEvent* event) {
    Q_D(NToolButton);
    d->_isPressed = false;
    d->invalidateColorCache();
    updateFluentIcon();
    update();
    QToolButton::mouseReleaseEvent(event);
}

void NToolButton::changeEvent(QEvent* event) {
    Q_D(NToolButton);
    if (event->type() == QEvent::EnabledChange || event->type() == QEvent::PaletteChange ||
        event->type() == QEvent::LanguageChange) {
        // 状态变化时失效缓存
        d->invalidateColorCache();
        updateFluentIcon();
        update();
    }
    QToolButton::changeEvent(event);
}

void NToolButton::focusInEvent(QFocusEvent* event) { QToolButton::focusInEvent(event); }

void NToolButton::focusOutEvent(QFocusEvent* event) { QToolButton::focusOutEvent(event); }

void NToolButton::paintEvent(QPaintEvent* event) {
    Q_D(NToolButton);
    QPainter painter(this);
    painter.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing | QPainter::TextAntialiasing);
    if (!d->_pTransparentBackground) {
        NDesignTokenKey::Elevation elevationKey = NDesignTokenKey::ElevationRest;
        if (!isEnabled()) {
            elevationKey = NDesignTokenKey::ElevationNone;
        } else if (d->_isPressed) {
            elevationKey = NDesignTokenKey::ElevationRest;
        } else if (d->_isHovered) {
            elevationKey = NDesignTokenKey::ElevationHover;
        }

        nTheme->drawEffectShadow(&painter, rect(), d->_shadowBorderWidth, d->_pBorderRadius, elevationKey);
    }
    const QRect area = iconRect();
    if (d->loading) {
        d->loadingPaintArea = area;
        if (area.contains(event->rect())) {
            const int inset = d->_shadowBorderWidth + qMax(0, d->_pBorderRadius) + 1;
            if (rect().adjusted(inset, inset, -inset, -inset).contains(event->rect()))
                painter.fillRect(event->rect(), backgroundColor());
            else {
                drawBackground(&painter);
                drawBorder(&painter);
            }
            paintIcon(&painter, area);
            return;
        }
    }
    drawBackground(&painter);
    drawBorder(&painter);
    paintIcon(&painter, area);
    drawText(&painter);
}

QSize NToolButton::sizeHint() const {
    Q_D(const NToolButton);
    QSize    baseSize  = QToolButton::sizeHint();
    QMargins margins   = contentsMargins();
    int      textWidth = 0;
    const bool hasIcon = !icon().isNull() || (d->loading && toolButtonStyle() != Qt::ToolButtonTextOnly);
    if (!text().isEmpty()) {
        QFontMetrics fm(font());
        textWidth = fm.horizontalAdvance(text());
        if (hasIcon) {
            int iconTextSpacing = property("_nIconTextSpacing").isValid() ? property("_nIconTextSpacing").toInt() : 4;
            textWidth += iconSize().width() + iconTextSpacing;
        }
    } else if (hasIcon) {
        textWidth = iconSize().width();
    }
    textWidth += margins.left() + margins.right() + 2 * d->_shadowBorderWidth;
    int width  = qMax(baseSize.width(), textWidth);
    int height = baseSize.height() + margins.top() + margins.bottom();
    if (d->loading && icon().isNull() && toolButtonStyle() == Qt::ToolButtonTextUnderIcon)
        height = qMax(height, iconSize().height() + fontMetrics().height() + d->_iconTextSpacing
                              + margins.top() + margins.bottom() + 2 * d->_shadowBorderWidth);
    return QSize(width, height);
}

QSize NToolButton::minimumSizeHint() const {
    QSize    baseSize = QToolButton::minimumSizeHint();
    QMargins margins  = contentsMargins();

    return QSize(baseSize.width() + margins.left() + margins.right(),
                 baseSize.height() + margins.top() + margins.bottom());
}

QColor NToolButton::backgroundColor() const {
    Q_D(const NToolButton);
    QColor bgColor;
    if (!d->_colorCacheValid) {
        if (d->_buttonType == NToolButtonPrivate::Accent) {
            if (!isEnabled()) {
                bgColor = d->_accentDisabledColor;
            } else if (d->_isPressed) {
                bgColor = d->_accentPressColor;
            } else if (d->_isHovered) {
                bgColor = d->_accentHoverColor;
            } else {
                bgColor = d->_accentDefaultColor;
            }
        } else {
            if (!isEnabled()) {
                bgColor = NThemeColor(NFluentColorKey::ControlFillColorDisabled, d->_themeMode);
            } else if (d->_isPressed) {
                bgColor = d->_isDark ? d->_pDarkPressColor : d->_pLightPressColor;
            } else if (d->_isHovered) {
                bgColor = d->_isDark ? d->_pDarkHoverColor : d->_pLightHoverColor;
            } else {
                if (d->_pTransparentBackground) {
                    bgColor = Qt::transparent;
                } else {
                    bgColor = d->_isDark ? d->_pDarkDefaultColor : d->_pLightDefaultColor;
                }
            }
        }

        d->_cachedBackgroundColor = bgColor;
        d->_colorCacheValid       = true;
    } else {
        bgColor = d->_cachedBackgroundColor;
    }

    return bgColor;
}

void NToolButton::drawBackground(QPainter* painter) {
    Q_D(NToolButton);
    painter->save();

    QRect foregroundRect(d->_shadowBorderWidth,
                         d->_shadowBorderWidth,
                         width() - 2 * d->_shadowBorderWidth,
                         height() - 2 * d->_shadowBorderWidth);
    painter->setPen(Qt::NoPen);
    painter->setBrush(backgroundColor());
    painter->drawRoundedRect(foregroundRect, d->_pBorderRadius, d->_pBorderRadius);

    if ((!d->_isPressed) && (!d->_pTransparentBackground) && !d->_isDark && isEnabled()) {
        if (d->_buttonType == NToolButtonPrivate::Accent) {
            painter->restore();
            return;
        }

        painter->setPen(NThemeColor(NFluentColorKey::ControlBaseLine, d->_themeMode));
        painter->drawLine(foregroundRect.x() + d->_pBorderRadius,
                          height() - d->_shadowBorderWidth,
                          foregroundRect.width(),
                          height() - d->_shadowBorderWidth);
    }

    painter->restore();
}

void NToolButton::drawBorder(QPainter* painter) {
    Q_D(NToolButton);
    if (d->_pTransparentBackground) {
        return;
    }
    if (d->_buttonType == NToolButtonPrivate::Accent) {
        return;
    }

    painter->save();

    QRect foregroundRect(d->_shadowBorderWidth,
                         d->_shadowBorderWidth,
                         width() - 2 * (d->_shadowBorderWidth),
                         height() - 2 * d->_shadowBorderWidth);

    QColor borderColor = d->_isDark ? d->_pDarkBorderColor : d->_pLightBorderColor;

    painter->setPen(borderColor);
    painter->drawRoundedRect(foregroundRect, d->_pBorderRadius, d->_pBorderRadius);

    painter->restore();
}

QRect NToolButton::iconRect() const {
    Q_D(const NToolButton);
    if ((!d->loading && icon().isNull()) || toolButtonStyle() == Qt::ToolButtonTextOnly)
        return {};

    QMargins margins = contentsMargins();

    QRect foregroundRect(d->_shadowBorderWidth + margins.left(),
                         d->_shadowBorderWidth + margins.top(),
                         width() - 2 * d->_shadowBorderWidth - margins.left() - margins.right(),
                         height() - 2 * d->_shadowBorderWidth - margins.top() - margins.bottom());

    QRect iconRect;
    QSize iconSize = this->iconSize();

    Qt::ToolButtonStyle tbStyle = toolButtonStyle();

    if (tbStyle == Qt::ToolButtonIconOnly || (d->loading && tbStyle == Qt::ToolButtonFollowStyle)) {
        iconRect = QRect(foregroundRect.x() + (foregroundRect.width() - iconSize.width()) / 2,
                         foregroundRect.y() + (foregroundRect.height() - iconSize.height()) / 2,
                         iconSize.width(),
                         iconSize.height());
    } else if (tbStyle == Qt::ToolButtonTextBesideIcon) {
        int textWidth  = fontMetrics().horizontalAdvance(text());
        int totalWidth = iconSize.width() + d->_iconTextSpacing + textWidth;

        int startX = foregroundRect.x() + (foregroundRect.width() - totalWidth) / 2;
        iconRect   = QRect(startX,
                         foregroundRect.y() + (foregroundRect.height() - iconSize.height()) / 2,
                         iconSize.width(),
                         iconSize.height());
    } else if (tbStyle == Qt::ToolButtonTextUnderIcon) {
        int textHeight  = fontMetrics().height();
        int totalHeight = iconSize.height() + d->_iconTextSpacing + textHeight;

        int startY = foregroundRect.y() + (foregroundRect.height() - totalHeight) / 2;
        iconRect   = QRect(foregroundRect.x() + (foregroundRect.width() - iconSize.width()) / 2,
                         startY,
                         iconSize.width(),
                         iconSize.height());
    }

    return iconRect;
}

void NToolButton::drawIcon(QPainter* painter) {
    paintIcon(painter, iconRect());
}

void NToolButton::paintIcon(QPainter* painter, const QRect& area) {
    Q_D(NToolButton);
    if (area.isEmpty())
        return;
    if (d->loading) {
        const qreal diameter = qMin(area.width(), area.height()) - 4;
        if (diameter <= 0)
            return;
        const QPointF topLeft = QRectF(area).center() - QPointF(diameter / 2, diameter / 2);
        painter->setPen(QPen(foregroundColor(), 1.5, Qt::SolidLine, Qt::RoundCap));
        painter->drawArc(QRectF(topLeft, QSizeF(diameter, diameter)), d->loadingAngle * 16, 250 * 16);
    } else {
        const qreal dpr = devicePixelRatio();
        QPixmap pixmap = icon().pixmap(iconSize() * dpr);
        pixmap.setDevicePixelRatio(dpr);
        painter->drawPixmap(area, pixmap);
    }
}

QColor NToolButton::foregroundColor() const {
    Q_D(const NToolButton);
    if (d->_buttonType == NToolButtonPrivate::Accent)
        return isEnabled() ? d->_accentTextColor : d->_accentDisabledTextColor;
    if (!isEnabled())
        return NThemeColor(NFluentColorKey::TextFillColorDisabled, d->_themeMode);
    return d->_isPressed ? (d->_isDark ? d->_pDarkTextPressColor : d->_pLightTextPressColor)
                         : (d->_isDark ? d->_pDarkTextDefaultColor : d->_pLightTextDefaultColor);
}

void NToolButton::drawText(QPainter* painter) {
    Q_D(NToolButton);
    if (text().isEmpty())
        return;

    painter->save();
    QMargins margins = contentsMargins();

    QRect foregroundRect(d->_shadowBorderWidth + margins.left(),
                         d->_shadowBorderWidth + margins.top(),
                         width() - 2 * d->_shadowBorderWidth - margins.left() - margins.right(),
                         height() - 2 * d->_shadowBorderWidth - margins.top() - margins.bottom());

    painter->setPen(foregroundColor());

    Qt::ToolButtonStyle tbStyle = toolButtonStyle();
    QRect               textRect;

    if (tbStyle == Qt::ToolButtonTextOnly) {
        textRect = foregroundRect;
    } else if (tbStyle == Qt::ToolButtonIconOnly) {
        painter->restore();
        return;
    } else if (tbStyle == Qt::ToolButtonTextBesideIcon) {
        QSize iconSize   = this->iconSize();
        int   textWidth  = painter->fontMetrics().horizontalAdvance(text());
        int   totalWidth = iconSize.width() + d->_iconTextSpacing + textWidth;

        int startX = foregroundRect.x() + (foregroundRect.width() - totalWidth) / 2;
        textRect   = QRect(
            startX + iconSize.width() + d->_iconTextSpacing, foregroundRect.y(), textWidth, foregroundRect.height());
    } else if (tbStyle == Qt::ToolButtonTextUnderIcon) {
        QSize iconSize    = this->iconSize();
        int   textHeight  = painter->fontMetrics().height();
        int   totalHeight = iconSize.height() + d->_iconTextSpacing + textHeight;

        int startY = foregroundRect.y() + (foregroundRect.height() - totalHeight) / 2;
        textRect   = QRect(
            foregroundRect.x(), startY + iconSize.height() + d->_iconTextSpacing, foregroundRect.width(), textHeight);
    }

    painter->drawText(textRect, Qt::AlignCenter, text());

    painter->restore();
}

void NToolButton::updateAccentColors() {
    Q_D(NToolButton);

    if (d->_useCustomAccent) {
        return;
    }

    NAccentColor accentColor = nTheme->accentColor();

    d->_accentDefaultColor  = accentColor.normal();
    d->_accentHoverColor    = accentColor.light();
    d->_accentPressColor    = accentColor.dark();
    d->_accentDisabledColor = NThemeColor(NFluentColorKey::AccentFillColorDisabled, d->_themeMode);

    d->_accentTextColor         = NThemeColor(NFluentColorKey::TextOnAccentFillColorPrimary, d->_themeMode);
    d->_accentDisabledTextColor = NThemeColor(NFluentColorKey::TextOnAccentFillColorDisabled, d->_themeMode);
}

void NToolButton::setAccentColor(const NAccentColor& color) {
    Q_D(NToolButton);

    d->_useCustomAccent   = true;
    if (d->_buttonType != NToolButtonPrivate::Accent) {
        setButtonType(Accent);
        return; // setButtonType会调用updateFluentIcon，避免重复调用
    }

    d->_accentDefaultColor  = color.normal();
    d->_accentHoverColor    = color.light();
    d->_accentPressColor    = color.dark();
    d->_accentDisabledColor = NThemeColor(NFluentColorKey::AccentFillColorDisabled, d->_themeMode);

    d->_accentTextColor         = NThemeColor(NFluentColorKey::TextOnAccentFillColorPrimary, d->_themeMode);
    d->_accentDisabledTextColor = NThemeColor(NFluentColorKey::TextOnAccentFillColorDisabled, d->_themeMode);

    updateFluentIcon();

    update();
}

void NToolButton::setAccentColor(const QColor& color) { setAccentColor(NColorUtils::toAccentColor(color)); }

void NToolButton::resetAccentColor() {
    Q_D(NToolButton);
    d->_useCustomAccent = false;
    updateAccentColors();
    update();
}

void NToolButton::setFluentIcon(NRegularIconType::Icon icon, int size, const QColor& color) {
    Q_D(NToolButton);
    d->_fluentIcon.isRegular    = true;
    d->_fluentIcon.iconCode     = static_cast<quint32>(icon);
    d->_fluentIcon.size         = size;
    d->_fluentIcon.customColor  = color;
    d->_fluentIcon.isFluentIcon = true;

    updateFluentIcon();
    updateToolButtonStyle();
    update();
}

void NToolButton::setFluentIcon(NFilledIconType::Icon icon, int size, const QColor& color) {
    Q_D(NToolButton);
    d->_fluentIcon.isRegular    = false;
    d->_fluentIcon.iconCode     = static_cast<quint32>(icon);
    d->_fluentIcon.size         = size;
    d->_fluentIcon.customColor  = color;
    d->_fluentIcon.isFluentIcon = true;

    updateFluentIcon();
    updateToolButtonStyle();
    update();
}

void NToolButton::updateFluentIcon() {
    Q_D(NToolButton);
    if (!d->_fluentIcon.isFluentIcon) {
        return;
    }
    if (d->_fluentIcon.iconCode == 0) {
        setIcon(QIcon());
        return;
    }

    const QColor iconColor = d->_fluentIcon.customColor.isValid() ? d->_fluentIcon.customColor : foregroundColor();

    QIcon generatedIcon;
    if (d->_fluentIcon.isRegular) {
        generatedIcon = nIcon->fromRegular(
            static_cast<NRegularIconType::Icon>(d->_fluentIcon.iconCode), d->_fluentIcon.size, iconColor);
    } else {
        generatedIcon = nIcon->fromFilled(
            static_cast<NFilledIconType::Icon>(d->_fluentIcon.iconCode), d->_fluentIcon.size, iconColor);
    }

    setIcon(generatedIcon);
    setIconSize(QSize(d->_fluentIcon.size, d->_fluentIcon.size));
}

void NToolButton::setText(const QString& text) {
    QToolButton::setText(text);
    updateToolButtonStyle();
}

void NToolButton::setIcon(const QIcon& icon) {
    QToolButton::setIcon(icon);
    updateToolButtonStyle();
}

void NToolButton::setToolButtonStyle(Qt::ToolButtonStyle style) {
    Q_D(NToolButton);
    d->_userSetStyle = true;
    QToolButton::setToolButtonStyle(style);
    if (d->loading)
        syncLoadingTimer();
}

void NToolButton::updateToolButtonStyle() {
    Q_D(NToolButton);
    
    // 如果用户已经手动设置过样式，就不要自动更改
    if (d->_userSetStyle) {
        return;
    }
    
    bool hasIcon = d->loading || !icon().isNull();
    bool hasText = !text().isEmpty();
    
    if (hasIcon && hasText) {
        QToolButton::setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    } else if (hasIcon && !hasText) {
        QToolButton::setToolButtonStyle(Qt::ToolButtonIconOnly);
    } else if (!hasIcon && hasText) {
        QToolButton::setToolButtonStyle(Qt::ToolButtonTextOnly);
    }
}
