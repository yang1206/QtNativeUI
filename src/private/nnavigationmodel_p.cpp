#include "nnavigationmodel_p.h"
#include <QPointer>

NNavigationModel::NNavigationModel(QObject* parent) : QAbstractItemModel(parent) {
    _rootNode = new NNavigationNode("root", nullptr, NNavigationType::ExpanderNode);
    _rootNode->setIsRootNode(true);
    _pSelectedNode = nullptr;
    _pSelectedExpandedNode = nullptr;
}

NNavigationModel::~NNavigationModel() { delete _rootNode; }

QModelIndex NNavigationModel::parent(const QModelIndex& child) const {
    if (!child.isValid() || child.model() != this) return {};
    auto* parentNode = static_cast<NNavigationNode*>(child.internalPointer())->getParentNode();
    return !parentNode || parentNode == _rootNode ? QModelIndex() : createIndex(parentNode->getRow(), 0, parentNode);
}

QModelIndex NNavigationModel::index(int row, int column, const QModelIndex& parent) const {
    if ((parent.isValid() && parent.model() != this) || !hasIndex(row, column, parent)) return {};
    auto* node = parent.isValid() ? static_cast<NNavigationNode*>(parent.internalPointer()) : _rootNode;
    return createIndex(row, column, node->getChildrenNodes().at(row));
}

int NNavigationModel::rowCount(const QModelIndex& parent) const {
    if (parent.column() > 0 || (parent.isValid() && parent.model() != this)) return 0;
    auto* node = parent.isValid() ? static_cast<NNavigationNode*>(parent.internalPointer()) : _rootNode;
    return node->getChildrenNodes().size();
}

int NNavigationModel::columnCount(const QModelIndex&) const { return 1; }

QVariant NNavigationModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.model() != this) return {};
    auto* node = static_cast<NNavigationNode*>(index.internalPointer());
    if (role == Qt::DisplayRole || role == Qt::AccessibleTextRole || role == Qt::ToolTipRole) return node->getNodeTitle();
    return {};
}

Qt::ItemFlags NNavigationModel::flags(const QModelIndex& index) const {
    if (!index.isValid() || index.model() != this) return Qt::NoItemFlags;
    auto* node = static_cast<NNavigationNode*>(index.internalPointer());
    if (node->isDecorative()) return Qt::NoItemFlags;
    return node->isEffectivelyEnabled() && node->isEffectivelyVisible()
        ? Qt::ItemIsEnabled | Qt::ItemIsSelectable : Qt::NoItemFlags;
}

NNavigationType::NodeOperateReturnType NNavigationModel::insertNode(
    const QString& title, QString& key, const QString& parentKey, bool expander, int keyPoints,
    NRegularIconType::Icon regular, NFilledIconType::Icon filled, NNavigationType::NavigationNodeType leafType) {
    auto* parent = parentKey.isEmpty() ? _rootNode : _nodesMap.value(parentKey);
    if (!parent) return NNavigationType::TargetNodeInvalid;
    if (!parent->getIsExpanderNode()) return NNavigationType::TargetNodeTypeError;
    if (parent->getDepth() >= 10) return NNavigationType::TargetNodeDepthLimit;
    auto* node = new NNavigationNode(title, parent, expander ? NNavigationType::ExpanderNode : leafType);
    node->setDepth(parent->getDepth() + 1);
    node->setIcon(regular);
    node->setFilledIcon(filled);
    node->setKeyPoints(qMax(0, keyPoints));
    node->setIsVisible(parent == _rootNode || (parent->getIsVisible() && parent->getIsExpanded()));
    const QModelIndex parentIndex = parent == _rootNode ? QModelIndex() : QModelIndex(parent->getModelIndex());
    const int row = parent->getChildrenNodes().size();
    beginInsertRows(parentIndex, row, row);
    parent->appendChildNode(node);
    _nodesMap.insert(node->getNodeKey(), node);
    endInsertRows();
    node->setModelIndex(index(row, 0, parentIndex));
    connect(node, &NNavigationNode::presentationChanged, this, [this, node] {
        QList<NNavigationNode*> subtree{node};
        for (int i = 0; i < subtree.size(); ++i) subtree.append(subtree.at(i)->getChildrenNodes());
        for (auto* child : subtree) emit dataChanged(child->getModelIndex(), child->getModelIndex());
        emit nodeChanged(node->getNodeKey());
    });
    key = node->getNodeKey();
    return NNavigationType::Success;
}

