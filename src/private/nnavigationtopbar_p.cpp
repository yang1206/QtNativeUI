#include "nnavigationtopbar_p.h"
#include "nnavigationmodel_p.h"
#include "nnavigationfootermodel_p.h"
#include "nnavigationnode_p.h"
#include "nselectionindicator_p.h"
#include "nnavigationanimation_p.h"
#include "QtNativeUI/NTheme.h"

#include <QAbstractButton>
#include <QAccessibleWidget>
#include <QMenu>
#include "naccessible_p.h"
#include "nlogicalitemaccessible_p.h"
#include "nnavigationaccessible_p.h"

namespace { void installTopItemAccessibility(); }
#include <QFocusEvent>
#include <QHideEvent>
#include <QShowEvent>
#include <QApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSet>
#include <QTimer>

class NNavigationTopIndicator : public QWidget {
  public:
    QRectF mark;
    explicit NNavigationTopIndicator(QWidget* parent) : QWidget(parent) {
        setObjectName("topNavigationIndicator");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }
    void setMark(const QRectF& rect) {
        const QRect dirty = mark.united(rect).adjusted(-2, -2, 2, 2).toAlignedRect();
        mark = rect;
        update(dirty);
    }
  protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        NSelectionIndicator::paintMark(&p, mark,
            nTheme->isDarkMode() ? nTheme->accentColor().dark() : nTheme->accentColor().light());
    }
};

class NNavigationTopItem : public QAbstractButton {
    Q_OBJECT
    bool _keyboardFocus{false};
  public:
    QPointer<NNavigationNode> node;
    explicit NNavigationTopItem(QWidget* parent) : QAbstractButton(parent) {
        installTopItemAccessibility();
        setFocusPolicy(Qt::StrongFocus);
        setCheckable(true);
        setAttribute(Qt::WA_Hover);
        connect(this, &QAbstractButton::toggled, this, [this] {
            QAccessible::State changed;
            changed.selected = true;
            NA11y::notifyAccessibleStateChange(this, changed);
            NA11y::notifyAccessibleEvent(this, QAccessible::Selection);
        });
    }
    QSize sizeHint() const override {
        if (!node) return QSize(40, 40);
        if (node->getNodeType() == NNavigationType::SeparatorNode) return QSize(16, 40);
        int width = fontMetrics().horizontalAdvance(text()) + 24;
        if (node->getIcon() != NRegularIconType::None || node->getFilledIcon() != NFilledIconType::None) width += 25;
        if (node->getIsExpanderNode() && node->getIsHasChild()) width += 20;
        if (node->getKeyPoints() > 0) width += 26;
        return QSize(qBound(48, width, 220), 40);
    }
  protected:
    void nextCheckState() override {} // Selection follows the router, including rejected requests.
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const auto theme = nTheme->themeMode();
        if (node && node->getNodeType() == NNavigationType::SeparatorNode) {
            p.setPen(NThemeColor(NFluentColorKey::DividerStrokeColorDefault, theme));
            p.drawLine(width() / 2, 10, width() / 2, height() - 10);
            return;
        }
        const bool decorative = node && node->isDecorative();
        if (isEnabled() && !decorative && (underMouse() || isDown() || isChecked())) {
            p.setPen(Qt::NoPen);
            p.setBrush(NThemeColor(isDown() ? NFluentColorKey::SubtleFillColorSecondary
                                          : NFluentColorKey::SubtleFillColorTertiary, theme));
            p.drawRoundedRect(rect().adjusted(1, 2, -1, -2), 5, 5);
        }
        const QColor textColor = NThemeColor(!isEnabled() && !decorative ? NFluentColorKey::TextFillColorDisabled
            : (decorative ? NFluentColorKey::TextFillColorSecondary : NFluentColorKey::TextFillColorPrimary), theme);
        int left = 12, right = width() - 12;
        if (!node) {
            nIcon->fromRegular(NRegularIconType::MoreHorizontal16Regular, 17, textColor)
                .paint(&p, QRect((width() - 17) / 2, (height() - 17) / 2, 17, 17));
        } else {
            QIcon icon;
            if (node->getIcon() != NRegularIconType::None) icon = nIcon->fromRegular(node->getIcon(), 17, textColor);
            else if (node->getFilledIcon() != NFilledIconType::None) icon = nIcon->fromFilled(node->getFilledIcon(), 17, textColor);
            if (!icon.isNull()) { icon.paint(&p, QRect(left, 11, 17, 17)); left += 25; }
            if (node->getIsExpanderNode() && node->getIsHasChild()) {
                nIcon->fromRegular(NRegularIconType::ChevronDown16Regular, 12, textColor)
                    .paint(&p, QRect(right - 12, 14, 12, 12));
                right -= 20;
            }
            if (node->getKeyPoints() > 0) {
                const QRect badge(right - 20, 10, 20, 20);
                p.setPen(Qt::NoPen);
                p.setBrush(NThemeColor(NFluentColorKey::SystemFillColorCritical, theme));
                p.drawEllipse(badge);
                p.setPen(Qt::white);
                auto font = p.font(); font.setPixelSize(11); font.setBold(true); p.setFont(font);
                p.drawText(badge, Qt::AlignCenter, QString::number(qMin(99, node->getKeyPoints())));
                p.setFont(this->font());
                right -= 26;
            }
            p.setPen(textColor);
            p.drawText(QRect(left, 0, qMax(0, right - left), height()), Qt::AlignVCenter | Qt::AlignLeft,
                       p.fontMetrics().elidedText(text(), Qt::ElideRight, qMax(0, right - left)));
        }
        if (hasFocus() && _keyboardFocus) {
            NA11y::paintFocusVisual(&p, rect().adjusted(1, 2, -1, -2), 5);
        }
    }
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter
            || (e->key() == Qt::Key_Down && (!node || node->getIsExpanderNode()))) {
            click(); e->accept(); return;
        }
        QAbstractButton::keyPressEvent(e);
    }
    void enterEvent(QEnterEvent* e) override { QAbstractButton::enterEvent(e); update(); }
    void leaveEvent(QEvent* e) override { QAbstractButton::leaveEvent(e); update(); }
    void focusInEvent(QFocusEvent* e) override {
        _keyboardFocus = e->reason() == Qt::TabFocusReason || e->reason() == Qt::BacktabFocusReason
            || e->reason() == Qt::ShortcutFocusReason;
        QAbstractButton::focusInEvent(e); update();
    }
};

