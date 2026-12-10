#include "neditstyle.h"
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QStyleOptionFrame>
#include <QTextEdit>

NEditStyle::NEditStyle(const NEditStyleInterface* styleInterface, QStyle* style)
    : QProxyStyle(style), m_styleInterface(styleInterface) {}

void NEditStyle::drawPrimitive(PrimitiveElement    element,
                               const QStyleOption* option,
                               QPainter*           painter,
                               const QWidget*      widget) const {
    if ((element == PE_PanelLineEdit || element == PE_FrameLineEdit || element == PE_Frame) && widget) {
        bool isTextInput = qobject_cast<const QLineEdit*>(widget) || qobject_cast<const QTextEdit*>(widget) ||
                           qobject_cast<const QPlainTextEdit*>(widget);

        if (isTextInput && m_styleInterface) {
            if (const QStyleOptionFrame* fopt = qstyleoption_cast<const QStyleOptionFrame*>(option)) {
                QRect foregroundRect(m_styleInterface->shadowBorderWidth(),
                                     m_styleInterface->shadowBorderWidth(),
                                     widget->width() - 2 * m_styleInterface->shadowBorderWidth(),
                                     widget->height() - 2 * m_styleInterface->shadowBorderWidth());
                painter->save();
                painter->setRenderHints(QPainter::Antialiasing);

                bool isEnabled = fopt->state & QStyle::State_Enabled;
                bool hasFocus  = fopt->state & QStyle::State_HasFocus;
                bool hasHover  = fopt->state & QStyle::State_MouseOver;
                bool isDark    = m_styleInterface->isDarkMode();

                QColor bgColor = m_styleInterface->backgroundColorForState(isDark, isEnabled, hasFocus, hasHover);
                painter->setPen(Qt::NoPen);
                painter->setBrush(bgColor);
                painter->drawRoundedRect(
                    foregroundRect, m_styleInterface->borderRadius(), m_styleInterface->borderRadius());

                QColor borderColor = m_styleInterface->borderColorForState(isDark, isEnabled);
                painter->setPen(QPen(borderColor, m_styleInterface->borderWidth()));
                painter->setBrush(Qt::NoBrush);
                painter->drawRoundedRect(
                    foregroundRect, m_styleInterface->borderRadius(), m_styleInterface->borderRadius());

                QColor bottomLineColor = m_styleInterface->bottomLineColorForState(isDark, isEnabled, hasFocus);
                int    bottomLineWidth = m_styleInterface->bottomLineWidth(hasFocus);

                int          bottomRectHeight = bottomLineWidth + m_styleInterface->borderRadius() / 2;
                painter->setClipRect(0, foregroundRect.bottom() - bottomRectHeight + 4,
                                     widget->width(), bottomRectHeight * 2);
                painter->setPen(QPen(bottomLineColor, bottomLineWidth));
                painter->drawRoundedRect(
                    foregroundRect, m_styleInterface->borderRadius(), m_styleInterface->borderRadius());

                QColor selectionBgColor   = m_styleInterface->selectionBackgroundColor(isDark);
                QColor selectionTextColor = m_styleInterface->selectionTextColor(isDark);
                QColor textColor          = m_styleInterface->textColorForState(isDark, isEnabled);

                QPalette palette = widget->palette();
                palette.setColor(QPalette::Text, textColor);
                palette.setColor(QPalette::Highlight, selectionBgColor);
                palette.setColor(QPalette::HighlightedText, selectionTextColor);
                if (palette != widget->palette() || palette.resolveMask() != widget->palette().resolveMask())
                    const_cast<QWidget*>(widget)->setPalette(palette);
                if (const auto* editor = qobject_cast<const QAbstractScrollArea*>(widget)) {
                    if (editor->viewport()->palette() != palette
                        || editor->viewport()->palette().resolveMask() != palette.resolveMask())
                        editor->viewport()->setPalette(palette);
                }

                painter->restore();
                return;
            }
        }
    }

    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

int NEditStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const {
    if (metric == PM_DefaultFrameWidth && widget) {
        bool isTextInput = qobject_cast<const QLineEdit*>(widget) || qobject_cast<const QTextEdit*>(widget) ||
                           qobject_cast<const QPlainTextEdit*>(widget);

        if (isTextInput) {
            return 0;
        }
    }

    return QProxyStyle::pixelMetric(metric, option, widget);
}
