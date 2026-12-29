#include "nnavigationstyle_p.h"

#include <QPainter>
#include "naccessible_p.h"
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QStyleOption>

#include "QtNativeUI/NFluentColors.h"
#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NTheme.h"
#include "nnavigationnode_p.h"
#include "nnavigationtreeview_p.h"
#include "nselectionindicator_p.h"
#include "nnavigationanimation_p.h"

NNavigationStyle::NNavigationStyle(QStyle* style) : QProxyStyle(style) {
    _pRotate     = 0;
    _pItemHeight = 40;
    _selectionIndicator = new NSelectionIndicatorSession([this] {
        if (_pNavigationView) _pNavigationView->viewport()->update();
    }, this, NSelectionIndicatorSession::Style::Navigation);

    _expandAnimation = new QPropertyAnimation(this, "pRotate", this);
    _expandAnimation->setEasingCurve(QEasingCurve::InOutSine);
    connect(_expandAnimation, &QPropertyAnimation::valueChanged, this, [this] {
        if (_pNavigationView && _expandAnimationTargetNode)
            _pNavigationView->viewport()->update(_pNavigationView->visualRect(_expandAnimationTargetNode->getModelIndex()));
    });
    connect(_expandAnimation, &QPropertyAnimation::finished, this, [this] {
        const auto node = _expandAnimationTargetNode;
        _expandAnimationTargetNode.clear();
        if (_pNavigationView && node)
            _pNavigationView->viewport()->update(_pNavigationView->visualRect(node->getModelIndex()));
    });

    _themeMode = nTheme->themeMode();
    connect(nTheme, &NTheme::themeModeChanged, this, [=](NThemeType::ThemeMode themeMode) { _themeMode = themeMode; });
}

NNavigationStyle::~NNavigationStyle() {}

int NNavigationStyle::styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                               QStyleHintReturn* result) const {
    // The router owns selection. Arrow keys still move focus in the NoSelection tree.
    if (hint == SH_ItemView_MovementWithoutUpdatingSelection && widget == _pNavigationView)
        return 1;
    return QProxyStyle::styleHint(hint, option, widget, result);
}