NNavigationType::NodeOperateReturnType NNavigationModel::addSeparatorNode(QString& key, const QString& parentKey) {
    return insertNode({}, key, parentKey, false, 0, NRegularIconType::None, NFilledIconType::None, NNavigationType::SeparatorNode);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addHeaderNode(const QString& title, QString& key, const QString& parentKey) {
    return insertNode(title, key, parentKey, false, 0, NRegularIconType::None, NFilledIconType::None, NNavigationType::HeaderNode);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addActionNode(
    const QString& title, QString& key, const QString& parentKey, NRegularIconType::Icon regular, NFilledIconType::Icon filled) {
    return insertNode(title, key, parentKey, false, 0, regular, filled, NNavigationType::ActionNode);
}

QList<NNavigationNode*> NNavigationModel::getHeaderNodes() const {
    QList<NNavigationNode*> headers;
    for (auto* node : _nodesMap)
        if (node->getNodeType() == NNavigationType::HeaderNode) headers.append(node);
    return headers;
}

NNavigationType::NodeOperateReturnType NNavigationModel::addExpanderNode(QString title, QString& key, NRegularIconType::Icon icon) {
    return insertNode(title, key, QString(), true, 0, icon, NFilledIconType::None);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addExpanderNode(QString title, QString& key, QString parentKey, NRegularIconType::Icon icon) {
    if (parentKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    return insertNode(title, key, parentKey, true, 0, icon, NFilledIconType::None);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, NRegularIconType::Icon icon) {
    return insertNode(title, key, QString(), false, 0, icon, NFilledIconType::None);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, int keyPoints, NRegularIconType::Icon icon) {
    return insertNode(title, key, QString(), false, keyPoints, icon, NFilledIconType::None);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, QString parentKey, NRegularIconType::Icon icon) {
    if (parentKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    return insertNode(title, key, parentKey, false, 0, icon, NFilledIconType::None);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, QString parentKey, int keyPoints, NRegularIconType::Icon icon) {
    if (parentKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    return insertNode(title, key, parentKey, false, keyPoints, icon, NFilledIconType::None);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addExpanderNode(QString title, QString& key, NFilledIconType::Icon icon) {
    return insertNode(title, key, QString(), true, 0, NRegularIconType::None, icon);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addExpanderNode(QString title, QString& key, QString parentKey, NFilledIconType::Icon icon) {
    if (parentKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    return insertNode(title, key, parentKey, true, 0, NRegularIconType::None, icon);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, NFilledIconType::Icon icon) {
    return insertNode(title, key, QString(), false, 0, NRegularIconType::None, icon);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, int keyPoints, NFilledIconType::Icon icon) {
    return insertNode(title, key, QString(), false, keyPoints, NRegularIconType::None, icon);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, QString parentKey, NFilledIconType::Icon icon) {
    if (parentKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    return insertNode(title, key, parentKey, false, 0, NRegularIconType::None, icon);
}

NNavigationType::NodeOperateReturnType NNavigationModel::addPageNode(QString title, QString& key, QString parentKey, int keyPoints, NFilledIconType::Icon icon) {
    if (parentKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    return insertNode(title, key, parentKey, false, keyPoints, NRegularIconType::None, icon);
}

QStringList NNavigationModel::removeNavigationNode(QString key) {
    auto* node = _nodesMap.value(key);
    if (!node) return {};
    QList<NNavigationNode*> subtree{node};
    for (int i = 0; i < subtree.size(); ++i) subtree.append(subtree.at(i)->getChildrenNodes());
    QStringList removed;
    for (auto* child : subtree) removed.append(child->getNodeKey());
    auto* parent = node->getParentNode();
    const int row = node->getRow();
    beginRemoveRows(parent == _rootNode ? QModelIndex() : QModelIndex(parent->getModelIndex()), row, row);
    if (subtree.contains(_pSelectedNode)) _pSelectedNode = nullptr;
    if (subtree.contains(_pSelectedExpandedNode)) _pSelectedExpandedNode = nullptr;
    for (auto* child : subtree) _nodesMap.remove(child->getNodeKey());
    parent->removeChildNode(node);
    delete node;
    endRemoveRows();
    return removed;
}

NNavigationType::NodeOperateReturnType NNavigationModel::moveNavigationNode(
    const QString& key, const QString& parentKey, int row) {
    auto* node = _nodesMap.value(key);
    auto* target = parentKey.isEmpty() ? _rootNode : _nodesMap.value(parentKey);
    if (!node || !target) return NNavigationType::TargetNodeInvalid;
    if (!target->getIsExpanderNode()) return NNavigationType::TargetNodeTypeError;
    for (auto* ancestor = target; ancestor; ancestor = ancestor->getParentNode())
        if (ancestor == node) return NNavigationType::TargetNodeCycleError;

    auto* source = node->getParentNode();
    const int lastRow = target->getChildrenNodes().size() - (source == target ? 1 : 0);
    if (row == -1) row = lastRow;
    if (row < 0 || row > lastRow) return NNavigationType::TargetNodeIndexError;
    QList<NNavigationNode*> subtree{node};
    for (int i = 0; i < subtree.size(); ++i) subtree.append(subtree.at(i)->getChildrenNodes());
    const int depthDelta = target->getDepth() + 1 - node->getDepth();
    for (auto* child : subtree)
        if (child->getDepth() + depthDelta > 10) return NNavigationType::TargetNodeDepthLimit;

    const int sourceRow = node->getRow();
    if (source == target && sourceRow == row) return NNavigationType::Success;
    const QModelIndex sourceIndex = source == _rootNode ? QModelIndex() : QModelIndex(source->getModelIndex());
    const QModelIndex targetIndex = target == _rootNode ? QModelIndex() : QModelIndex(target->getModelIndex());
    const int destinationChild = row + (source == target && row > sourceRow ? 1 : 0);
    if (!beginMoveRows(sourceIndex, sourceRow, sourceRow, targetIndex, destinationChild))
        return NNavigationType::TargetNodeInvalid;
    source->removeChildNode(node);
    target->insertChildNode(row, node);
    for (auto* child : subtree) {
        child->setDepth(child->getDepth() + depthDelta);
        auto* parent = child->getParentNode();
        child->setIsVisible(parent == _rootNode || (parent->getIsVisible() && parent->getIsExpanded()));
    }
    const QString movedKey = key;
    const QPointer<NNavigationNode> moved = node;
    endMoveRows();
    if (moved) emit nodeMoved(movedKey);
    return NNavigationType::Success;
}

bool NNavigationModel::moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
                               const QModelIndex& destinationParent, int destinationChild) {
    if (count != 1 || (sourceParent.isValid() && sourceParent.model() != this)
        || (destinationParent.isValid() && destinationParent.model() != this)
        || sourceParent.column() > 0 || destinationParent.column() > 0
        || sourceRow < 0 || sourceRow >= rowCount(sourceParent)
        || destinationChild < 0 || destinationChild > rowCount(destinationParent)) return false;
    const bool sameParent = sourceParent == destinationParent;
    if (sameParent && (destinationChild == sourceRow || destinationChild == sourceRow + 1)) return false;
    auto* node = static_cast<NNavigationNode*>(index(sourceRow, 0, sourceParent).internalPointer());
    auto* target = destinationParent.isValid() ? static_cast<NNavigationNode*>(destinationParent.internalPointer()) : _rootNode;
    const int row = destinationChild - (sameParent && destinationChild > sourceRow ? 1 : 0);
    return moveNavigationNode(node->getNodeKey(), target == _rootNode ? QString() : target->getNodeKey(), row)
        == NNavigationType::Success;
}

NNavigationNode* NNavigationModel::getNavigationNode(QString key) const { return _nodesMap.value(key); }

QList<NNavigationNode*> NNavigationModel::getRootExpanderNodes() const {
    QList<NNavigationNode*> nodes;
    for (auto* node : _rootNode->getChildrenNodes()) if (node->getIsExpanderNode()) nodes.append(node);
    return nodes;
}

QList<NNavigationNode*> NNavigationModel::getRootExpandedNodes() const {
    QList<NNavigationNode*> nodes;
    for (auto* node : getRootExpanderNodes()) if (node->getIsExpanded()) nodes.append(node);
    return nodes;
}
