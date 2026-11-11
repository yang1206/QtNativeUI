#include "nnavigationbar_p.h"

#include <QLayout>
#include <QBoxLayout>
#include <QPropertyAnimation>

#include <QMenu>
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
#include "nnavigationmanager.h"
#include "nnavigationmodel_p.h"
#include "nnavigationnode_p.h"
#include "nnavigationtreeview_p.h"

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

void NNavigationBarPrivate::syncSelection(const QString& key) {
    Q_Q(NNavigationBar);
    QPointer<NNavigationBar> self(q);
    const bool changed = _selectedKey != key;
    _selectedKey = key;
    if (auto* node = _navigationModel->getNavigationNode(key)) onTreeViewClicked(node->getModelIndex(), false);
    else if (auto* node = _footerModel->getNavigationNode(key)) onFooterViewClicked(node->getModelIndex(), false);
    else if (key.isEmpty()) {
        _navigationModel->setSelectedNode(nullptr);
        _footerModel->setSelectedNode(nullptr);
        _footerView->clearSelection();
        _footerView->setCurrentIndex({});
        _resetNodeSelected();
    }
    if (self && changed && _selectedKey == key) emit q->selectionChanged(key);
}

NNavigationNode* NNavigationBarPrivate::_findNode(const QString& key) const {
    auto* node = _navigationModel->getNavigationNode(key);
    return node ? node : _footerModel->getNavigationNode(key);
}

void NNavigationBarPrivate::_invokeNode(const QString& key) {
    Q_Q(NNavigationBar);
    QPointer<NNavigationNode> node = _findNode(key);
    if (!node || node->isDecorative() || !node->isEffectivelyEnabled() || !node->isEffectivelyVisible()) return;
    const auto type = node->getNodeType();
    QPointer<NNavigationBar> self(q);
    emit q->itemInvoked(type, key);
    // 应用可以在触发回调中移除或禁用入口。
    if (!self || !node || !node->isEffectivelyEnabled() || !node->isEffectivelyVisible()) return;
    if (node->getIsFooterNode()) onFooterViewClicked(node->getModelIndex());
    else onTreeViewClicked(node->getModelIndex());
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
    _footerView->setVisible(_currentDisplayMode != NNavigationType::Minimal && visible > 0);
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
        for (auto* action : menu->actions()) {
            auto* node = _findNode(action->data().toString());
            if (action->property("navigationGroupSeparator").toBool()) {
                action->setVisible(node && node->isEffectivelyVisible() && node->getIsHasChild());
                continue;
            }
            action->setVisible(node && node->isEffectivelyVisible());
            action->setEnabled(node && !node->isDecorative() && node->isEffectivelyEnabled());
            if (node) {
                action->setText(node->getNodeTitle());
                action->setIcon(node->getIcon() != NRegularIconType::None
                    ? nIcon->fromRegular(node->getIcon()) : nIcon->fromFilled(node->getFilledIcon()));
            }
            if (action->menu()) update(action->menu());
        }
    };
    update(_compactMenu);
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

void NNavigationBarPrivate::onTreeViewClicked(const QModelIndex& index, bool logRoute) {
    Q_Q(NNavigationBar);
    if (!index.isValid() || index.model() != _navigationModel) return;
    auto* node = static_cast<NNavigationNode*>(index.internalPointer());
    if (node->isDecorative()) return;
    if (node->getNodeType() == NNavigationType::ActionNode) {
        if (logRoute) emit q->navigationNodeClicked(NNavigationType::ActionNode, node->getNodeKey());
        return;
    }
    if (node->getIsExpanderNode() && !node->hasPage()) {
        _expandOrCollpaseExpanderNode(node, !_navigationView->isExpanded(index));
        _resetNodeSelected();
        return;
    }
    if (logRoute) {
        _router->navigateTo(node->getNodeKey(), {{"source", "treeView"}});
        return;
    }
    if (_navigationModel->getSelectedNode() == node) return;
    node->setKeyPoints(0);
    if (auto* previous = _footerModel->getSelectedNode()) {
        _footerDelegate->navigationNodeStateChange({{"SelectMarkChanged", true},
            {"LastSelectedNode", QVariant::fromValue(previous)}, {"SelectedNode", QVariant::fromValue<NNavigationNode*>(nullptr)}});
        _footerModel->setSelectedNode(nullptr);
        _footerView->clearSelection();
    }
    _navigationModel->setSelectedNode(node);
    if (_currentDisplayMode == NNavigationType::Maximal) _expandSelectedNodeParent();
    _resetNodeSelected();
    emit q->navigationNodeClicked(node->getNodeType(), node->getNodeKey());
}

void NNavigationBarPrivate::onFooterViewClicked(const QModelIndex& index, bool logRoute) {
    Q_Q(NNavigationBar);
    if (!index.isValid() || index.model() != _footerModel) return;
    auto* node = index.data(Qt::UserRole).value<NNavigationNode*>();
    if (!node) return;
    if (!node->getIsHasFooterPage()) {
        emit q->navigationNodeClicked(NNavigationType::FooterNode, node->getNodeKey());
        return;
    }
    if (logRoute) {
        _router->navigateTo(node->getNodeKey(), {{"source", "footerView"}});
        return;
    }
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
    emit q->navigationNodeClicked(NNavigationType::FooterNode, node->getNodeKey());
}

