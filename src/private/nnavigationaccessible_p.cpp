#include "nnavigationaccessible_p.h"
#include "nnavigationmodel_p.h"
#include "nlogicalitemaccessible_p.h"
#include "nnavigationfooterdelegate_p.h"
#include "nnavigationfootermodel_p.h"
#include "nnavigationnode_p.h"
#include "nnavigationtopbar_p.h"
#include "nnavigationtreeview_p.h"

#include <QAbstractButton>
#include <QApplication>
#include <QItemSelectionModel>
#include <QMenu>
#include <QPersistentModelIndex>
#include <typeinfo>

QMenu* navigationMenuFor(const QWidget* widget, const QString& key, bool overflow) {
    auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
    while (menu && qobject_cast<QMenu*>(menu->parentWidget()))
        menu = qobject_cast<QMenu*>(menu->parentWidget());
    if (!menu || !menu->isVisible() || !menu->parentWidget() || !menu->parentWidget()->isAncestorOf(widget))
        return nullptr;
    return (overflow ? menu->property("navigationOverflow").toBool()
                     : menu->property("navigationNodeKey").toString() == key)
               ? menu
               : nullptr;
}

#if QT_CONFIG(accessibility)
namespace {
using namespace NA11y::detail;

class NavigationAccessible : public LogicalItemAccessibleAdapter {
  public:
    explicit NavigationAccessible(QAbstractItemView* view)
        : LogicalItemAccessibleAdapter(view,
                                       qobject_cast<NNavigationTreeView*>(view) ? QAccessible::Tree
                                                                                : QAccessible::List),
          m_view(view),
          m_tree(qobject_cast<NNavigationTreeView*>(view)) {
        bindModel();
    }
    ~NavigationAccessible() override {
        for (const auto& connection : m_connections)
            QObject::disconnect(connection);
    }

  private:
    void bindModel() {
        for (const auto& connection : m_connections)
            QObject::disconnect(connection);
        m_connections.clear();
        m_model = m_view->model();
        m_dirty = true;
        if (!m_model)
            return;
        auto* view      = m_view;
        auto  structure = [this] {
            m_dirty = true;
            notifyLogicalItemAccessibilityStructure(m_view);
        };
        auto* model   = view->model();
        m_connections = {
            QObject::connect(model, &QAbstractItemModel::rowsInserted, view, structure),
            QObject::connect(model, &QAbstractItemModel::rowsRemoved, view, structure),
            QObject::connect(model, &QAbstractItemModel::rowsMoved, view, structure),
            QObject::connect(model, &QAbstractItemModel::modelReset, view, structure),
            QObject::connect(model, &QAbstractItemModel::layoutChanged, view, structure),
            QObject::connect(model,
                             &QAbstractItemModel::dataChanged,
                             view,
                             [this, structure](const QModelIndex& first, const QModelIndex& last) {
                                 m_dirty = true;
                                 if (!QAccessible::isActive())
                                     return;
                                 structure();
                                 for (int i = 0; i < logicalChildCount(); ++i) {
                                     const auto index = indexAt(i);
                                     if (index.parent() != first.parent() || index.row() < first.row() ||
                                         index.row() > last.row())
                                         continue;
                                     notifyLogicalItemAccessibilityName(m_view, i);
                                     notifyLogicalItemAccessibilityState(m_view, i);
                                 }
                             }),
            QObject::connect(view->selectionModel(),
                             &QItemSelectionModel::selectionChanged,
                             view,
                             [this] { notifyLogicalItemAccessibilitySelection(m_view, logicalSelectedChild()); }),
            QObject::connect(view->selectionModel(), &QItemSelectionModel::currentChanged, view, [this] {
                if (m_view->hasFocus())
                    notifyLogicalItemAccessibilityFocus(m_view, logicalFocusChild());
            })};
        if (m_tree) {
            auto expanded = [this, structure](const QModelIndex& index) {
                structure();
                notifyLogicalItemAccessibilityState(m_view, indexes().indexOf(index));
            };
            m_connections << QObject::connect(m_tree, &QTreeView::expanded, view, expanded)
                          << QObject::connect(m_tree, &QTreeView::collapsed, view, expanded)
                          << QObject::connect(m_tree, &NNavigationTreeView::presentationChanged, view, structure)
                          << QObject::connect(
                                 m_tree, &NNavigationTreeView::menuStateChanged, view, [this](const QString& key) {
                                     if (!QAccessible::isActive())
                                         return;
                                     for (int i = 0; i < logicalChildCount(); ++i)
                                         if (auto* node = nodeAt(i); node && node->getNodeKey() == key)
                                             notifyLogicalItemAccessibilityState(m_view, i);
                                 });
        }
    }

