#include "nnavigationbar_p.h"

#include <QLayout>
#include <QBoxLayout>
#include <QHBoxLayout>
#include <QPropertyAnimation>
#include "nnavigationanimation_p.h"

#include <QMenu>
#include <QStyle>
#include <QTimer>
#include <QKeyEvent>
#include <functional>

#include "../../include/QtNativeUI/NNavigationRouter.h"
#include "QtNativeUI/NAutoSuggestBox.h"
#include "QtNativeUI/NLineEdit.h"
#include "QtNativeUI/NMenu.h"
#include "QtNativeUI/NNavigationBar.h"
#include "QtNativeUI/NNavigationView.h"
#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NToolButton.h"
#include "nnavigationfooterdelegate_p.h"
#include "nnavigationfootermodel_p.h"
#include "nnavigationmodel_p.h"
#include "nnavigationnode_p.h"
#include "nnavigationtreeview_p.h"
#include "nnavigationtopbar_p.h"

namespace {
QIcon nodeIcon(NNavigationNode* node) {
    return node->getIcon() != NRegularIconType::None
        ? nIcon->fromRegular(node->getIcon()) : nIcon->fromFilled(node->getFilledIcon());
}

// Only leaf actions created here can vouch for the icon currently installed.
// The Fluent engine resolves the theme when painting, including for None.
class NavigationAction final : public QAction {
  public:
    NavigationAction(NNavigationNode* node, NMenu* menu)
        : QAction(nodeIcon(node), node->getNodeTitle(), menu),
          _regular(node->getIcon()), _filled(node->getFilledIcon()), _iconKey(icon().cacheKey()) {}

    void syncIcon(NNavigationNode* node, bool reuse) {
        if (reuse && _regular == node->getIcon() && _filled == node->getFilledIcon() && _iconKey == icon().cacheKey())
            return;
        const QIcon next = nodeIcon(node);
        // setIcon notifies synchronously and can reenter the menu update.
        _regular = node->getIcon();
        _filled = node->getFilledIcon();
        _iconKey = next.cacheKey();
        setIcon(next);
    }

  private:
    NRegularIconType::Icon _regular;
    NFilledIconType::Icon _filled;
    qint64 _iconKey;
};

class NavigationMenu : public NMenu {
  public:
    using NMenu::NMenu;
  protected:
    void showEvent(QShowEvent* event) override {
        for (auto* owner = parentWidget(); owner; owner = owner->parentWidget()) {
            if (auto* bar = qobject_cast<NNavigationBar*>(owner)) {
                setDropDownAnimation(NNavigationAnimation::isEnabled(bar, bar->isAnimationEnabled()));
                break;
            }
        }
        NMenu::showEvent(event);
    }
};
}

NNavigationBarPrivate::NNavigationBarPrivate(QObject* parent) : QObject{parent} {
    _pNavigationViewWidth = 295;
    _pPaneAnimatedWidth = 300;
}

NNavigationBarPrivate::~NNavigationBarPrivate() {}

void NNavigationBarPrivate::_updateBackButton() {
    Q_Q(NNavigationBar);
    const auto* view = qobject_cast<NNavigationView*>(q->parentWidget());
    const bool overlay = view && view->isNavigationBarVisible() && view->isPaneOpen()
        && view->effectiveDisplayMode() != NNavigationType::Maximal;
    _backButton->setEnabled(overlay || _router->historyCount() > 0);
}

void NNavigationBarPrivate::_updatePanePresentation() {
    Q_Q(NNavigationBar);
    const qreal progress = _expandedPaneWidth == _compactPaneWidth
        ? (_currentDisplayMode == NNavigationType::Maximal ? 1.0 : 0.0)
        : qBound(0.0, qreal(q->width() - _compactPaneWidth) / (_expandedPaneWidth - _compactPaneWidth), 1.0);
    _navigationView->setPaneExpansionProgress(progress, _compactPaneWidth - 5);
    _footerDelegate->setPaneExpansionProgress(progress, _compactPaneWidth - 5);
    const int buttonOffset = _currentDisplayMode == NNavigationType::Minimal ? 0
        : qRound((_compactPaneWidth - 45) * (1.0 - progress) / 2);
    _navigationButtonLayout->setContentsMargins(buttonOffset, 0, 0, 0);
}

