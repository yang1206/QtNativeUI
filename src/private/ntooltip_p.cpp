//
// Created by Yang1206 on 2025/4/6.
//

#include "ntooltip_p.h"
#include <QApplication>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QScreen>
#include <QTimer>
#include <limits>
#include <typeinfo>
#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NToolTip.h"

NToolTipPrivate::NToolTipPrivate(QObject* parent) : QObject(parent) {}

NToolTipPrivate::~NToolTipPrivate() {}

void NToolTipPrivate::updateGeometry() {
    auto* tip = q_ptr;
    const QRect target = anchor ? QRect(anchor->mapToGlobal(QPoint()), anchor->size()) : QRect();
    auto* screen = anchor ? QApplication::screenAt(target.center()) : tip->screen();
    if (!screen && anchor)
        screen = anchor->screen();
    const QRect area = screen ? screen->availableGeometry() : QRect();
    constexpr int preferredMaximumWidth = 360;
    const int maximumWidth = area.isValid() ? qMin(preferredMaximumWidth, area.width()) : preferredMaximumWidth;

    // Measure before enabling wrapping so short hints stay compact.
    // QLabel invalidates its layout and paint even for an unchanged wrap mode.
    // Keep those refreshes for subclasses that may draw additional content.
    const bool customTip = typeid(*tip) != typeid(NToolTip);
    if (customTip || label->wordWrap())
        label->setWordWrap(false);
    tip->ensurePolished();
    label->ensurePolished();
    const auto outerMargins = tip->layout()->contentsMargins();
    const auto innerMargins = containerLayout->contentsMargins();
    const int horizontalMargins = outerMargins.left() + outerMargins.right()
                                + innerMargins.left() + innerMargins.right();
    const int verticalMargins = outerMargins.top() + outerMargins.bottom()
                              + innerMargins.top() + innerMargins.bottom();
    const int labelWidth = qMax(1, maximumWidth - horizontalMargins);
    const bool wrap = label->sizeHint().width() > labelWidth;
    if (customTip || label->wordWrap() != wrap)
        label->setWordWrap(wrap);
    containerLayout->invalidate();
    tip->layout()->invalidate();
    if (label->wordWrap()) {
        tip->resize(maximumWidth, label->heightForWidth(labelWidth) + verticalMargins);
    } else {
        tip->resize(label->sizeHint() + QSize(horizontalMargins, verticalMargins));
    }
    if (!anchor || !area.isValid())
        return;

    const auto margins = tip->layout()->contentsMargins();
    const int width = tip->width();
    const int height = tip->height();
    const int above = target.top() - height;
    const int below = target.bottom() + 1;
    const int left = target.left() - width;
    const int right = target.right() + 1;
    int x = target.left() + target.width() / 2 - width / 2;
    int y;

    if (position == NToolTipPosition::LEFT || position == NToolTipPosition::RIGHT) {
        const bool preferLeft = position == NToolTipPosition::LEFT;
        x = preferLeft ? left : right;
        if (preferLeft && left < area.left() && right + width - 1 <= area.right())
            x = right;
        else if (!preferLeft && right + width - 1 > area.right() && left >= area.left())
            x = left;
        y = target.top() + (target.height() - height) / 2;
    } else {
        if (position == NToolTipPosition::TOP_LEFT || position == NToolTipPosition::BOTTOM_LEFT)
            x = target.left() - margins.left();
        else if (position == NToolTipPosition::TOP_RIGHT || position == NToolTipPosition::BOTTOM_RIGHT)
            x = right - width + margins.right();

        const bool preferAbove = position != NToolTipPosition::BOTTOM
                              && position != NToolTipPosition::BOTTOM_LEFT
                              && position != NToolTipPosition::BOTTOM_RIGHT;
        y = preferAbove ? above : below;
        if (preferAbove && above < area.top() && below + height - 1 <= area.bottom())
            y = below;
        else if (!preferAbove && below + height - 1 > area.bottom() && above >= area.top())
            y = above;
    }

    tip->move(qBound(area.left(), x, qMax(area.left(), area.right() - width + 1)),
              qBound(area.top(), y, qMax(area.top(), area.bottom() - height + 1)));
}

void NToolTipPrivate::restartTimer() {
    timer->stop();
    if (duration > 0) {
        const int remainingFade = opacityAnimation->duration() - opacityAnimation->currentTime();
        timer->start(int(qMin<qint64>(qint64(duration) + remainingFade, std::numeric_limits<int>::max())));
    }
}

void NToolTipPrivate::updateStyle() {
    if (!q_ptr)
        return;

    QColor bgColor     = isDark ? _pDarkBackgroundColor : _pLightBackgroundColor;
    QColor textColor   = isDark ? _pDarkTextColor : _pLightTextColor;
    QColor borderColor = isDark ? _pDarkBorderColor : _pLightBorderColor;

    QString containerStyle = QString("QWidget#container {"
                                     "  background-color: %1;"
                                     "  border: 1px solid %2;"
                                     "  border-radius: %3px;"
                                     "}")
                                 .arg(bgColor.name(), borderColor.name(), QString::number(_pBorderRadius));

    // 设置标签样式
    QString labelStyle = QString("QLabel#contentLabel {"
                                 "  color: %1;"
                                 "  font-size: %2px;"
                                 "  padding: %3px;"
                                 "}")
                             .arg(textColor.name(),
                                  QString::number(NDesignToken(NDesignTokenKey::FontSizeBody).toInt()),
                                  QString::number(_pContentPadding));

    container->setStyleSheet(containerStyle);
    label->setStyleSheet(labelStyle);

    if (shadowEffect)
        shadowEffect->setBlurRadius(_pShadowRadius);
    if (q_ptr->isVisible())
        updateGeometry();
}
