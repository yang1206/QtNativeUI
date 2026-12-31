#include "ncomboboxstyle.h"
#include <QComboBox>
#include <QGuiApplication>
#include <QLineEdit>
#include <QPainter>
#include <QStyleOptionComboBox>
#include "QtNativeUI/NComboBox.h"
#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NTheme.h"

NComboBoxStyle::NComboBoxStyle(const NComboBoxStyleInterface* styleInterface, QStyle* style)
    : QProxyStyle(style),
      m_styleInterface(styleInterface),
      m_downArrow(nIcon->fromRegular(NRegularIconType::ChevronDown12Regular, 10)),
      m_upArrow(nIcon->fromRegular(NRegularIconType::ChevronUp12Regular, 10)) {
    connect(qGuiApp, &QGuiApplication::fontDatabaseChanged, this, [this] { m_label.reset(); });
}

QString NComboBoxStyle::elidedLabel(const QString& text, const QFontMetrics& metrics, int width,
                                    Qt::LayoutDirection direction) const {
    // Retain at most one long label per style. Metrics include the font and paint device DPI.
    if (text.size() < 128 || text.size() > 32768) {
        m_label.reset();
        return metrics.elidedText(text, Qt::ElideRight, width);
    }
    const auto appDirection = QGuiApplication::layoutDirection();
    if (m_label && m_label->width == width && m_label->direction == direction &&
        m_label->appDirection == appDirection && m_label->metrics == metrics && m_label->text == text)
        return m_label->elided;

    const QString result = metrics.elidedText(text, Qt::ElideRight, width);
    if (result.size() >= text.size() || result.size() > 1024) {
        m_label.reset();
        return result;
    }
    // Model strings can refer to external storage via QString::fromRawData.
    m_label = Label{QString(text.constData(), text.size()), QString(result.constData(), result.size()),
                    metrics, width, direction, appDirection};
    return result;
}