void NNavigationBarPrivate::_setTopMode(bool top) {
    Q_Q(NNavigationBar);
    _topBar->setActive(top);
    if (_compactMenu) _compactMenu->close();
    if (_widthAnimation) _widthAnimation->stop();
    if (_viewWidthAnimation) _viewWidthAnimation->stop();
    if (top) {
        _leftPaneHeight = q->height();
        _leftPane->hide();
        _navigationButtonLayout->removeWidget(_backButton);
        _topLayout->insertWidget(0, _backButton);
        _backButton->setVisible(_backButtonVisible);
        if (_headerWidget) {
            _headerMaximumWidth = _headerWidget->maximumWidth();
            _headerLayout->removeWidget(_headerWidget);
            _topLayout->insertWidget(1, _headerWidget);
            _headerWidget->show();
        }
        _navigationSuggestLayout->removeWidget(_navigationSuggestBox);
        _topLayout->addWidget(_navigationSuggestBox);
        _navigationSuggestBox->setVisible(_pIsSearchVisible);
        q->setMinimumWidth(0);
        q->setMaximumWidth(QWIDGETSIZE_MAX);
        q->setFixedHeight(48);
        _topPane->show();
        _topBar->refresh();
        _updateTopGeometry();
    } else {
        _topPane->hide();
        _topLayout->removeWidget(_backButton);
        _navigationButtonLayout->insertWidget(0, _backButton);
        _backButton->setVisible(_backButtonVisible);
        if (_headerWidget) {
            _topLayout->removeWidget(_headerWidget);
            _headerWidget->setMaximumWidth(_headerMaximumWidth);
            _headerLayout->addWidget(_headerWidget);
        }
        _topLayout->removeWidget(_navigationSuggestBox);
        _navigationSuggestBox->setMinimumWidth(0);
        _navigationSuggestBox->setMaximumWidth(QWIDGETSIZE_MAX);
        _navigationSuggestLayout->addWidget(_navigationSuggestBox);
        q->setMinimumHeight(0);
        q->setMaximumHeight(QWIDGETSIZE_MAX);
        q->resize(q->width(), _leftPaneHeight);
        _leftPane->show();
    }
}

void NNavigationBarPrivate::_updateTopGeometry() {
    Q_Q(NNavigationBar);
    if (_panePosition != NNavigationType::TopPane) return;
    _navigationSuggestBox->setFixedWidth(qBound(100, q->width() / 5, 220));
    if (_headerWidget) _headerWidget->setMaximumWidth(qMin(_headerMaximumWidth, qMax(0, q->width() / 5)));
    _topLayout->activate();
}

void NNavigationBarPrivate::syncSelection(const QString& key) {
    Q_Q(NNavigationBar);
    QPointer<NNavigationBar> self(q);
    const bool changed = _selectedKey != key;
    _selectedKey = key;
    if (auto* node = _navigationModel->getNavigationNode(key)) selectTreeNode(node->getModelIndex());
    else if (auto* node = _footerModel->getNavigationNode(key)) selectFooterNode(node->getModelIndex());
    else if (key.isEmpty()) {
        _navigationModel->setSelectedNode(nullptr);
        _footerModel->setSelectedNode(nullptr);
        _footerDelegate->navigationNodeStateChange({{"SelectMarkChanged", true}});
        _footerView->clearSelection();
        _footerView->setCurrentIndex({});
        _resetNodeSelected();
    }
    if (self) _updateCompactMenu();
    if (self && changed && _selectedKey == key) emit q->selectionChanged(key);
}

