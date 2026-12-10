#include "ninfobar_p.h"

#include <QBoxLayout>
#include <QEvent>
#include <QPainter>
#include <QTimer>
#include <QVariantAnimation>

#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NTheme.h"

namespace {

constexpr int horizontalMargin = 20;
constexpr int topMargin        = 50;
constexpr int bottomMargin     = 20;
constexpr int spacing          = 15;
constexpr int textTop          = 15;
constexpr int textBottom       = 15;
constexpr int lineSpacing      = 8;
constexpr int wrapFlags        = Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap | Qt::TextWrapAnywhere;

struct InfoBarColors {
    NFluentColorKey::Key background;
    NFluentColorKey::Key accent;
};

InfoBarColors colorsFor(NInfoBarType::InfoMode severity) {
    switch (severity) {
        case NInfoBarType::Success:
            return {NFluentColorKey::SystemFillColorSuccessBackground, NFluentColorKey::SystemFillColorSuccess};
        case NInfoBarType::Warning:
            return {NFluentColorKey::SystemFillColorCautionBackground, NFluentColorKey::SystemFillColorCaution};
        case NInfoBarType::Error:
            return {NFluentColorKey::SystemFillColorCriticalBackground, NFluentColorKey::SystemFillColorCritical};
        default:
            return {NFluentColorKey::SystemFillColorSolidAttentionBackground,
                    NFluentColorKey::SystemFillColorAttentionBackground};
    }
}

} // namespace

NInfoBarManager* NInfoBarManager::forHost(QWidget* host) {
    if (auto* manager = host->findChild<NInfoBarManager*>(QString(), Qt::FindDirectChildrenOnly))
        return manager;
    return new NInfoBarManager(host);
}

NInfoBarManager::NInfoBarManager(QWidget* host) : QObject(host) { host->installEventFilter(this); }

void NInfoBarManager::add(NInfoBar* bar) {
    const auto position = bar->d_func()->_position;
    _stacks[position].append(bar);
    layout(position, false);
}

void NInfoBarManager::remove(NInfoBar* bar) {
    const auto position = bar->d_func()->_position;
    auto       stack    = _stacks.find(position);
    if (stack == _stacks.end() || !stack.value().removeOne(bar))
        return;
    if (stack.value().isEmpty()) {
        _stacks.erase(stack);
        return;
    }

    // The host may be destroying its children. Its manager owns this callback.
    QTimer::singleShot(0, this, [this, position] { layout(position, true); });
}

bool NInfoBarManager::eventFilter(QObject* watched, QEvent* event) {
    if (watched == parent() && event->type() == QEvent::Resize) {
        const auto positions = _stacks.keys();
        for (auto position : positions)
            layout(position, false);
    }
    return QObject::eventFilter(watched, event);
}

void NInfoBarManager::layout(NInfoBarType::PositionPolicy position, bool animate) {
    const auto stack = _stacks.constFind(position);
    if (stack == _stacks.cend())
        return;

    const auto* host = static_cast<QWidget*>(parent());
    const bool  left =
        position == NInfoBarType::TopLeft || position == NInfoBarType::BottomLeft || position == NInfoBarType::Left;
    const bool right =
        position == NInfoBarType::TopRight || position == NInfoBarType::BottomRight || position == NInfoBarType::Right;
    const bool bottom = position == NInfoBarType::Bottom || position == NInfoBarType::BottomLeft ||
                        position == NInfoBarType::BottomRight;
    const bool side      = position == NInfoBarType::Left || position == NInfoBarType::Right;
    const int  margin    = qMin(horizontalMargin, host->width() / 4);
    const int  top       = qMin(topMargin, host->height() / 4);
    const int  lowerEdge = host->height() - qMin(bottomMargin, host->height() / 4);
    int        edge      = bottom ? lowerEdge : (side ? host->height() / 2 : top);
    for (auto* bar : stack.value()) {
        auto* d = bar->d_func();
        if (!d->_closing)
            d->updateNotificationSize(host->width() - 2 * margin);

        const int y = bottom ? edge - bar->height() : edge;
        if (y < top || y + bar->height() > lowerEdge) {
            bar->hide();
            continue;
        }

        const int  x        = left    ? margin
                              : right ? host->width() - margin - bar->width()
                                      : (host->width() - bar->width()) / 2;
        const bool entering = !d->_hasAnchor;
        d->setAnchor(QPoint(x, y), animate);
        if (entering) {
            const QPoint offset = left    ? QPoint(-bar->width() - x, 0)
                                  : right ? QPoint(host->width() - x, 0)
                                          : QPoint(0, -25);
            d->animateOffset(offset, left || right ? 450 : 250);
        }
        if (bar->isHidden() && !d->_closing)
            bar->show();
        edge += (bottom ? -1 : 1) * (bar->height() + spacing);
    }
}