namespace {
#if QT_CONFIG(accessibility)
class TopItemAccessible : public QAccessibleWidget {
  public:
    explicit TopItemAccessible(NNavigationTopItem* item) : QAccessibleWidget(item, QAccessible::ListItem) {}
    NNavigationTopItem* item() const { return static_cast<NNavigationTopItem*>(widget()); }
    QMenu* openMenu() const {
        const auto node = item()->node;
        return navigationMenuFor(item(), node ? node->getNodeKey() : QString(), !node);
    }
    bool hasMenu() const {
        const auto node = item()->node;
        return !node || (node->getIsExpanderNode() && node->hasMenuChild());
    }
    QAccessible::Role role() const override {
        const auto node = item()->node;
        if (node && node->getNodeType() == NNavigationType::HeaderNode) return QAccessible::Heading;
        if (node && node->getNodeType() == NNavigationType::SeparatorNode) return QAccessible::Separator;
        if (hasMenu()) return QAccessible::ButtonMenu;
        return node && node->hasPage() ? QAccessible::ListItem : QAccessible::Button;
    }
    QAccessible::State state() const override {
        auto result = QAccessibleWidget::state();
        const auto node = item()->node;
        const bool decorative = node && node->isDecorative();
        result.checkable = result.checked = false;
        result.focusable = !decorative && item()->isEnabled();
        result.selectable = !decorative && (hasMenu() || (node && node->hasPage()));
        result.selected = !decorative && item()->isChecked();
        result.hasPopup = result.expandable = !decorative && hasMenu();
        result.expanded = result.expandable && openMenu();
        result.collapsed = result.expandable && !result.expanded;
        result.readOnly = decorative;
        if (decorative) result.disabled = false;
        return result;
    }
    QStringList actionNames() const override {
        if (!widget() || !item()->isEnabled() || !item()->isVisible()) return {};
        QStringList result{pressAction(), setFocusAction()};
        if (hasMenu()) result << showMenuAction();
        return result;
    }
    void doAction(const QString& action) override {
        if (!actionNames().contains(action)) return;
        if (action == setFocusAction()) item()->setFocus(Qt::TabFocusReason);
        else if (action == showMenuAction() && openMenu()) openMenu()->close();
        else item()->click();
    }
};
#endif
void installTopItemAccessibility() {
#if QT_CONFIG(accessibility)
    static const bool installed = [] {
        QAccessible::installFactory([](const QString& name, QObject* object) -> QAccessibleInterface* {
            return name == QLatin1String("NNavigationTopItem")
                ? new TopItemAccessible(qobject_cast<NNavigationTopItem*>(object)) : nullptr;
        });
        return true;
    }();
    Q_UNUSED(installed);
#endif
}
}