NNavigationNode* NNavigationBarPrivate::_findNode(const QString& key) const {
    auto* node = _navigationModel->getNavigationNode(key);
    return node ? node : _footerModel->getNavigationNode(key);
}

void NNavigationBarPrivate::_invokeNode(const QString& key, bool openChildren) {
    Q_Q(NNavigationBar);
    QPointer<NNavigationNode> node = _findNode(key);
    if (!node || node->isDecorative() || !node->isEffectivelyEnabled() || !node->isEffectivelyVisible()) return;
    const auto type = node->getNodeType();
    QPointer<NNavigationBar> self(q);
    emit q->itemInvoked(type, key);
    // 应用可以在触发回调中移除或禁用入口。
    if (!self || !node || !node->isEffectivelyEnabled() || !node->isEffectivelyVisible()) return;
    if (openChildren && node->getIsExpanderNode() && node->getIsHasChild()) {
        _showCompactMenu(node);
        return;
    }
    if (node->getIsExpanderNode() && !node->hasPage()) {
        _expandOrCollpaseExpanderNode(node, !_navigationView->isExpanded(node->getModelIndex()));
        _resetNodeSelected();
    } else if (node->hasPage()) {
        _router->navigateTo(key, _router->currentRouteKey() == key ? _router->currentRouteParams() : QVariantMap());
    }
}

void NNavigationBarPrivate::_syncSuggestion(NNavigationNode* node) {
    if ((node->getIsExpanderNode() && !node->hasPage()) || node->isDecorative()) return;
    const QString key = node->getNodeKey();
    const QString old = _suggestKeyMap.take(key);
    if (node->isEffectivelyVisible() && node->isEffectivelyEnabled() && !node->getNodeTitle().isEmpty()) {
        const QVariantMap data{{"NNodeType", node->getIsFooterNode() ? "Footer" : "Stacked"}, {"NPageKey", key}};
        const auto suggestion = node->getIcon() != NRegularIconType::None
            ? _navigationSuggestBox->addSuggestion(node->getIcon(), node->getNodeTitle(), data)
            : _navigationSuggestBox->addSuggestion(node->getFilledIcon(), node->getNodeTitle(), data);
        _suggestKeyMap.insert(key, suggestion);
    }
    // 先加入新条目，移除旧条目时搜索框会刷新当前查询。
    if (!old.isEmpty()) _navigationSuggestBox->removeSuggestion(old);
}

void NNavigationBarPrivate::_refreshNode(const QString& key) {
    auto* node = _findNode(key);
    if (!node) return;
    QList<NNavigationNode*> subtree{node};
    for (int i = 0; i < subtree.size(); ++i) subtree.append(subtree.at(i)->getChildrenNodes());
    for (auto* child : subtree) {
        if (!child->getIsFooterNode()) _syncNodeVisibility(child);
        _syncSuggestion(child);
    }
    _updateFooterLayout();
    _updateCompactMenu();
    if (_topBar) _topBar->refresh();
    _resetNodeSelected();
}

void NNavigationBarPrivate::_syncNodeVisibility(NNavigationNode* node) {
    const QModelIndex index = node->getModelIndex();
    const bool hidden = node->getIsHidden()
        || (node->getNodeType() == NNavigationType::HeaderNode && _currentDisplayMode != NNavigationType::Maximal);
    if (_navigationView->isRowHidden(index.row(), index.parent()) != hidden)
        _navigationView->setRowHidden(index.row(), index.parent(), hidden);
}