void NNavigationBarPrivate::_resetNodeSelected() {
    auto* selected = _navigationModel->getSelectedNode();
    auto* marker = selected;
    if (marker && _currentDisplayMode != NNavigationType::Maximal) marker = marker->getOriginalNode();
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
    if (_currentDisplayMode == NNavigationType::Compact) {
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
    NNavigationNode* node = _navigationModel->getNavigationNode(pageKey);
    if (node) node->setHasPage(true);
    page->setProperty("NPageKey", pageKey);
    _router->registerPage(pageKey, page);

    if (node) {
        NPageComponent* pageComponent = qobject_cast<NPageComponent*>(page);
        if (pageComponent) {
            pageComponent->setRouteKey(pageKey);
            NNavigationManager::getInstance()->registerPageComponent(pageComponent);
        }
        _syncSuggestion(node);
    }
    connect(page, &QObject::destroyed, this, [q, pageKey] { q->removeNavigationNode(pageKey); });
    Q_EMIT q->navigationNodeAdded(node ? node->getNodeType() : NNavigationType::PageNode, pageKey, page);
    if (_router->currentRouteKey().isEmpty()) _router->navigateTo(pageKey);
}

void NNavigationBarPrivate::_addFooterPage(QWidget* page, QString footerKey) {
    Q_Q(NNavigationBar);
    if (page) {
        page->setProperty("NPageKey", footerKey);
        _router->registerPage(footerKey, page);
        connect(page, &QObject::destroyed, this, [q, footerKey] { q->removeNavigationNode(footerKey); });

        NPageComponent* pageComponent = qobject_cast<NPageComponent*>(page);
        if (pageComponent) {
            pageComponent->setRouteKey(footerKey);
            NNavigationManager::getInstance()->registerPageComponent(pageComponent);
        }
    }
    NNavigationNode* node = _footerModel->getNavigationNode(footerKey);
    if (node) _syncSuggestion(node);
    _updateFooterLayout();
    Q_EMIT q->navigationNodeAdded(NNavigationType::FooterNode, footerKey, page);
    if (page && _router->currentRouteKey().isEmpty()) _router->navigateTo(footerKey);
}

void NNavigationBarPrivate::_showCompactMenu(NNavigationNode* node) {
    Q_Q(NNavigationBar);
    if (_compactMenu) _compactMenu->close();
    auto* menu = new NMenu(q);
    _compactMenu = menu;
    menu->setProperty("navigationNodeKey", node->getNodeKey());
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto appendItem = [this, q](NMenu* parent, NNavigationNode* item) {
        const QIcon icon = item->getIcon() != NRegularIconType::None
            ? nIcon->fromRegular(item->getIcon()) : nIcon->fromFilled(item->getFilledIcon());
        auto* action = parent->addAction(icon, item->getNodeTitle());
        const QString key = item->getNodeKey();
        action->setData(key);
        connect(action, &QAction::triggered, q, [this, key] { _invokeNode(key); });
    };
    std::function<void(NMenu*, NNavigationNode*)> appendChildren = [&](NMenu* parent, NNavigationNode* group) {
        if (group->hasPage()) {
            appendItem(parent, group);
            if (group->getIsHasChild()) {
                auto* separator = parent->QMenu::addSeparator();
                separator->setData(group->getNodeKey());
                separator->setProperty("navigationGroupSeparator", true);
            }
        }
        for (auto* child : group->getChildrenNodes()) {
            if (child->getNodeType() == NNavigationType::SeparatorNode) {
                parent->QMenu::addSeparator()->setData(child->getNodeKey());
            } else if (child->getNodeType() == NNavigationType::HeaderNode) {
                auto* header = parent->addAction(child->getNodeTitle());
                header->setData(child->getNodeKey());
                auto font = parent->font();
                font.setWeight(QFont::DemiBold);
                header->setFont(font);
                header->setEnabled(false);
            } else if (child->getIsExpanderNode()) {
                auto* submenu = new NMenu(child->getNodeTitle(), parent);
                parent->addMenu(submenu)->setData(child->getNodeKey());
                appendChildren(submenu, child);
            } else {
                appendItem(parent, child);
            }
        }
    };
    appendChildren(menu, node);
    _updateCompactMenu();
    const auto corner = _navigationView->viewport()->mapToGlobal(_navigationView->visualRect(node->getModelIndex()).topRight());
    menu->popup(corner + QPoint(10, 0));
}

void NNavigationBarPrivate::_raiseNavigationBar() {
    Q_Q(NNavigationBar);
    q->raise();
}

void NNavigationBarPrivate::_doComponentAnimation(NNavigationType::NavigationDisplayMode mode, bool animate) {
    Q_Q(NNavigationBar);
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
    emit q->displayModeChange(mode);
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
    _updatePanePresentation();
}

void NNavigationBarPrivate::_doNavigationViewWidthAnimation(bool animate) {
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
}