NNavigationTopBar::NNavigationTopBar(NNavigationModel* model, NNavigationFooterModel* footer, QWidget* parent)
    : QWidget(parent), _model(model), _footer(footer), _more(new NNavigationTopItem(this)),
      _indicator(new NNavigationTopIndicator(this)) {
    setObjectName("navigationTopItems");
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(40);
    _selectionIndicator = new NSelectionIndicatorSession([this] {
        _indicator->setMark(_selectionIndicator->currentRect());
    }, this, NSelectionIndicatorSession::Style::Navigation, Qt::Horizontal);
    _more->setObjectName("topNavigationOverflow");
    _more->setAccessibleName(tr("More navigation items"));
    _more->setToolTip(tr("More"));
    _more->installEventFilter(this);
    connect(_more, &QAbstractButton::clicked, this, [this] {
        emit overflowRequested(_overflowKeys, _more->mapToGlobal(QPoint(0, _more->height())));
    });
    for (auto* source : QList<QAbstractItemModel*>{_model, _footer}) {
        connect(source, &QAbstractItemModel::rowsInserted, this, &NNavigationTopBar::scheduleRefresh);
        connect(source, &QAbstractItemModel::rowsRemoved, this, &NNavigationTopBar::scheduleRefresh);
        connect(source, &QAbstractItemModel::rowsMoved, this, &NNavigationTopBar::scheduleRefresh);
        connect(source, &QAbstractItemModel::dataChanged, this, &NNavigationTopBar::scheduleRefresh);
    }
    connect(nTheme, &NTheme::themeModeChanged, this, [this] {
        for (auto* item : _items) item->update();
        _more->update();
        _indicator->update();
    });
}

QList<QAbstractButton*> NNavigationTopBar::accessibleItems() const {
    QList<QAbstractButton*> result;
    for (auto* item : _mainItems) if (!item->isHidden()) result.append(item);
    if (!_more->isHidden()) result.append(_more);
    for (auto* item : _footerItems) if (!item->isHidden()) result.append(item);
    return result;
}

void NNavigationTopBar::notifyMenuStateChange(const QString& key, bool overflow) {
    auto* item = overflow ? _more : _items.value(key);
    QAccessible::State changed;
    changed.expanded = changed.collapsed = true;
    NA11y::notifyAccessibleStateChange(item, changed);
}

void NNavigationTopBar::setAnimationEnabled(bool enabled) {
    _animationEnabled = enabled;
    _selectionIndicator->setAnimationEnabled(NNavigationAnimation::isEnabled(this, enabled));
}

void NNavigationTopBar::setActive(bool active) {
    _active = active;
    if (!active) {
        _selectionIndicator->clear();
        _indicator->hide();
        _indicator->mark = {};
        _indicatorTarget.clear();
        _indicatorEnd = {};
    }
}

void NNavigationTopBar::scheduleRefresh() {
    if (!_active || _refreshPending) return;
    _refreshPending = true;
    QTimer::singleShot(0, this, [this] { _refreshPending = false; refresh(); });
}