  public:
    int               logicalChildCount() const override { return indexes().size(); }
    QAccessible::Role logicalChildRole(int i) const override {
        auto* node = nodeAt(i);
        if (!node)
            return QAccessible::NoRole;
        if (node->getNodeType() == NNavigationType::HeaderNode)
            return QAccessible::Heading;
        if (node->getNodeType() == NNavigationType::SeparatorNode)
            return QAccessible::Separator;
        if (!node->hasPage() && !node->getIsExpanderNode())
            return QAccessible::Button;
        return m_tree ? QAccessible::TreeItem : QAccessible::ListItem;
    }
    QString logicalChildText(int i, QAccessible::Text type) const override {
        auto* node = nodeAt(i);
        return node && type == QAccessible::Name ? node->getNodeTitle() : QString();
    }
    QAccessibleInterface* childAt(int x, int y) const override {
        if (!widget())
            return nullptr;
        if (!canUseViewHit())
            return LogicalItemAccessibleAdapter::childAt(x, y);
#if QT_CONFIG(graphicsview)
        if (m_view->window()->graphicsProxyWidget())
            return LogicalItemAccessibleAdapter::childAt(x, y);
#endif
        auto* viewport = m_view->viewport();
        const QPoint point = viewport->mapFromGlobal(QPoint(x, y));
        // Allow for integer rounding at fractional display scales.
        if (!viewport->rect().adjusted(-1, -1, 1, 1).contains(point))
            return nullptr;

        // Use the same logical row geometry as logicalChildRect, even when
        // group snapshots are moving. Indentation and filtered rows can make
        // the view hit differ from the accessible bounds.
        const auto index = m_view->indexAt(point);
        if (index.isValid()) {
            auto* item = child(indexes().indexOf(index));
            if (item && !item->state().invisible && item->rect().contains(x, y))
                return item;
        }
        return LogicalItemAccessibleAdapter::childAt(x, y);
    }
    QRect logicalChildRect(int i) const override {
        const auto  index = indexAt(i);
        const QRect row   = m_view->visualRect(index).intersected(m_view->viewport()->rect());
        return index.isValid() && !row.isEmpty() ? QRect(m_view->viewport()->mapToGlobal(row.topLeft()), row.size())
                                                 : QRect();
    }
    LogicalItemAccessibleState logicalChildState(int i) const override {
        LogicalItemAccessibleState state;
        auto*                      node = nodeAt(i);
        state.valid                     = node;
        if (!node)
            return state;
        const auto index = indexAt(i);
        state.enabled    = m_view->isEnabled() && node->isEffectivelyEnabled();
        state.focusable  = !node->isDecorative();
        state.selectable = node->hasPage();
        state.selected   = m_view->selectionModel()->isSelected(index);
        state.focused    = m_view->hasFocus() && m_view->currentIndex() == index;
        state.readOnly   = node->isDecorative();
        state.invisible  = !node->isEffectivelyVisible();
        state.offscreen  = logicalChildRect(i).isEmpty();
        state.expandable = node->getIsExpanderNode() && node->getIsHasChild();
        state.expanded   = state.expandable && m_tree && m_tree->isExpanded(index);
        state.hasPopup   = state.expandable && m_tree && m_tree->isCompactMode();
        if (state.hasPopup) {
            state.expanded = navigationMenuFor(m_view, node->getNodeKey()) != nullptr;
        }
        return state;
    }
    int logicalFocusChild() const override {
        return m_view->hasFocus() ? indexes().indexOf(m_view->currentIndex()) : -1;
    }
#if QTNATIVEUI_HAS_ACCESSIBLE_SELECTION_INTERFACE
    int selectedItemCount() const override { return collectSelection(nullptr); }
    QList<QAccessibleInterface*> selectedItems() const override {
        QList<QAccessibleInterface*> items;
        collectSelection(&items);
        return items;
    }
#endif
    QStringList logicalChildActions(int i) const override {
        const auto state = logicalChildState(i);
        if (!state.valid || !state.enabled || !state.focusable || state.invisible)
            return {};
        QStringList actions{QAccessibleActionInterface::pressAction(), QAccessibleActionInterface::setFocusAction()};
        if (state.expandable)
            actions << QAccessibleActionInterface::showMenuAction();
        return actions;
    }
    void performLogicalChildAction(int i, const QString& action) override {
        if (!logicalChildActions(i).contains(action))
            return;
        const QPersistentModelIndex index = indexAt(i);
        if (action == QAccessibleActionInterface::setFocusAction()) {
            QPointer<QAbstractItemView> view = m_view;
            view->setCurrentIndex(index);
            if (!view || !index.isValid())
                return;
            view->setFocus(Qt::TabFocusReason);
            if (!view || !index.isValid())
                return;
            view->scrollTo(index);
            notifyLogicalItemAccessibilityFocus(view, indexes().indexOf(index));
        } else if (m_tree && action == QAccessibleActionInterface::showMenuAction()) {
            auto* menu = logicalChildState(i).hasPopup ? navigationMenuFor(m_view, nodeAt(i)->getNodeKey()) : nullptr;
            if (menu)
                menu->close();
            else
                emit m_tree->expansionRequested(index, !m_tree->isExpanded(index));
        } else if (m_tree) {
            emit m_tree->clicked(index);
        } else {
            emit m_view->clicked(index);
        }
    }