void NNavigationBarPrivate::_updateFooterLayout() {
    int visible = 0;
    for (int row = 0; row < _footerModel->getFooterNodeCount(); ++row) {
        const auto index = _footerModel->index(row, 0);
        auto* node = index.data(Qt::UserRole).value<NNavigationNode*>();
        const bool hidden = node->getIsHidden();
        if (_footerView->isRowHidden(row) != hidden) _footerView->setRowHidden(row, hidden);
        if (!hidden) ++visible;
    }
    _footerView->setFixedHeight(40 * qMin(3, visible));
    _footerView->setVisible(_currentDisplayMode != NNavigationType::Minimal && _panePosition != NNavigationType::TopPane && visible > 0);
    auto* selected = _footerModel->getSelectedNode();
    if (selected && !selected->getIsHidden()) {
        _footerView->selectionModel()->setCurrentIndex(selected->getModelIndex(), QItemSelectionModel::ClearAndSelect);
    } else if (selected || (_footerView->currentIndex().isValid()
               && _footerView->isRowHidden(_footerView->currentIndex().row()))) {
        _footerView->clearSelection();
        _footerView->setCurrentIndex({});
    }
    _footerView->viewport()->update();
}

void NNavigationBarPrivate::_updateCompactMenu() {
    if (!_compactMenu) return;
    std::function<void(QMenu*)> update = [&](QMenu* menu) {
        const auto actions = menu->actions();
        // QMenu also uses ActionChanged to resize a clipped popup and adjust
        // scrolling. Keep that path for scrolled and overflow menus.
        const bool reuse = menu->isVisible() && !menu->activeAction() && !actions.isEmpty()
            && !menu->property("navigationOverflow").toBool() && actions.first()->isVisible()
            && menu->actionGeometry(actions.first()).top() == menu->style()->pixelMetric(QStyle::PM_MenuVMargin, nullptr, menu);
        bool needsResize = reuse && menu->size() != menu->sizeHint();
        for (auto* action : actions) {
            if (action->property("navigationSectionSeparator").toBool()) continue;
            auto* node = _findNode(action->data().toString());
            if (action->property("navigationGroupSeparator").toBool()) {
                action->setVisible(node && node->isEffectivelyVisible() && node->getIsHasChild());
                continue;
            }
            action->setVisible(node && node->isEffectivelyVisible());
            action->setEnabled(node && !node->isDecorative() && node->isEffectivelyEnabled());
            if (node && node->getIsExpanderNode() && !node->hasPage() && !node->hasMenuChild()) action->setEnabled(false);
            if (_panePosition == NNavigationType::TopPane) {
                action->setCheckable(node && node->hasPage() && !action->menu() && !action->isSeparator());
                action->setChecked(node && node->getNodeKey() == _router->currentRouteKey());
            }
            if (node) {
                action->setText(node->getNodeTitle());
                if (auto* leaf = dynamic_cast<NavigationAction*>(action))
                    leaf->syncIcon(node, reuse && !needsResize);
                else
                    action->setIcon(nodeIcon(node));
                needsResize = false;
            }
            if (action->menu()) update(action->menu());
        }
    };
    update(_compactMenu);
    if (_compactMenu->property("navigationOverflow").toBool()) return;
    auto* root = _findNode(_compactMenu->property("navigationNodeKey").toString());
    if (!root || !root->isEffectivelyEnabled() || !root->isEffectivelyVisible()) _compactMenu->close();
}