void NNavigationTopBar::refresh() {
    if (!_active) return;
    QSet<QString> alive;
    alive.reserve(_model->rowCount() + _footer->getFooterNodeCount());
    _mainItems.clear(); _footerItems.clear();
    auto append = [&](NNavigationNode* node, QList<NNavigationTopItem*>& list) {
        const QString key = node->getNodeKey();
        alive.insert(key);
        auto* item = _items.value(key);
        if (!item) {
            item = new NNavigationTopItem(this);
            item->node = node;
            item->setObjectName("topNavigationItem_" + key);
            item->installEventFilter(this);
            _items.insert(key, item);
            connect(item, &QAbstractButton::clicked, this, [this, key] {
                auto* item = _items.value(key);
                if (!item || !item->node) return;
                emit itemTriggered(key, item->node->getIsExpanderNode() && item->node->getIsHasChild());
            });
        }
        item->setText(node->getNodeTitle());
        item->setAccessibleName(node->getNodeTitle());
        item->setToolTip(node->getNodeTitle());
        const bool hasTarget = !node->getIsExpanderNode() || node->hasPage() || node->hasMenuChild();
        item->setEnabled(!node->isDecorative() && hasTarget && node->isEffectivelyEnabled());
        item->setFocusPolicy(node->isDecorative() ? Qt::NoFocus : Qt::StrongFocus);
        item->update();
        if (node->isEffectivelyVisible()) list.append(item);
        else item->hide();
    };
    for (int row = 0; row < _model->rowCount(); ++row)
        append(static_cast<NNavigationNode*>(_model->index(row, 0).internalPointer()), _mainItems);
    for (int row = 0; row < _footer->getFooterNodeCount(); ++row)
        append(_footer->index(row, 0).data(Qt::UserRole).value<NNavigationNode*>(), _footerItems);
    for (const auto& key : _items.keys()) {
        if (!alive.contains(key)) { auto* item = _items.take(key); item->hide(); item->deleteLater(); }
    }
    const bool settle = _settleIndicator;
    _settleIndicator = false;
    layoutItems(settle);
}

void NNavigationTopBar::setSelectedKey(const QString& key) {
    _selectedKey = key;
    updateSelection(true);
}

void NNavigationTopBar::updateSelection(bool animate, bool settleIndicator) {
    _selectionIndicator->setAnimationEnabled(NNavigationAnimation::isEnabled(this, _animationEnabled));
    auto* node = _model->getNavigationNode(_selectedKey);
    const QString marker = node ? node->getOriginalNode()->getNodeKey() : _selectedKey;
    for (auto* item : _items) item->setChecked(item->node && item->node->getNodeKey() == marker);
    _more->setChecked(_overflowKeys.contains(marker));
    auto* target = _items.value(marker);
    if (_more->isChecked()) target = _more;
    if (!_active || !target || target->isHidden()) {
        _selectionIndicator->clear();
        _indicator->hide();
        _indicator->mark = {};
        _indicatorTarget.clear();
        _indicatorEnd = {};
        return;
    }
    const QRectF targetRect = target->geometry();
    _indicator->setGeometry(rect());
    _indicator->raise();
    if (!settleIndicator && target == _indicatorTarget && targetRect == _indicatorEnd) return;
    const bool move = animate && isVisible() && _indicator->isVisible() && !_indicator->mark.isEmpty();
    const auto previous = _indicatorTarget;
    _indicatorTarget = target;
    _indicatorEnd = targetRect;
    _indicator->show();
    auto rectFor = [](QPointer<NNavigationTopItem> item) {
        return [item]() -> QRectF {
            return item && !item->isHidden() ? QRectF(item->geometry()) : QRectF();
        };
    };
    if (move)
        _selectionIndicator->transition(rectFor(previous), rectFor(target));
    else
        _selectionIndicator->showAt(rectFor(target));
}