void NInfoBarPrivate::setup(NInfoBarType::InfoMode severity,
                            const QString&         title,
                            const QString&         message,
                            bool                   showCloseButton) {
    Q_Q(NInfoBar);
    _severity  = severity;
    _title     = title;
    _message   = message;
    _themeMode = nTheme->isDarkMode() ? NThemeType::Dark : NThemeType::Light;
    q->setObjectName(QStringLiteral("NInfoBar"));
    q->setAccessibleName(title);
    q->setAccessibleDescription(message);

    auto* layout = new QHBoxLayout(q);
    layout->setContentsMargins(0, 0, 15, 0);
    layout->addStretch();
    if (!_isFloatingNotification) {
        _widgetsLayout = new QHBoxLayout;
        _widgetsLayout->setSpacing(8);
        layout->addLayout(_widgetsLayout);
    }
    if (showCloseButton) {
        _closeButton = new NPushButton(q);
        _closeButton->setObjectName(QStringLiteral("closeButton"));
        _closeButton->setAccessibleName(NInfoBar::tr("Close notification"));
        _closeButton->setTransparentBackground(true);
        _closeButton->setFixedSize(30, 30);
        _closeButton->setFlat(true);
        _closeButton->setIcon(nIcon->fromRegular(NRegularIconType::Dismiss12Regular));
        _closeButton->setIconSize(QSize(12, 12));
        _closeButton->setBorderRadius(5);
        const auto hover =
            _severity == NInfoBarType::Information ? colorsFor(_severity).accent : colorsFor(_severity).background;
        _closeButton->setLightHoverColor(NThemeColor(hover, NThemeType::Light));
        _closeButton->setDarkHoverColor(NThemeColor(hover, NThemeType::Dark));
        QObject::connect(_closeButton, &NPushButton::clicked, q, &NInfoBar::dismiss);
        layout->addWidget(_closeButton);
    }

    connect(nTheme, &NTheme::themeModeChanged, q, [this] {
        _themeMode = nTheme->isDarkMode() ? NThemeType::Dark : NThemeType::Light;
        invalidateFace();
    });
    connect(nTheme, &NTheme::accentColorChanged, q, [this] { invalidateFace(); });
    calculateTextLayout();
}

void NInfoBarPrivate::showNotification(int duration) {
    Q_Q(NInfoBar);
    _manager = NInfoBarManager::forHost(q->parentWidget());
    _manager->add(q);
    if (duration > 0) {
        const int entryTime = _position == NInfoBarType::Top || _position == NInfoBarType::Bottom ? 250 : 450;
        QTimer::singleShot(entryTime, q, [q, duration] { QTimer::singleShot(duration, q, &NInfoBar::dismiss); });
    }
}