void NNavigationStyle::drawPrimitive(PrimitiveElement    element,
                                     const QStyleOption* option,
                                     QPainter*           painter,
                                     const QWidget*      widget) const {
    switch (element) {
        case QStyle::PE_PanelItemViewItem: {
            if (const QStyleOptionViewItem* vopt = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
                auto* node = static_cast<NNavigationNode*>(vopt->index.internalPointer());
                if (node && node->isDecorative()) return;
                painter->save();
                QModelIndex index = vopt->index;
                painter->setRenderHint(QPainter::Antialiasing);
                QRect itemRect = vopt->rect;
                itemRect.setTop(itemRect.top() + 2);
                itemRect.setBottom(itemRect.bottom() - 2);
                QPainterPath path;
                path.addRoundedRect(itemRect, 8, 8);
 QColor background;
                if (vopt->state & QStyle::State_Selected) {
                    if (index == _pPressIndex) {
                        background = NThemeColor(NFluentColorKey::SubtleFillColorSecondary, _themeMode);
                    } else if (vopt->state & QStyle::State_MouseOver) {
                        background = NThemeColor(NFluentColorKey::SubtleFillColorTertiary, _themeMode);
                    } else {
                        background = NThemeColor(NFluentColorKey::SubtleFillColorSecondary, _themeMode);
                    }
                } else {
                    if (index == _pPressIndex) {
                        background = NThemeColor(NFluentColorKey::SubtleFillColorTertiary, _themeMode);
                    } else if (vopt->state & QStyle::State_MouseOver) {
                        background = NThemeColor(NFluentColorKey::SubtleFillColorSecondary, _themeMode);
                    } else {
                        background = NThemeColor(NFluentColorKey::SubtleFillColorTransparent, _themeMode);
                    }
                }

                if (background.alpha() > 0) {
                    painter->fillPath(path, background);
                }
                painter->restore();
            }
            return;
        }
        case QStyle::PE_PanelItemViewRow: {
            return;
        }
        case QStyle::PE_IndicatorBranch: {
            return;
        }
        default: {
            break;
        }
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void NNavigationStyle::drawControl(ControlElement      element,
                                   const QStyleOption* option,
                                   QPainter*           painter,
                                   const QWidget*      widget) const {
    switch (element) {
        case QStyle::CE_ShapedFrame: {
            return;
        }
        case QStyle::CE_ItemViewItem: {
            if (const QStyleOptionViewItem* vopt = qstyleoption_cast<const QStyleOptionViewItem*>(option)) {
                auto* node = static_cast<NNavigationNode*>(vopt->index.internalPointer());
                if (node && node->isDecorative()) {
                    painter->save();
                    painter->setClipRect(vopt->rect, Qt::IntersectClip);
                    if (node->getNodeType() == NNavigationType::SeparatorNode) {
                        painter->setPen(QPen(NThemeColor(NFluentColorKey::DividerStrokeColorDefault, _themeMode), 1));
                        const int inset = qRound(8 + 4 * _paneExpansionProgress);
                        painter->drawLine(vopt->rect.left() + inset, vopt->rect.center().y(),
                                          vopt->rect.right() - inset, vopt->rect.center().y());
                    } else {
                        auto font = painter->font();
                        font.setWeight(QFont::DemiBold);
                        painter->setFont(font);
                        painter->setPen(NThemeColor(node->isEffectivelyEnabled() ? NFluentColorKey::TextFillColorSecondary
                                                                                : NFluentColorKey::TextFillColorDisabled, _themeMode));
                        const QRect textRect = vopt->rect.adjusted(12, 6, -12, 0);
                        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                                          painter->fontMetrics().elidedText(node->getNodeTitle(), Qt::ElideRight, textRect.width()));
                    }
                    painter->restore();
                    return;
                }
                this->drawPrimitive(QStyle::PE_PanelItemViewItem, option, painter, widget);
                QRect itemRect = option->rect;
                painter->save();
                painter->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform |
                                        QPainter::TextAntialiasing);
                QColor accentColor =
                    nTheme->isDarkMode() ? nTheme->accentColor().dark() : nTheme->accentColor().light();
                painter->save();
                painter->setClipRect(itemRect, Qt::IntersectClip);
                NSelectionIndicator::paintMark(painter, _selectionIndicator->currentRect(), accentColor);
                painter->restore();
 QColor textColor;
                if (!(vopt->state & QStyle::State_Enabled)) {
                    textColor = NThemeColor(NFluentColorKey::TextFillColorDisabled, _themeMode);
                } else if (vopt->state & QStyle::State_Selected) {
                    textColor = NThemeColor(NFluentColorKey::TextFillColorSecondary, _themeMode);
                } else {
                    textColor = NThemeColor(NFluentColorKey::TextFillColorPrimary, _themeMode);
                }
 painter->setPen(vopt->index == _pPressIndex ? textColor.darker(120) : textColor);
                NRegularIconType::Icon icon = node->getIcon();
 painter->save();
                NRegularIconType::Icon regularIcon = node->getIcon();
                NFilledIconType::Icon  filledIcon  = node->getFilledIcon();
                const int iconAreaWidth = qRound(_iconAreaWidth * _paneExpansionProgress
                    + _compactIconAreaWidth * (1.0 - _paneExpansionProgress));
                if (regularIcon != NRegularIconType::None) {
                    QIcon iconObj = nIcon->fromRegular(regularIcon);
                    QRect iconRect(
                        itemRect.x() + (iconAreaWidth - 17) / 2, itemRect.y() + (itemRect.height() - 17) / 2, 17, 17);
                    iconObj.paint(painter,
                                  iconRect,
                                  Qt::AlignCenter,
                                  vopt->state & QStyle::State_Enabled ? QIcon::Normal : QIcon::Disabled);
                } else if (filledIcon != NFilledIconType::None) {
                    QIcon iconObj = nIcon->fromFilled(filledIcon);
                    QRect iconRect(
                        itemRect.x() + (iconAreaWidth - 17) / 2, itemRect.y() + (itemRect.height() - 17) / 2, 17, 17);
                    iconObj.paint(painter,
                                  iconRect,
                                  Qt::AlignCenter,
                                  vopt->state & QStyle::State_Enabled ? QIcon::Normal : QIcon::Disabled);
                }
                painter->restore();

                int viewWidth = widget->width();
                painter->save();
                painter->setOpacity(painter->opacity() * _paneExpansionProgress);
                painter->setPen(vopt->index == _pPressIndex ? textColor.darker(120) : textColor);
                QRect textRect;
                if (icon != NRegularIconType::None || filledIcon != NFilledIconType::None) {
                    textRect = QRect(itemRect.x() + iconAreaWidth,
                                     itemRect.y(),
                                     qMax(0, itemRect.width() - _textRightSpacing - _indicatorIconAreaWidth - iconAreaWidth),
                                     itemRect.height());
                } else {
                    textRect = QRect(itemRect.x() + _leftPadding,
                                     itemRect.y(),
                                     itemRect.width() - _textRightSpacing - _indicatorIconAreaWidth - _leftPadding,
                                     itemRect.height());
                }
                QString text =
                    painter->fontMetrics().elidedText(node->getNodeTitle(), Qt::ElideRight, textRect.width());
                painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text);

                if (viewWidth > 80 && _paneExpansionProgress > 0) {
                    if (node->getIsExpanderNode()) {
                        if (node->getIsHasChild()) {
                            QRect expandIconRect(
                                itemRect.right() - _indicatorIconAreaWidth, itemRect.y(), 17, itemRect.height());

                            painter->save();
                            QIcon downIcon = nIcon->fromRegular(NRegularIconType::ChevronDown24Regular);
                            QRect downRect = expandIconRect;
                            painter->translate(expandIconRect.x() + (qreal) expandIconRect.width() / 2,
                                               expandIconRect.y() + (qreal) expandIconRect.height() / 2);
                            if (node == _expandAnimationTargetNode) {
                                painter->rotate(_pRotate);
                            } else {
                                if (node->getIsExpanded()) {
painter->rotate(-180);
                                } else {
                                    painter->rotate(0);
                                }
                            }
                            painter->translate(-expandIconRect.x() - (qreal) expandIconRect.width() / 2,
                                               -expandIconRect.y() - (qreal) expandIconRect.height() / 2);
                            downIcon.paint(painter,
                                           downRect,
                                           Qt::AlignCenter,
                                           vopt->state & QStyle::State_Enabled ? QIcon::Normal : QIcon::Disabled);
                            painter->restore();
                        }
                        if (node->getIsChildHasKeyPoints()) {
                            painter->save();
                            painter->setPen(Qt::NoPen);
                            painter->setBrush(accentColor);
                            painter->drawEllipse(QPoint(itemRect.right() - 17, itemRect.y() + 12), 3, 3);
                            painter->restore();
                        }
                    } else {
                        int keyPoints = node->getKeyPoints();
                        if (keyPoints) {
                            painter->save();
                            painter->setPen(Qt::NoPen);
                            painter->setBrush(Qt::white);
                            painter->drawEllipse(
                                QPoint(itemRect.right() - 26, itemRect.y() + itemRect.height() / 2), 10, 10);
                            painter->setBrush(NThemeColor(NFluentColorKey::SystemFillColorCritical, _themeMode));
                            painter->drawEllipse(
                                QPoint(itemRect.right() - 26, itemRect.y() + itemRect.height() / 2), 9, 9);
                            painter->setPen(QPen(Qt::white, 2));
                            QFont font = painter->font();
                            font.setBold(true);
                            if (keyPoints > 99) {
                                keyPoints = 99;
                            }
                            if (keyPoints > 9) {
                                font.setPixelSize(11);
                            } else {
                                font.setPixelSize(12);
                            }
                            painter->setFont(font);
                            painter->drawText(keyPoints > 9 ? itemRect.right() - 33 : itemRect.right() - 30,
                                              itemRect.y() + itemRect.height() / 2 + 4,
                                              QString::number(keyPoints));
                            painter->restore();
                        }
                    }
                }

                painter->restore();
                if ((vopt->state & QStyle::State_HasFocus) && (vopt->state & QStyle::State_KeyboardFocusChange)
                    && (vopt->state & QStyle::State_Enabled))
                    NA11y::paintFocusVisual(painter, itemRect, 5);
                QPen borderPen(NThemeColor(NFluentColorKey::SubtleFillColorTransparent, _themeMode));
                painter->setPen(borderPen);

                painter->restore();
            }
            return;
        }
        default: {
            break;
        }
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

QSize NNavigationStyle::sizeFromContents(ContentsType        type,
                                         const QStyleOption* option,
                                         const QSize&        size,
                                         const QWidget*      widget) const {
    switch (type) {
        case QStyle::CT_ItemViewItem: {
            QSize itemSize = QProxyStyle::sizeFromContents(type, option, size, widget);
            auto* vopt = qstyleoption_cast<const QStyleOptionViewItem*>(option);
            auto* node = vopt && vopt->index.isValid() ? static_cast<NNavigationNode*>(vopt->index.internalPointer()) : nullptr;
            itemSize.setHeight(node && node->isDecorative()
                ? (node->getNodeType() == NNavigationType::SeparatorNode ? 12 : 32) : _pItemHeight);
            return itemSize;
        }
        default: {
            break;
        }
    }
    return QProxyStyle::sizeFromContents(type, option, size, widget);
}

void NNavigationStyle::setAnimationEnabled(bool enabled) {
    _animationEnabled = enabled;
    const bool animate = NNavigationAnimation::isEnabled(_pNavigationView, enabled);
    _selectionIndicator->setAnimationEnabled(animate);
    if (!animate) {
        _expandAnimation->stop();
        _expandAnimationTargetNode.clear();
        if (_pNavigationView) _pNavigationView->viewport()->update();
    }
}

void NNavigationStyle::navigationNodeStateChange(QVariantMap data) {
    const bool animate = NNavigationAnimation::isEnabled(_pNavigationView, _animationEnabled);
    _selectionIndicator->setAnimationEnabled(animate);
    if (data.contains("Expand") || data.contains("Collapse")) {
        const bool expanding = data.contains("Expand");
        auto* node = data.value(expanding ? "Expand" : "Collapse").value<NNavigationNode*>();
        if (!node) return;
        const qreal start = _expandAnimationTargetNode == node ? _pRotate : (expanding ? 0.0 : -180.0);
        const qreal end = expanding ? -180.0 : 0.0;
        // 子项的滑动与裁剪由导航树管理，快照不能再叠加透明遮蔽。
        // 反向操作从当前角度接续，旧动画不能在完成时清掉新目标。
        _expandAnimation->stop();
        if (!animate) {
            _expandAnimationTargetNode.clear();
            if (_pNavigationView) _pNavigationView->viewport()->update();
            return;
        }
        _expandAnimationTargetNode = node;
        _expandAnimation->setStartValue(start);
        _expandAnimation->setEndValue(end);
        _expandAnimation->setDuration(qMax(1, qRound(300 * qAbs(end - start) / 180)));
        _expandAnimation->start();
    } else if (data.contains("SelectMarkChanged")) {
        auto rectFor = [this](QPointer<NNavigationNode> node) {
            return [this, node]() -> QRectF {
                if (!_pNavigationView || !node || !node->getModelIndex().isValid()
                    || !node->getIsVisible() || !node->isEffectivelyVisible()) return {};
                return _pNavigationView->visualRect(node->getModelIndex());
            };
        };
        auto* selected = data.value("SelectedNode").value<NNavigationNode*>();
        if (selected)
            _selectionIndicator->transition(rectFor(data.value("LastSelectedNode").value<NNavigationNode*>()),
                                            rectFor(selected));
        else
            _selectionIndicator->clear();
    }
}
