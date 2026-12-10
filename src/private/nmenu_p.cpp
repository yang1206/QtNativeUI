#include "nmenu_p.h"

#include <QPainter>
#include <QStyleOptionMenuItem>

#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NTheme.h"

NMenuPrivate::Style::Style(NMenuPrivate* parent, QStyle* style)
    : QProxyStyle(style), d(parent),
      checkIcon(nIcon->fromRegular(NRegularIconType::Checkmark20Regular)),
      leftArrow(nIcon->fromFilled(NFilledIconType::ChevronLeft16Filled)),
      rightArrow(nIcon->fromFilled(NFilledIconType::ChevronRight16Filled)) {}

void NMenuPrivate::Style::drawControl(ControlElement      element,
                                      const QStyleOption* option,
                                      QPainter*           painter,
                                      const QWidget*      widget) const {
    if (element == CE_MenuItem && qobject_cast<const NMenu*>(widget)) {
        if (const QStyleOptionMenuItem* mopt = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
            painter->save();
            painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing |
                                    QPainter::SmoothPixmapTransform);
            painter->setFont(mopt->font);

            const QRect menuRect = mopt->rect;
            const int padding = d->_itemPadding;
            const int iconSize = d->_itemIconSize;
            const int slotWidth = iconSize + d->_iconTextSpacing;

            if (mopt->menuItemType == QStyleOptionMenuItem::Separator) {
                QColor sepColor = d->_isDark ? d->_pDarkSeparatorColor : d->_pLightSeparatorColor;

                painter->setPen(Qt::NoPen);
                painter->setBrush(sepColor);
                painter->drawRoundedRect(menuRect.x(), menuRect.center().y(), menuRect.width(), 1, 0, 0);

                painter->restore();
                return;
            }

            const bool enabled = mopt->state.testFlag(State_Enabled);
            if (enabled && (mopt->state.testFlag(State_Selected) || mopt->state.testFlag(State_MouseOver))) {
                const QColor hoverColor = NThemeColor(NFluentColorKey::SubtleFillColorSecondary, d->_themeMode);
                const int radius = NDesignToken(NDesignTokenKey::CornerRadiusDefault).toInt();
                painter->setPen(Qt::NoPen);
                painter->setBrush(hoverColor);
                painter->drawRoundedRect(menuRect.adjusted(0, 1, 0, -1), radius, radius);
            }

            const QColor textColor = NThemeColor(enabled ? NFluentColorKey::TextFillColorPrimary
                                                        : NFluentColorKey::TextFillColorDisabled, d->_themeMode);
            painter->setPen(textColor);
            const QIcon::Mode iconMode = enabled ? QIcon::Normal : QIcon::Disabled;
            const auto visual = [&](const QRect& rect) { return visualRect(mopt->direction, menuRect, rect); };
            const int iconY = menuRect.y() + (menuRect.height() - iconSize) / 2;
            int leading = menuRect.left() + padding;

            if (mopt->menuHasCheckableItems) {
                const QRect indicator = visual(QRect(leading, iconY, iconSize, iconSize));
                if (mopt->checkType == QStyleOptionMenuItem::Exclusive) {
                    const QPointF center = QRectF(indicator).center();
                    painter->setPen(QPen(textColor, 1.0));
                    painter->setBrush(Qt::NoBrush);
                    painter->drawEllipse(center, 6, 6);
                    if (mopt->checked) {
                        painter->setPen(Qt::NoPen);
                        painter->setBrush(textColor);
                        painter->drawEllipse(center, 3, 3);
                    }
                    painter->setPen(textColor);
                } else if (mopt->checked) {
                    checkIcon.paint(painter, indicator, Qt::AlignCenter, iconMode);
                }
                leading += slotWidth;
            }
            if (mopt->maxIconWidth > 0) {
                if (!mopt->icon.isNull())
                    mopt->icon.paint(painter, visual(QRect(leading, iconY, iconSize, iconSize)),
                                     Qt::AlignCenter, iconMode);
                leading += slotWidth;
            }

            int trailing = menuRect.right() + 1 - padding;
            const bool rtl = mopt->direction == Qt::RightToLeft;
            if (mopt->menuItemType == QStyleOptionMenuItem::SubMenu) {
                const QIcon& arrow = rtl ? leftArrow : rightArrow;
                arrow.paint(painter, visual(QRect(trailing - iconSize, iconY, iconSize, iconSize)),
                            Qt::AlignCenter, iconMode);
                trailing -= slotWidth;
            }

            const QStringView text(mopt->text);
            const auto tab = text.indexOf(u'\t');
            const auto label = tab < 0 ? text : text.left(tab);
            const int textFlags = Qt::AlignVCenter | Qt::TextSingleLine;
            const int labelAlign = (rtl ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignAbsolute;
            const int keyAlign = (rtl ? Qt::AlignLeft : Qt::AlignRight) | Qt::AlignAbsolute;
            const int shortcutWidth = mopt->reservedShortcutWidth;
            if (tab >= 0 && shortcutWidth > 0) {
                painter->setPen(enabled ? NThemeColor(NFluentColorKey::TextFillColorSecondary, d->_themeMode)
                                        : textColor);
                painter->drawText(visual(QRect(trailing - shortcutWidth, menuRect.y(), shortcutWidth,
                                               menuRect.height())), textFlags | keyAlign, text.mid(tab + 1).toString());
                painter->setPen(textColor);
            }
            if (shortcutWidth > 0)
                trailing -= shortcutWidth + d->_iconTextSpacing;
            const int mnemonic = styleHint(SH_UnderlineShortcut, option, widget)
                                     ? Qt::TextShowMnemonic : Qt::TextHideMnemonic;
            if (trailing > leading)
                painter->drawText(visual(QRect(leading, menuRect.y(), trailing - leading, menuRect.height())),
                                  textFlags | labelAlign | mnemonic, label.toString());

            painter->restore();
            return;
        }
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void NMenuPrivate::Style::drawPrimitive(PrimitiveElement    element,
                                        const QStyleOption* option,
                                        QPainter*           painter,
                                        const QWidget*      widget) const {
    if (element == PE_PanelMenu) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        QColor bgColor     = d->_isDark ? d->_pDarkBackgroundColor : d->_pLightBackgroundColor;
        QColor borderColor = d->_isDark ? d->_pDarkBorderColor : d->_pLightBorderColor;

        painter->setPen(QPen(borderColor, 1));
        painter->setBrush(bgColor);
        painter->drawRoundedRect(option->rect, d->_pBorderRadius, d->_pBorderRadius);

        painter->restore();
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

int NMenuPrivate::Style::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const {
    const NMenu* menu           = qobject_cast<const NMenu*>(widget);
    bool         isNMenuOrChild = false;

    if (menu) {
        isNMenuOrChild = true;
    } else if (widget) {
        QWidget* parent = widget->parentWidget();
        while (parent && !isNMenuOrChild) {
            if (qobject_cast<const NMenu*>(parent)) {
                isNMenuOrChild = true;
            }
            parent = parent->parentWidget();
        }
    }

    if (isNMenuOrChild) {
        const NMenuPrivate* menuData = menu ? menu->d_func() : d;

        switch (metric) {
            case PM_MenuPanelWidth:
                return 0;
            case QStyle::PM_MenuHMargin:
                return menuData->_itemPadding;
            case QStyle::PM_MenuVMargin:
                return 8;
            case QStyle::PM_MenuScrollerHeight:
                return 16;
            case QStyle::PM_SubMenuOverlap:
                return -2;
            case QStyle::PM_MenuDesktopFrameWidth:
                return 0;
            case QStyle::PM_MenuTearoffHeight:
                return 0;
            default:
                break;
        }
    }

    return QProxyStyle::pixelMetric(metric, option, widget);
}

int NMenuPrivate::Style::styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                                  QStyleHintReturn* result) const {
    if (hint == SH_Menu_Scrollable && qobject_cast<const NMenu*>(widget))
        return 1;
    return QProxyStyle::styleHint(hint, option, widget, result);
}

QSize NMenuPrivate::Style::sizeFromContents(ContentsType        type,
                                            const QStyleOption* option,
                                            const QSize&        size,
                                            const QWidget*      widget) const {
    bool isNMenuOrChild = false;
    if (widget) {
        const NMenu* menuWidget = qobject_cast<const NMenu*>(widget);
        if (menuWidget) {
            isNMenuOrChild = true;
        } else {
            QWidget* parent = widget->parentWidget();
            while (parent && !isNMenuOrChild) {
                if (qobject_cast<const NMenu*>(parent)) {
                    isNMenuOrChild = true;
                }
                parent = parent->parentWidget();
            }
        }
    }

    if (isNMenuOrChild && type == QStyle::CT_MenuItem) {
        if (const QStyleOptionMenuItem* mopt = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
            if (mopt->menuItemType == QStyleOptionMenuItem::Separator) {
                return QProxyStyle::sizeFromContents(type, option, size, widget);
            }
            const int slotWidth = d->_itemIconSize + d->_iconTextSpacing;
            int width = size.width() + 2 * d->_itemPadding;
            if (mopt->menuHasCheckableItems)
                width += slotWidth;
            if (mopt->maxIconWidth > 0)
                width += slotWidth;
            if (mopt->menuItemType == QStyleOptionMenuItem::SubMenu)
                width += slotWidth;
            // QMenu adds the widest shortcut to the column width after measuring the items.
            width += d->_iconTextSpacing;
            return QSize(width, qMax(d->_itemHeight, size.height() + 6));
        }
    }

    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

NMenuPrivate::NMenuPrivate(QObject* parent) : QObject(parent) {}

NMenuPrivate::~NMenuPrivate() {}