  private:
    bool canUseViewHit() const {
        if (m_tree)
            return !m_tree->isAnimated();
        // The generic scan prefers the last overlapping child. Only use
        // indexAt for the standard footer with non-overlapping list rows.
        if (typeid(*m_view) != typeid(NNavigationFooterView))
            return false;
        const auto* footer = static_cast<const NNavigationFooterView*>(m_view);
        const auto* model = footer->model();
        const auto* delegate = footer->itemDelegate();
        return model && typeid(*model) == typeid(NNavigationFooterModel) && delegate &&
               typeid(*delegate) == typeid(NNavigationFooterDelegate) && footer->viewMode() == QListView::ListMode &&
               footer->flow() == QListView::TopToBottom && !footer->isWrapping() && !footer->gridSize().isValid() &&
               footer->spacing() >= 0 && footer->movement() == QListView::Static &&
               footer->layoutMode() == QListView::SinglePass;
    }
#if QTNATIVEUI_HAS_ACCESSIBLE_SELECTION_INTERFACE
    int collectSelection(QList<QAccessibleInterface*>* items) const {
        // Keep accessible order and visibility, without computing visualRect for every row.
        const auto& rows = indexes();
        const auto* selection = m_view->selectionModel();
        if (!selection)
            return 0;
        int count = 0;
        for (int i = 0; i < rows.size(); ++i) {
            if (!selection->isSelected(rows.at(i)))
                continue;
            // Footer nodes come from the model's UserRole, not the index itself.
            if (!m_tree && !nodeAt(i))
                continue;
            ++count;
            if (items) {
                if (auto* item = child(i))
                    items->append(item);
            }
        }
        return count;
    }
#endif
    // A presentation change can also hide a row. Check the complete sequence
    // before reusing persistent indexes, even for a single dataChanged signal.
    bool unchangedRootList() const {
        if (!m_tree || m_indexes.isEmpty() || typeid(*m_model.data()) != typeid(NNavigationModel)
            || m_indexes.constFirst().model() != m_model.data())
            return false;
        const auto rows = static_cast<NNavigationModel*>(m_model.data())->rootNodes();
        if (rows.size() != m_indexes.size())
            return false;
        const bool compact = m_tree->isCompactMode();
        for (int row = 0; row < rows.size(); ++row) {
            auto* node = rows.at(row);
            const auto& index = m_indexes.at(row);
            if (!node || node->getIsExpanderNode() || !node->isEffectivelyVisible()
                || (compact && node->getNodeType() == NNavigationType::HeaderNode)
                || index.row() != row || index.internalPointer() != node)
                return false;
        }
        return true;
    }
    const QList<QPersistentModelIndex>& indexes() const {
        if (m_model != m_view->model())
            const_cast<NavigationAccessible*>(this)->bindModel();
        if (!m_view->model()) {
            m_indexes.clear();
            return m_indexes;
        }
        if (!m_dirty)
            return m_indexes;
        m_dirty = false;
        if (unchangedRootList())
            return m_indexes;
        m_indexes.clear();
        auto append = [&](auto&& self, const QModelIndex& parent) -> void {
            for (int row = 0; row < m_view->model()->rowCount(parent); ++row) {
                const auto index = m_view->model()->index(row, 0, parent);
                auto*      node  = m_tree ? static_cast<NNavigationNode*>(index.internalPointer())
                                          : index.data(Qt::UserRole).value<NNavigationNode*>();
                const bool hidden =
                    m_tree && m_tree->isCompactMode() && node && node->getNodeType() == NNavigationType::HeaderNode;
                if (!node || hidden || !node->isEffectivelyVisible())
                    continue;
                m_indexes.append(index);
                if (m_tree && m_tree->isExpanded(index))
                    self(self, index);
            }
        };
        append(append, {});
        return m_indexes;
    }
    QModelIndex indexAt(int i) const {
        const auto& list = indexes();
        return i >= 0 && i < list.size() ? QModelIndex(list.at(i)) : QModelIndex();
    }
    NNavigationNode* nodeAt(int i) const {
        const auto index = indexAt(i);
        return !index.isValid() ? nullptr
               : m_tree         ? static_cast<NNavigationNode*>(index.internalPointer())
                                : index.data(Qt::UserRole).value<NNavigationNode*>();
    }
    int logicalSelectedChild() const {
        const auto selected = m_view->selectionModel()->selectedIndexes();
        return selected.isEmpty() ? -1 : indexes().indexOf(selected.first());
    }
    QAbstractItemView*                   m_view;
    NNavigationTreeView*                 m_tree;
    QPointer<QAbstractItemModel>         m_model;
    QList<QMetaObject::Connection>       m_connections;
    mutable QList<QPersistentModelIndex> m_indexes;
    mutable bool                         m_dirty{true};
};

class TopNavigationAccessible : public LogicalItemAccessibleAdapter {
  public:
    explicit TopNavigationAccessible(NNavigationTopBar* bar)
        : LogicalItemAccessibleAdapter(bar, QAccessible::List), m_bar(bar) {}
    int                   logicalChildCount() const override { return m_bar->accessibleItems().size(); }
    QAccessibleInterface* child(int i) const override {
        const auto items = m_bar->accessibleItems();
        return i >= 0 && i < items.size() ? QAccessible::queryAccessibleInterface(items.at(i)) : nullptr;
    }
    int indexOfChild(const QAccessibleInterface* item) const override {
        return item ? m_bar->accessibleItems().indexOf(qobject_cast<QAbstractButton*>(item->object())) : -1;
    }
    QAccessible::Role logicalChildRole(int i) const override {
        auto* item = child(i);
        return item ? item->role() : QAccessible::NoRole;
    }
    QString logicalChildText(int i, QAccessible::Text type) const override {
        auto* item = child(i);
        return item ? item->text(type) : QString();
    }
    QRect logicalChildRect(int i) const override {
        auto* item = child(i);
        return item ? item->rect() : QRect();
    }
    LogicalItemAccessibleState logicalChildState(int i) const override {
        LogicalItemAccessibleState result;
        auto*                      item = child(i);
        result.valid                    = item;
        if (!item)
            return result;
        const auto state  = item->state();
        result.enabled    = !state.disabled;
        result.selectable = state.selectable;
        result.selected   = state.selected;
        result.focusable  = state.focusable;
        result.focused    = state.focused;
        result.invisible  = state.invisible;
        return result;
    }
    int logicalFocusChild() const override {
        const auto items = m_bar->accessibleItems();
        for (int i = 0; i < items.size(); ++i)
            if (items.at(i)->hasFocus())
                return i;
        return -1;
    }
    void performLogicalChildAction(int i, const QString& action) override {
        auto* item = child(i);
        if (item && item->actionInterface())
            item->actionInterface()->doAction(action);
    }

  private:
    NNavigationTopBar* m_bar;
};

QAccessibleInterface* navigationFactory(const QString& name, QObject* object) {
    if (name == QLatin1String("NNavigationTreeView") || name == QLatin1String("NNavigationFooterView"))
        return new NavigationAccessible(qobject_cast<QAbstractItemView*>(object));
    if (name == QLatin1String("NNavigationTopBar"))
        return new TopNavigationAccessible(qobject_cast<NNavigationTopBar*>(object));
    return nullptr;
}
} // namespace
#endif

void installNavigationAccessibility() {
#if QT_CONFIG(accessibility)
    static const bool installed = [] {
        QAccessible::installFactory(navigationFactory);
        return true;
    }();
    Q_UNUSED(installed);
#endif
}