void NNavigationTopBar::layoutItems(bool settleIndicator) {
    QPointer<QWidget> focused = QApplication::focusWidget();
    const bool ownsFocus = focused && focused->parentWidget() == this;
    int footerWidth = 0;
    for (auto* item : _footerItems) footerWidth += item->sizeHint().width();
    auto fits = [&](int available, QList<NNavigationTopItem*>& main, QList<NNavigationTopItem*>& footer) {
        const int reservedFooter = qMin(footerWidth, available / 3);
        int remaining = qMax(0, available - reservedFooter);
        for (auto* item : _mainItems) {
            if (item->sizeHint().width() > remaining) break;
            main.append(item); remaining -= item->sizeHint().width();
        }
        remaining += reservedFooter;
        for (auto* item : _footerItems) {
            if (item->sizeHint().width() > remaining) break;
            footer.append(item); remaining -= item->sizeHint().width();
        }
    };
    QList<NNavigationTopItem*> main, footer;
    fits(width(), main, footer);
    const bool overflow = main.size() != _mainItems.size() || footer.size() != _footerItems.size();
    if (overflow) { main.clear(); footer.clear(); fits(qMax(0, width() - 40), main, footer); }
    _overflowKeys.clear(); _focusItems.clear();
    for (auto* item : _mainItems + _footerItems) {
        const bool visible = main.contains(item) || footer.contains(item);
        item->setVisible(visible);
        if (!visible) _overflowKeys.append(item->node->getNodeKey());
    }
    int x = 0;
    for (auto* item : main) {
        item->setGeometry(x, 0, item->sizeHint().width(), 40); x += item->width();
        if (item->isEnabled()) _focusItems.append(item);
    }
    _more->setVisible(overflow);
    if (overflow) {
        _more->setGeometry(x, 0, qMin(40, width()), 40);
        _focusItems.append(_more);
    }
    int end = width();
    for (auto* item : footer) end -= item->sizeHint().width();
    for (auto* item : footer) {
        item->setGeometry(end, 0, item->sizeHint().width(), 40); end += item->width();
        if (item->isEnabled()) _focusItems.append(item);
    }
    for (int i = 1; i < _focusItems.size(); ++i) QWidget::setTabOrder(_focusItems.at(i - 1), _focusItems.at(i));
    updateSelection(false, settleIndicator);
    if (ownsFocus && focused && focused->isHidden() && !_focusItems.isEmpty()) {
        (overflow ? _more : _focusItems.first())->setFocus(Qt::TabFocusReason);
    }
    NA11y::detail::notifyLogicalItemAccessibilityStructure(this);
}

QPoint NNavigationTopBar::menuAnchor(const QString& key) const {
    auto* item = _items.value(key);
    if (!item || item->isHidden()) item = _more;
    return item->mapToGlobal(QPoint(0, item->height()));
}

void NNavigationTopBar::resizeEvent(QResizeEvent* event) { QWidget::resizeEvent(event); layoutItems(true); }

void NNavigationTopBar::hideEvent(QHideEvent* event) {
    _selectionIndicator->clear();
    _indicatorTarget.clear();
    _indicatorEnd = {};
    _indicator->mark = {};
    _indicator->hide();
    QWidget::hideEvent(event);
}

void NNavigationTopBar::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    layoutItems(true);
}

void NNavigationTopBar::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange) {
        setAnimationEnabled(_animationEnabled);
        _settleIndicator = true;
        scheduleRefresh();
    }
}

bool NNavigationTopBar::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        int index = _focusItems.indexOf(static_cast<NNavigationTopItem*>(watched));
        if (index >= 0 && (key->key() == Qt::Key_Right || key->key() == Qt::Key_Left
            || key->key() == Qt::Key_Home || key->key() == Qt::Key_End)) {
            if (key->key() == Qt::Key_Home) index = 0;
            else if (key->key() == Qt::Key_End) index = _focusItems.size() - 1;
            else index = (index + (key->key() == Qt::Key_Right ? 1 : _focusItems.size() - 1)) % _focusItems.size();
            _focusItems.at(index)->setFocus(Qt::TabFocusReason);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

#include "nnavigationtopbar_p.moc"