void NComboBoxStyle::drawPrimitive(PrimitiveElement    element,
                                   const QStyleOption* option,
                                   QPainter*           painter,
                                   const QWidget*      widget) const {
    if (element == PE_FrameFocusRect && qobject_cast<const NComboBox*>(widget)) {
        return;
    }
#ifndef Q_OS_WIN
    if (element == PE_PanelMenu && widget && widget->objectName() == QStringLiteral("NComboBoxContainer")) {
        return;
    }
#endif

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void NComboBoxStyle::drawComplexControl(ComplexControl             control,
                                        const QStyleOptionComplex* option,
                                        QPainter*                  painter,
                                        const QWidget*             widget) const {
    if (control == CC_ComboBox && qobject_cast<const NComboBox*>(widget)) {
        const QStyleOptionComboBox* comboOpt = qstyleoption_cast<const QStyleOptionComboBox*>(option);
        if (!comboOpt) {
            QProxyStyle::drawComplexControl(control, option, painter, widget);
            return;
        }

        QRect frameRect = subControlRect(control, comboOpt, SC_ComboBoxFrame, widget);
        QRect arrowRect = subControlRect(control, comboOpt, SC_ComboBoxArrow, widget);

        QRect foregroundRect(frameRect.x() + m_styleInterface->shadowBorderWidth(),
                             frameRect.y() + m_styleInterface->shadowBorderWidth(),
                             frameRect.width() - 2 * m_styleInterface->shadowBorderWidth(),
                             frameRect.height() - 2 * m_styleInterface->shadowBorderWidth());

        painter->save();
        painter->setRenderHints(QPainter::Antialiasing);

        bool isDark       = m_styleInterface->isDarkMode();
        bool isEnabled    = comboOpt->state & QStyle::State_Enabled;
        bool hasFocus     = comboOpt->state & QStyle::State_HasFocus;
        bool hasHover     = comboOpt->state & QStyle::State_MouseOver;
        bool isPressed    = comboOpt->state & QStyle::State_Sunken;
        bool isArrowHover = (comboOpt->activeSubControls & SC_ComboBoxArrow) && hasHover;
        bool isEditable   = comboOpt->editable;

        QColor bgColor = m_styleInterface->backgroundColorForState(isDark, isEnabled, hasFocus, hasHover);
        painter->setPen(Qt::NoPen);
        painter->setBrush(bgColor);
        painter->drawRoundedRect(foregroundRect, m_styleInterface->borderRadius(), m_styleInterface->borderRadius());

        QColor borderColor = m_styleInterface->borderColorForState(isDark, isEnabled);
        painter->setPen(QPen(borderColor, m_styleInterface->borderWidth()));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(foregroundRect, m_styleInterface->borderRadius(), m_styleInterface->borderRadius());

        if (!isPressed || isEditable) {
            QColor bottomLineColor =
                m_styleInterface->bottomLineColorForState(isDark, isEnabled, hasFocus && isEditable);
            int bottomLineWidth = m_styleInterface->bottomLineWidth(hasFocus && isEditable);

            const int bottomRectHeight = bottomLineWidth + m_styleInterface->borderRadius() / 2;
            painter->setClipRect(0,
                                 foregroundRect.bottom() - bottomRectHeight + 4,
                                 widget->width(),
                                 bottomRectHeight * 2,
                                 Qt::IntersectClip);
            painter->setPen(QPen(bottomLineColor, bottomLineWidth));
            painter->drawRoundedRect(
                foregroundRect, m_styleInterface->borderRadius(), m_styleInterface->borderRadius());
        }

        painter->restore();
        painter->save();

        QColor arrowBgColor =
            m_styleInterface->dropdownButtonBackgroundColor(isDark, isEnabled, isArrowHover, isPressed);

        painter->setPen(Qt::NoPen);
        painter->setBrush(arrowBgColor);

        QRect arrowBgRect = arrowRect.adjusted(0, 4, 0, -4);
        if (arrowBgColor.alpha() != 0)
            painter->drawRoundedRect(arrowBgRect, 4, 4);

        const QIcon& arrowIcon = m_styleInterface->isDropdownVisible() ? m_upArrow : m_downArrow;
        arrowIcon.paint(painter, arrowRect, Qt::AlignCenter, isEnabled ? QIcon::Normal : QIcon::Disabled);

        QColor textColor          = m_styleInterface->textColorForState(isDark, isEnabled);
        QColor selectionBgColor   = m_styleInterface->selectionBackgroundColor(isDark);
        QColor selectionTextColor = m_styleInterface->selectionTextColor(isDark);

        if (const NComboBox* comboBox = qobject_cast<const NComboBox*>(widget)) {
            NComboBox* nonConstComboBox = const_cast<NComboBox*>(comboBox);
            QPalette   pal              = nonConstComboBox->palette();
            pal.setColor(QPalette::Text, textColor);
            pal.setColor(QPalette::ButtonText, textColor);
            pal.setColor(QPalette::Highlight, selectionBgColor);
            pal.setColor(QPalette::HighlightedText, selectionTextColor);
            if (pal != comboBox->palette() || pal.resolveMask() != comboBox->palette().resolveMask())
                nonConstComboBox->setPalette(pal);

            if (comboBox->isEditable() && comboBox->getLineEdit()) {
                QLineEdit* lineEdit    = comboBox->getLineEdit();
                QPalette   lineEditPal = lineEdit->palette();
                lineEditPal.setColor(QPalette::Text, textColor);
                lineEditPal.setColor(QPalette::Highlight, selectionBgColor);
                lineEditPal.setColor(QPalette::HighlightedText, selectionTextColor);
                if (lineEditPal != lineEdit->palette() ||
                    lineEditPal.resolveMask() != lineEdit->palette().resolveMask())
                    lineEdit->setPalette(lineEditPal);
            }
        }

        painter->restore();
        return;
    }

    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

void NComboBoxStyle::drawControl(ControlElement      element,
                                 const QStyleOption* option,
                                 QPainter*           painter,
                                 const QWidget*      widget) const {
    if (element == CE_ShapedFrame && widget && widget->objectName() == QStringLiteral("NComboBoxContainer")) {
        const int    radius         = NDesignToken(NDesignTokenKey::CornerRadiusMedium).toInt();
        const int    inset          = m_styleInterface->shadowBorderWidth();
        const QRectF foregroundRect = QRectF(option->rect).adjusted(inset + 0.5, 0.5, -inset - 0.5, -0.5);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(NThemeColor(NFluentColorKey::ControlStrokeColorSecondary, nTheme->themeMode()));
        painter->setBrush(NThemeColor(NFluentColorKey::SolidBackgroundFillColorTertiary, nTheme->themeMode()));
        painter->drawRoundedRect(foregroundRect, radius, radius);
        painter->restore();
        return;
    }

    if (element == CE_ItemViewItem) {
        if (const QStyleOptionViewItem* vopt = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
            int margin = 2;
            painter->save();
            painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
            painter->setPen(Qt::NoPen);
            QRect optionRect = option->rect;
            optionRect.adjust(0, margin, -margin, -margin);
#ifndef Q_OS_WIN
            optionRect.adjust(6, 0, -6, 0);
#endif
            if (option->state & (QStyle::State_Selected | QStyle::State_MouseOver)) {
                painter->setBrush(NThemeColor(NFluentColorKey::SubtleFillColorSecondary, nTheme->themeMode()));
                painter->drawRoundedRect(optionRect, 5, 5);
            }
            if (option->state & QStyle::State_Selected) {
                painter->setBrush(nTheme->isDarkMode() ? nTheme->accentColor().lighter()
                                                       : nTheme->accentColor().darker());
                const QRect marker = visualRect(vopt->direction,
                                                optionRect,
                                                QRect(optionRect.left() + 3, optionRect.top(), 3, optionRect.height()));
                painter->drawRoundedRect(
                    QRectF(marker.x(), optionRect.y() + optionRect.height() * 0.2, 3, optionRect.height() * 0.6), 2, 2);
            }
            const bool enabled = vopt->state.testFlag(State_Enabled);
            painter->setPen(m_styleInterface->textColorForState(m_styleInterface->isDarkMode(), enabled));
            painter->setFont(vopt->font);
            QRect content = option->rect.adjusted(15, 0, -8, 0);
            if (!vopt->icon.isNull()) {
                const QSize size = vopt->decorationSize.boundedTo(content.size());
                const QRect iconRect(
                    content.left(), content.center().y() - size.height() / 2, size.width(), size.height());
                vopt->icon.paint(painter,
                                 visualRect(vopt->direction, option->rect, iconRect),
                                 Qt::AlignCenter,
                                 enabled ? QIcon::Normal : QIcon::Disabled);
                content.adjust(size.width() + 6, 0, 0, 0);
            }
            const auto alignment = visualAlignment(vopt->direction, vopt->displayAlignment);
            painter->drawText(visualRect(vopt->direction, option->rect, content),
                              alignment | Qt::AlignVCenter | Qt::TextSingleLine,
                              vopt->fontMetrics.elidedText(vopt->text, vopt->textElideMode, content.width()));
            painter->restore();
        }
        return;
    }
    if (element == CE_ComboBoxLabel || element == CE_PushButtonBevel) {
        if (qobject_cast<const NComboBox*>(widget)) {
            if (element == CE_ComboBoxLabel) {
                const QStyleOptionComboBox* comboOpt = qstyleoption_cast<const QStyleOptionComboBox*>(option);
                if (comboOpt && !comboOpt->editable) {
                    QRect  editRect    = subControlRect(CC_ComboBox, comboOpt, SC_ComboBoxEditField, widget);
                    QRect  contentRect = editRect.adjusted(4, 0, -4, 0);
                    bool   isDark      = m_styleInterface->isDarkMode();
                    bool   isEnabled   = comboOpt->state & QStyle::State_Enabled;
                    QColor textColor   = m_styleInterface->textColorForState(isDark, isEnabled);
                    painter->save();
                    painter->setPen(textColor);
                    const bool rtl = comboOpt->direction == Qt::RightToLeft;
                    if (!comboOpt->currentIcon.isNull()) {
                        const QSize size = comboOpt->iconSize.boundedTo(contentRect.size());
                        const QRect iconRect(rtl ? contentRect.right() + 1 - size.width() : contentRect.left(),
                                             contentRect.center().y() - size.height() / 2,
                                             size.width(),
                                             size.height());
                        comboOpt->currentIcon.paint(
                            painter, iconRect, Qt::AlignCenter, isEnabled ? QIcon::Normal : QIcon::Disabled);
                        const int offset = size.width() + 6;
                        contentRect.adjust(rtl ? 0 : offset, 0, rtl ? -offset : 0, 0);
                    }
                    painter->drawText(
                        contentRect,
                        visualAlignment(comboOpt->direction, Qt::AlignLeading) | Qt::AlignVCenter | Qt::TextSingleLine,
                        elidedLabel(comboOpt->currentText, painter->fontMetrics(), contentRect.width(),
                                    comboOpt->direction));
                    painter->restore();
                    return;
                }
            }
            return;
        }
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

QRect NComboBoxStyle::subControlRect(ComplexControl             cc,
                                     const QStyleOptionComplex* opt,
                                     SubControl                 sc,
                                     const QWidget*             widget) const {
    if (cc == CC_ComboBox && qobject_cast<const NComboBox*>(widget)) {
        const QStyleOptionComboBox* comboOpt = qstyleoption_cast<const QStyleOptionComboBox*>(opt);
        if (!comboOpt) {
            return QProxyStyle::subControlRect(cc, opt, sc, widget);
        }

        QRect comboRect  = opt->rect;
        int   margin     = 4;
        int   arrowWidth = qMax(0, comboRect.height() - 4 * margin);

        switch (sc) {
            case SC_ComboBoxFrame:
                return comboRect;

            case SC_ComboBoxArrow:
                return visualRect(opt->direction,
                                  comboRect,
                                  QRect(comboRect.right() - arrowWidth - margin,
                                        comboRect.top() + margin,
                                        arrowWidth,
                                        comboRect.height() - 2 * margin));

            case SC_ComboBoxEditField: {
                int leftMargin = margin + m_styleInterface->shadowBorderWidth();
                int editWidth  = comboRect.width() - arrowWidth - 2 * margin - leftMargin;
                return visualRect(opt->direction,
                                  comboRect,
                                  QRect(comboRect.left() + leftMargin,
                                        comboRect.top() + margin,
                                        editWidth,
                                        comboRect.height() - 2 * margin));
            }

            case SC_ComboBoxListBoxPopup:
                return comboRect.adjusted(0, -2, 0, 2);

            default:
                break;
        }
    }

    return QProxyStyle::subControlRect(cc, opt, sc, widget);
}

QStyle::SubControl NComboBoxStyle::hitTestComplexControl(ComplexControl             control,
                                                         const QStyleOptionComplex* option,
                                                         const QPoint&              pos,
                                                         const QWidget*             widget) const {
    if (control == CC_ComboBox && qobject_cast<const NComboBox*>(widget)) {
        QRect arrowRect = subControlRect(control, option, SC_ComboBoxArrow, widget);
        QRect editRect  = subControlRect(control, option, SC_ComboBoxEditField, widget);

        if (arrowRect.contains(pos)) {
            return SC_ComboBoxArrow;
        } else if (editRect.contains(pos)) {
            return SC_ComboBoxEditField;
        } else {
            return SC_ComboBoxFrame;
        }
    }

    return QProxyStyle::hitTestComplexControl(control, option, pos, widget);
}

int NComboBoxStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const {
    if (metric == PM_DefaultFrameWidth && qobject_cast<const NComboBox*>(widget)) {
        return 0;
    }

    return QProxyStyle::pixelMetric(metric, option, widget);
}

int NComboBoxStyle::styleHint(StyleHint           hint,
                              const QStyleOption* option,
                              const QWidget*      widget,
                              QStyleHintReturn*   result) const {
    if (hint == SH_ComboBox_Popup && qobject_cast<const NComboBox*>(widget))
        return 0;
    return QProxyStyle::styleHint(hint, option, widget, result);
}

QSize NComboBoxStyle::sizeFromContents(ContentsType        type,
                                       const QStyleOption* option,
                                       const QSize&        size,
                                       const QWidget*      widget) const {
    if (type == CT_ItemViewItem) {
        QSize itemSize = QProxyStyle::sizeFromContents(type, option, size, widget);
        itemSize.setHeight(qMax(32, itemSize.height()));
        return itemSize;
    }
    if (type == CT_ComboBox && qobject_cast<const NComboBox*>(widget)) {
        return QSize(size.width() + 68, qMax(35, size.height() + 10));
    }

    return QProxyStyle::sizeFromContents(type, option, size, widget);
}