bool NNavigationBarPrivate::eventFilter(QObject* watched, QEvent* event) {
    if (watched == _footerView && event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter || key->key() == Qt::Key_Space) {
            if (auto* node = _footerView->currentIndex().data(Qt::UserRole).value<NNavigationNode*>())
                _invokeNode(node->getNodeKey());
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

void NNavigationBarPrivate::onNavigationButtonClicked() {
    Q_Q(NNavigationBar);
    if (qobject_cast<NNavigationView*>(q->parentWidget())) {
        emit q->paneToggleRequested();
        return;
    }
    if (_currentDisplayMode != NNavigationType::Maximal) {
        q->setDisplayMode(NNavigationType::Maximal);
    } else {
        q->setDisplayMode(NNavigationType::Compact);
    }
}

void NNavigationBarPrivate::selectTreeNode(const QModelIndex& index) {
    if (!index.isValid() || index.model() != _navigationModel) return;
    auto* node = static_cast<NNavigationNode*>(index.internalPointer());
    if (_navigationModel->getSelectedNode() == node) return;
    node->setKeyPoints(0);
    if (auto* previous = _footerModel->getSelectedNode()) {
        _footerDelegate->navigationNodeStateChange({{"SelectMarkChanged", true},
            {"LastSelectedNode", QVariant::fromValue(previous)}, {"SelectedNode", QVariant::fromValue<NNavigationNode*>(nullptr)}});
        _footerModel->setSelectedNode(nullptr);
        _footerView->clearSelection();
    }
    _navigationModel->setSelectedNode(node);
    if (_panePosition == NNavigationType::LeftPane && _currentDisplayMode == NNavigationType::Maximal) _expandSelectedNodeParent();
    _resetNodeSelected();
}

void NNavigationBarPrivate::selectFooterNode(const QModelIndex& index) {
    if (!index.isValid() || index.model() != _footerModel) return;
    auto* node = index.data(Qt::UserRole).value<NNavigationNode*>();
    if (!node) return;
    if (_footerModel->getSelectedNode() == node) return;
    node->setKeyPoints(0);
    auto* previous = _footerModel->getSelectedNode();
    _navigationModel->setSelectedNode(nullptr);
    _resetNodeSelected();
    _footerModel->setSelectedNode(node);
    _footerView->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
    _footerDelegate->navigationNodeStateChange({{"SelectMarkChanged", true},
        {"LastSelectedNode", QVariant::fromValue(previous)}, {"SelectedNode", QVariant::fromValue(node)}});
    _footerView->viewport()->update();
}

void NNavigationBarPrivate::_resetNodeSelected() {
    if (_topBar) _topBar->setSelectedKey(_router->currentRouteKey());
    auto* selected = _navigationModel->getSelectedNode();
    auto* marker = selected;
    if (marker && (_panePosition == NNavigationType::TopPane || _currentDisplayMode != NNavigationType::Maximal)) marker = marker->getOriginalNode();
    while (marker && (!marker->getIsVisible() || !marker->isEffectivelyVisible())) {
        auto* parent = marker->getParentNode();
        marker = parent && !parent->getIsRootNode() ? parent : nullptr;
    }
    _navigationModel->setSelectedExpandedNode(marker != selected ? marker : nullptr);
    if (marker) {
        _navigationView->selectionModel()->setCurrentIndex(marker->getModelIndex(), QItemSelectionModel::ClearAndSelect);
    } else {
        _navigationView->clearSelection();
        _navigationView->setCurrentIndex({});
    }
    if (_displayedNode != marker) {
        _navigationView->navigationNodeStateChange({{"SelectMarkChanged", true},
            {"LastSelectedNode", QVariant::fromValue(_displayedNode.data())}, {"SelectedNode", QVariant::fromValue(marker)}});
        _displayedNode = marker;
    }
    _navigationView->viewport()->update();
}

void NNavigationBarPrivate::_expandSelectedNodeParent() {
    QList<NNavigationNode*> parents;
    for (auto* parent = _navigationModel->getSelectedNode()->getParentNode();
         parent && !parent->getIsRootNode(); parent = parent->getParentNode()) {
        parents.prepend(parent);
    }
    for (auto* parent : parents) {
        // 已展开的分组只更新选中项，不能重播展开动画。
        _expandOrCollpaseExpanderNode(parent, true);
    }
}

void NNavigationBarPrivate::_expandOrCollpaseExpanderNode(NNavigationNode* node, bool isExpand) {
    if (_panePosition == NNavigationType::TopPane || _currentDisplayMode == NNavigationType::Compact) {
        if (!isExpand) return;
        if (!node->hasPage() && !node->hasMenuChild())
            return;
        _showCompactMenu(node);
    } else {
        QModelIndex index      = node->getModelIndex();
        bool        isExpanded = _navigationView->isExpanded(index);
        if (node->getIsHasChild() && isExpand != isExpanded) {
            QVariantMap data;
            if (isExpanded) {
                data.insert("Collapse", QVariant::fromValue(node));
                node->setIsExpanded(isExpand);
                _navigationView->navigationNodeStateChange(data);
                _navigationView->setNodeExpanded(index, false);
            } else {
                data.insert("Expand", QVariant::fromValue(node));
                node->setIsExpanded(true);
                _navigationView->navigationNodeStateChange(data);
                _navigationView->setNodeExpanded(index, true);
            }
        }
    }
}

void NNavigationBarPrivate::_addStackedPage(QWidget* page, QString pageKey) {
    Q_Q(NNavigationBar);
    QPointer<NNavigationBarPrivate> self(this);
    NNavigationNode* node = _navigationModel->getNavigationNode(pageKey);
    if (node) node->setHasPage(true);
    page->setProperty("NPageKey", pageKey);
    _router->attachPage(pageKey, page);

    if (node) _syncSuggestion(node);
    connect(page, &QObject::destroyed, this, [q, pageKey] { q->removeNavigationNode(pageKey); });
    Q_EMIT q->navigationNodeAdded(node ? node->getNodeType() : NNavigationType::PageNode, pageKey, page);
    if (!self) return;
    if (_router->currentRouteKey().isEmpty()) _router->navigateTo(pageKey);
    if (self) _resetNodeSelected();
}

void NNavigationBarPrivate::_addFooterPage(QWidget* page, QString footerKey) {
    Q_Q(NNavigationBar);
    QPointer<NNavigationBarPrivate> self(this);
    if (page) {
        page->setProperty("NPageKey", footerKey);
        _router->attachPage(footerKey, page);
        connect(page, &QObject::destroyed, this, [q, footerKey] { q->removeNavigationNode(footerKey); });
    }
    NNavigationNode* node = _footerModel->getNavigationNode(footerKey);
    if (node) _syncSuggestion(node);
    _updateFooterLayout();
    Q_EMIT q->navigationNodeAdded(NNavigationType::FooterNode, footerKey, page);
    if (!self) return;
    if (page && _router->currentRouteKey().isEmpty()) _router->navigateTo(footerKey);
}

void NNavigationBarPrivate::_showCompactMenu(NNavigationNode* node) {
    Q_Q(NNavigationBar);
    if (_compactMenu) _compactMenu->close();
    auto* menu = new NavigationMenu(q);
    _compactMenu = menu;
    menu->setProperty("navigationNodeKey", node->getNodeKey());
    const QString key = node->getNodeKey();
    auto notify = [this, key] {
        _topBar->notifyMenuStateChange(key, false);
        emit _navigationView->menuStateChanged(key);
    };
    connect(menu, &QMenu::aboutToShow, this, [this, notify] { QTimer::singleShot(0, this, notify); });
    connect(menu, &QMenu::aboutToHide, this, [this, notify] { QTimer::singleShot(0, this, notify); });
    menu->setAttribute(Qt::WA_DeleteOnClose);
    _appendMenuChildren(menu, node);
    _updateCompactMenu();
    if (_panePosition == NNavigationType::TopPane) {
        menu->popup(_topBar->menuAnchor(node->getOriginalNode()->getNodeKey()));
        return;
    }
    const auto corner = _navigationView->viewport()->mapToGlobal(_navigationView->visualRect(node->getModelIndex()).topRight());
    menu->popup(corner + QPoint(10, 0));
}

void NNavigationBarPrivate::_appendMenuNode(NMenu* menu, NNavigationNode* node) {
    if (node->getIsExpanderNode()) {
        auto* submenu = new NavigationMenu(node->getNodeTitle(), menu);
        menu->addMenu(submenu)->setData(node->getNodeKey());
        _appendMenuChildren(submenu, node);
    } else if (node->getNodeType() == NNavigationType::SeparatorNode) {
        menu->QMenu::addSeparator()->setData(node->getNodeKey());
    } else {
        auto* action = new NavigationAction(node, menu);
        menu->addAction(action);
        const QString key = node->getNodeKey();
        action->setData(key);
        if (node->isDecorative()) {
            auto font = menu->font(); font.setWeight(QFont::DemiBold); action->setFont(font);
            action->setEnabled(false);
        } else {
            Q_Q(NNavigationBar);
            connect(action, &QAction::triggered, q, [this, q, key] {
                QPointer<NNavigationBar> self(q);
                _invokeNode(key);
                if (self) _updateCompactMenu();
            });
        }
    }
}

void NNavigationBarPrivate::_appendMenuChildren(NMenu* menu, NNavigationNode* node) {
    if (node->hasPage()) {
        auto* action = new NavigationAction(node, menu);
        menu->addAction(action);
        const QString key = node->getNodeKey();
        action->setData(key);
        Q_Q(NNavigationBar);
        connect(action, &QAction::triggered, q, [this, q, key] {
            QPointer<NNavigationBar> self(q);
            _invokeNode(key);
            if (self) _updateCompactMenu();
        });
        if (node->getIsHasChild()) {
            auto* separator = menu->QMenu::addSeparator();
            separator->setData(key);
            separator->setProperty("navigationGroupSeparator", true);
        }
    }
    for (auto* child : node->getChildrenNodes()) _appendMenuNode(menu, child);
}

void NNavigationBarPrivate::_showOverflowMenu(const QStringList& keys, const QPoint& anchor) {
    Q_Q(NNavigationBar);
    if (_compactMenu) _compactMenu->close();
    auto* menu = new NavigationMenu(q);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setProperty("navigationOverflow", true);
    auto notify = [this] { _topBar->notifyMenuStateChange({}, true); };
    connect(menu, &QMenu::aboutToShow, this, [this, notify] { QTimer::singleShot(0, this, notify); });
    connect(menu, &QMenu::aboutToHide, this, [this, notify] { QTimer::singleShot(0, this, notify); });
    _compactMenu = menu;
    bool mainSection = false, footerSection = false;
    for (const auto& key : keys) if (auto* node = _findNode(key)) {
        if (node->getIsFooterNode() && mainSection && !footerSection)
            menu->QMenu::addSeparator()->setProperty("navigationSectionSeparator", true);
        if (node->getIsFooterNode()) footerSection = true;
        else mainSection = true;
        _appendMenuNode(menu, node);
    }
    _updateCompactMenu();
    menu->popup(anchor);
}

void NNavigationBarPrivate::_raiseNavigationBar() {
    Q_Q(NNavigationBar);
    q->raise();
}

void NNavigationBarPrivate::_doComponentAnimation(NNavigationType::NavigationDisplayMode mode, bool animate) {
    const auto previous = _currentDisplayMode;
    if (previous == NNavigationType::Maximal && mode != previous) _handleNavigationExpandState(true);
    _currentDisplayMode = mode;
    _navigationButtonLayout->setDirection(mode == NNavigationType::Compact ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    _navigationView->setCompactMode(mode != NNavigationType::Maximal);
    _updateBackButton();
    for (auto* header : _navigationModel->getHeaderNodes()) _syncNodeVisibility(header);
    _navigationSuggestBox->setVisible(mode == NNavigationType::Maximal && _pIsSearchVisible);
    _searchButton->setVisible(mode == NNavigationType::Compact && _pIsSearchVisible);
    _navigationView->setVisible(mode != NNavigationType::Minimal);
    _updateFooterLayout();
    if (_headerWidget) _headerWidget->setVisible(mode == NNavigationType::Maximal);
    if (mode == NNavigationType::Maximal && previous != mode) _handleNavigationExpandState(false);
    _doNavigationBarWidthAnimation(mode, animate);
    _doNavigationViewWidthAnimation(animate);
    _resetNodeSelected();
}

void NNavigationBarPrivate::_handleNavigationExpandState(bool save) {
    if (save) {
        _lastExpandedNodeKeys.clear();
        for (auto* node : _navigationModel->getRootExpandedNodes()) {
            _lastExpandedNodeKeys.append(node->getNodeKey());
            node->setIsExpanded(false);
            _navigationView->collapse(node->getModelIndex());
        }
    } else {
        for (const auto& key : _lastExpandedNodeKeys) {
            if (auto* node = _navigationModel->getNavigationNode(key)) {
                node->setIsExpanded(true);
                _navigationView->expand(node->getModelIndex());
            }
        }
        _lastExpandedNodeKeys.clear();
    }
}

void NNavigationBarPrivate::_showSearchAndFocus() {
    Q_Q(NNavigationBar);
    if (_panePosition == NNavigationType::TopPane) {
        _navigationSuggestBox->setFocus();
        return;
    }

    if (_currentDisplayMode != NNavigationType::Maximal) {
        if (auto* view = qobject_cast<NNavigationView*>(q->parentWidget())) view->setPaneOpen(true);
        else q->setDisplayMode(NNavigationType::Maximal, true);
        QTimer::singleShot(0, this, [this]() {
            if (_navigationSuggestBox) {
                _navigationSuggestBox->setFocus();
            }
        });
    } else {
        if (_navigationSuggestBox) {
            _navigationSuggestBox->setFocus();
        }
    }
}

void NNavigationBarPrivate::_doNavigationBarWidthAnimation(NNavigationType::NavigationDisplayMode mode, bool animate) {
    Q_Q(NNavigationBar);
    animate = animate && NNavigationAnimation::isEnabled(q, _animationEnabled);
    if (_panePosition == NNavigationType::TopPane) return;
    if (!_widthAnimation) {
        _widthAnimation = new QPropertyAnimation(this, "pPaneAnimatedWidth", this);
        _widthAnimation->setEasingCurve(QEasingCurve::OutCubic);
        connect(_widthAnimation, &QPropertyAnimation::valueChanged, this, [this, q](const QVariant& value) {
            q->setFixedWidth(value.toInt());
            _updatePanePresentation();
        });
    }
    _widthAnimation->stop();
    _widthAnimation->setStartValue(q->width());
    _widthAnimation->setEndValue(mode == NNavigationType::Maximal ? _expandedPaneWidth
        : (mode == NNavigationType::Minimal && _backButtonVisible ? qMax(87, _compactPaneWidth) : _compactPaneWidth));
    _widthAnimation->setDuration(animate ? 285 : 0);
    _widthAnimation->start();
    if (!animate) q->setFixedWidth(_widthAnimation->endValue().toInt());
    _updatePanePresentation();
}

void NNavigationBarPrivate::_doNavigationViewWidthAnimation(bool animate) {
    Q_Q(NNavigationBar);
    animate = animate && NNavigationAnimation::isEnabled(q, _animationEnabled);
    if (_panePosition == NNavigationType::TopPane) return;
    if (!_viewWidthAnimation) {
        _viewWidthAnimation = new QPropertyAnimation(this, "pNavigationViewWidth", this);
        _viewWidthAnimation->setEasingCurve(QEasingCurve::OutCubic);
        connect(_viewWidthAnimation, &QPropertyAnimation::valueChanged, this, [this](const QVariant& value) {
            _navigationView->setColumnWidth(0, value.toInt());
        });
    }
    _viewWidthAnimation->stop();
    _viewWidthAnimation->setStartValue(_navigationView->columnWidth(0));
    _viewWidthAnimation->setEndValue((_currentDisplayMode == NNavigationType::Maximal ? _expandedPaneWidth : _compactPaneWidth) - 5);
    _viewWidthAnimation->setDuration(animate ? 285 : 0);
    _viewWidthAnimation->start();
    if (!animate) _navigationView->setColumnWidth(0, _viewWidthAnimation->endValue().toInt());
}