void NInfoBarPrivate::requestDismiss() {
    Q_Q(NInfoBar);
    if (_closing)
        return;
    _closing = true;
    if (_motion)
        _motion->stop();
    if (!q->isVisible()) {
        q->deleteLater();
        return;
    }

    // Capture the child button together with the face, then fade the same pixels on every frame.
    const qreal dpr = q->devicePixelRatioF();
    QPixmap     frame(q->size() * dpr);
    frame.setDevicePixelRatio(dpr);
    frame.fill(Qt::transparent);
    q->render(&frame, QPoint(), QRegion(), QWidget::DrawChildren);
    _closingFrame = frame;
    _face         = QPixmap();
    if (_closeButton)
        _closeButton->hide();
    q->setAttribute(Qt::WA_TransparentForMouseEvents);

    auto* fade = new QVariantAnimation(q);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    fade->setDuration(220);
    fade->setEasingCurve(QEasingCurve::InOutSine);
    connect(fade, &QVariantAnimation::valueChanged, q, [this, q](const QVariant& value) {
        _opacity = value.toReal();
        q->update();
    });
    connect(fade, &QVariantAnimation::finished, q, &QObject::deleteLater);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void NInfoBarPrivate::setAnchor(const QPoint& anchor, bool animate) {
    Q_Q(NInfoBar);
    if (_hasAnchor && _anchor == anchor)
        return;
    const bool   slide  = animate && _hasAnchor && !_closing && q->isVisible();
    const QPoint offset = q->pos() - anchor;
    _anchor             = anchor;
    _hasAnchor          = true;
    if (slide) {
        animateOffset(offset, 200);
    } else if (!_closing && _motion && _motion->state() == QAbstractAnimation::Running) {
        q->move(_anchor + _motion->currentValue().toPoint());
    } else {
        q->move(_anchor);
    }
}

void NInfoBarPrivate::animateOffset(const QPoint& startOffset, int duration) {
    Q_Q(NInfoBar);
    if (!_motion) {
        _motion = new QVariantAnimation(q);
        _motion->setEndValue(QPoint());
        _motion->setEasingCurve(QEasingCurve::InOutSine);
        connect(_motion, &QVariantAnimation::valueChanged, q, [this, q](const QVariant& value) {
            q->move(_anchor + value.toPoint());
        });
    }
    _motion->stop();
    _motion->setDuration(duration);
    _motion->setStartValue(startOffset);
    q->move(_anchor + startOffset);
    _motion->start();
}

void NInfoBarPrivate::updateNotificationSize(int availableWidth) {
    Q_Q(NInfoBar);
    const int width = qMax(1, qMin(_preferredWidth, availableWidth));
    if (q->width() != width || q->minimumWidth() != width) {
        q->setFixedWidth(width);
        calculateTextLayout();
    }
    if (q->height() != q->minimumHeight())
        q->resize(width, q->minimumHeight());
}

void NInfoBarPrivate::calculateTextLayout() {
    Q_Q(NInfoBar);
    _titleFont = q->font();
    _titleFont.setPixelSize(16);
    _titleFont.setBold(true);
    _messageFont = q->font();
    _messageFont.setPixelSize(14);
    _messageFont.setWeight(QFont::Medium);

    const QFontMetrics titleMetrics(_titleFont);
    const QFontMetrics messageMetrics(_messageFont);
    _titleWidth  = titleMetrics.horizontalAdvance(_title);
    _titleHeight = titleMetrics.height();
    const int contentWidth =
        _titleWidth + (_title.isEmpty() ? 0 : _textSpacing) + messageMetrics.horizontalAdvance(_message);
    const int decorationWidth = _textLeft + 2 * _shadowBorderWidth + (_closeButton ? 50 : 20);
    const int actionWidth = _widgetsLayout && _widgetsLayout->count() > 0 ? _widgetsLayout->sizeHint().width() + 10 : 0;
    _preferredWidth       = qBound(300, qMax(200, contentWidth) + decorationWidth, 600);
    _textWidth            = qMax(1, q->width() - decorationWidth - actionWidth);
    _isLongMessage        = contentWidth > _textWidth || _message.contains(QLatin1Char('\n')) || _message.size() > 50;
    _displayTitle         = titleMetrics.elidedText(_title, Qt::ElideRight, _textWidth);

    int height = _minHeight;
    if (_isLongMessage) {
        const int titleBlock    = _title.isEmpty() ? 0 : _titleHeight + (_message.isEmpty() ? 0 : lineSpacing);
        const int messageHeight = messageMetrics.boundingRect(QRect(0, 0, _textWidth, 0), wrapFlags, _message).height();
        height                  = qMax(height, textTop + titleBlock + messageHeight + textBottom);
    }
    if (q->minimumHeight() != height)
        q->setMinimumHeight(height);
    invalidateFace();
}

void NInfoBarPrivate::invalidateFace() {
    Q_Q(NInfoBar);
    _face = QPixmap();
    q->update();
}

void NInfoBarPrivate::paint(QPainter* painter) {
    Q_Q(NInfoBar);
    if (!_closingFrame.isNull()) {
        painter->setOpacity(_opacity);
        painter->drawPixmap(QPoint(), _closingFrame);
        return;
    }
    if (!_isFloatingNotification) {
        drawFace(painter);
        return;
    }

    const qreal dpr    = painter->device()->devicePixelRatioF();
    const QSize pixels = q->size() * dpr;
    if (_face.size() != pixels || _face.devicePixelRatio() != dpr) {
        _face = QPixmap(pixels);
        _face.setDevicePixelRatio(dpr);
        _face.fill(Qt::transparent);
        QPainter facePainter(&_face);
        drawFace(&facePainter);
    }
    painter->drawPixmap(QPoint(), _face);
}

void NInfoBarPrivate::drawFace(QPainter* painter) {
    Q_Q(NInfoBar);
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    nTheme->drawEffectShadow(painter, q->rect(), _shadowBorderWidth, _borderRadius, NDesignTokenKey::ElevationRest);
    const auto colors = colorsFor(_severity);
    painter->setPen(NThemeColor(NFluentColorKey::CardStrokeColorDefault, _themeMode));
    painter->setBrush(NThemeColor(colors.background, _themeMode));
    painter->drawRoundedRect(
        q->rect().adjusted(_shadowBorderWidth, _shadowBorderWidth, -_shadowBorderWidth, -_shadowBorderWidth),
        _borderRadius,
        _borderRadius);

    const int iconY = _isLongMessage ? textTop + _titleHeight / 2 + 2 : q->height() / 2;
    if (_severity == NInfoBarType::Information) {
        const int    size = 2 * _iconSize;
        const QColor color =
            _themeMode == NThemeType::Dark ? nTheme->accentColor().dark() : nTheme->accentColor().light();
        nIcon->fromFilled(NFilledIconType::Info12Filled, size, color)
            .paint(painter, QRect(_leftPadding, iconY - size / 2, size, size));
    } else {
        const QPoint center(_leftPadding + _iconSize, iconY);
        painter->setPen(Qt::NoPen);
        painter->setBrush(NThemeColor(colors.accent, _themeMode));
        painter->drawEllipse(center, 9, 9);
        const QColor color = NThemeColor(NFluentColorKey::TextFillColorPrimary,
                                         _themeMode == NThemeType::Dark ? NThemeType::Light : NThemeType::Dark);
        const QIcon  icon =
            _severity == NInfoBarType::Warning
                 ? nIcon->fromFilled(NFilledIconType::Important12Filled, _iconSize, color)
                 : nIcon->fromRegular(_severity == NInfoBarType::Success ? NRegularIconType::Checkmark12Regular
                                                                        : NRegularIconType::Dismiss12Regular,
                                     _iconSize,
                                     color);
        icon.paint(painter, QRect(center.x() - _iconSize / 2, center.y() - _iconSize / 2, _iconSize, _iconSize));
    }
    drawText(painter);
}

void NInfoBarPrivate::drawText(QPainter* painter) {
    Q_Q(NInfoBar);
    const int y = _isLongMessage ? textTop : (q->height() - _titleHeight) / 2;
    painter->setPen(NThemeColor(NFluentColorKey::TextFillColorPrimary, _themeMode));
    painter->setFont(_titleFont);
    painter->drawText(QRect(_textLeft, y, _textWidth, _titleHeight), Qt::AlignLeft | Qt::AlignVCenter, _displayTitle);
    if (_message.isEmpty())
        return;

    painter->setFont(_messageFont);
    if (_isLongMessage) {
        const int messageY = y + (_title.isEmpty() ? 0 : _titleHeight + lineSpacing);
        painter->drawText(
            QRect(_textLeft, messageY, _textWidth, qMax(0, q->height() - messageY - textBottom)), wrapFlags, _message);
    } else {
        const int offset = _title.isEmpty() ? 0 : _titleWidth + _textSpacing;
        painter->drawText(QRect(_textLeft + offset, y + 1, _textWidth - offset, _titleHeight),
                          Qt::AlignLeft | Qt::AlignVCenter,
                          _message);
    }
}
