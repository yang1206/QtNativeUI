#include "nnavigationfootermodel_p.h"

NNavigationFooterModel::NNavigationFooterModel(QObject* parent) : QAbstractListModel{parent} {
    _pSelectedNode = nullptr;
}

NNavigationFooterModel::~NNavigationFooterModel() { qDeleteAll(_footerNodeList); }

int NNavigationFooterModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : _footerNodeList.count();
}

QVariant NNavigationFooterModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.model() != this || index.row() < 0 || index.row() >= _footerNodeList.count()) return {};
    if (role == Qt::DisplayRole || role == Qt::AccessibleTextRole || role == Qt::ToolTipRole) return _footerNodeList.at(index.row())->getNodeTitle();
    if (role == Qt::UserRole) {
        if (index.row() < _footerNodeList.count()) {
            return QVariant::fromValue(_footerNodeList[index.row()]);
        }
    }
    return QVariant();
}

Qt::ItemFlags NNavigationFooterModel::flags(const QModelIndex& index) const {
    auto* node = data(index, Qt::UserRole).value<NNavigationNode*>();
    return node && node->isEffectivelyEnabled() && node->isEffectivelyVisible()
        ? Qt::ItemIsEnabled | Qt::ItemIsSelectable : Qt::NoItemFlags;
}

NNavigationType::NodeOperateReturnType NNavigationFooterModel::addFooterNode(QString                footerTitle,
                                                                             QString&               footerKey,
                                                                             bool                   isHasFooterPage,
                                                                             int                    keyPoints,
                                                                             NRegularIconType::Icon icon) {
    NNavigationNode* node = new NNavigationNode(footerTitle, nullptr, NNavigationType::FooterNode);
    node->setKeyPoints(qMax(0, keyPoints));
    node->setIsHasFooterPage(isHasFooterPage);
    node->setIcon(icon);
    footerKey = node->getNodeKey();
    appendFooterNode(node);
    return NNavigationType::Success;
}

NNavigationType::NodeOperateReturnType NNavigationFooterModel::addFooterNode(QString               footerTitle,
                                                                             QString&              footerKey,
                                                                             bool                  isHasFooterPage,
                                                                             int                   keyPoints,
                                                                             NFilledIconType::Icon icon) {
    NNavigationNode* node = new NNavigationNode(footerTitle, nullptr, NNavigationType::FooterNode);
    node->setKeyPoints(qMax(0, keyPoints));
    node->setIsHasFooterPage(isHasFooterPage);
    node->setFilledIcon(icon);
    footerKey = node->getNodeKey();
    appendFooterNode(node);
    return NNavigationType::Success;
}

void NNavigationFooterModel::appendFooterNode(NNavigationNode* node) {
    const int row = _footerNodeList.size();
    beginInsertRows({}, row, row);
    _footerNodeList.append(node);
    // Small footers need no allocation. Keys are immutable, so moving a row needs no index update.
    if (!_nodesByKey.isEmpty()) {
        _nodesByKey.insert(node->getNodeKey(), node);
    } else if (_footerNodeList.size() > 8) {
        for (auto* item : _footerNodeList)
            _nodesByKey.insert(item->getNodeKey(), item);
    }
    endInsertRows();

    node->setModelIndex(this->index(_footerNodeList.count() - 1));
    connect(node, &NNavigationNode::presentationChanged, this, [this, node] {
        emit dataChanged(node->getModelIndex(), node->getModelIndex());
        emit nodeChanged(node->getNodeKey());
    });
}

int NNavigationFooterModel::getFooterNodeCount() const { return _footerNodeList.count(); }

NNavigationNode* NNavigationFooterModel::getNavigationNode(QString footerKey) {
    if (!_nodesByKey.isEmpty())
        return _nodesByKey.value(footerKey);
    for (auto node : _footerNodeList) {
        if (node->getNodeKey() == footerKey) {
            return node;
        }
    }
    return nullptr;
}

void NNavigationFooterModel::removeNavigationNode(QString footerKey) {
    for (int row = 0; row < _footerNodeList.size(); ++row) {
        auto* node = _footerNodeList.at(row);
        if (node->getNodeKey() != footerKey) continue;
        beginRemoveRows({}, row, row);
        if (_pSelectedNode == node) _pSelectedNode = nullptr;
        _footerNodeList.removeAt(row);
        _nodesByKey.remove(footerKey);
        delete node;
        endRemoveRows();
        return;
    }
}

NNavigationType::NodeOperateReturnType NNavigationFooterModel::moveNavigationNode(const QString& key, int row) {
    auto* node = getNavigationNode(key);
    if (!node) return NNavigationType::TargetNodeInvalid;
    if (row == -1) row = _footerNodeList.size() - 1;
    if (row < 0 || row >= _footerNodeList.size()) return NNavigationType::TargetNodeIndexError;
    const int sourceRow = node->getModelIndex().row();
    if (sourceRow == row) return NNavigationType::Success;
    const QString movedKey = key;
    if (!beginMoveRows({}, sourceRow, sourceRow, {}, row > sourceRow ? row + 1 : row))
        return NNavigationType::TargetNodeInvalid;
    _footerNodeList.move(sourceRow, row);
    endMoveRows();
    if (getNavigationNode(movedKey)) emit nodeMoved(movedKey);
    return NNavigationType::Success;
}

bool NNavigationFooterModel::moveRows(const QModelIndex& sourceParent, int sourceRow, int count,
                                     const QModelIndex& destinationParent, int destinationChild) {
    if (sourceParent.isValid() || destinationParent.isValid() || count != 1
        || sourceRow < 0 || sourceRow >= _footerNodeList.size()
        || destinationChild < 0 || destinationChild > _footerNodeList.size()
        || destinationChild == sourceRow || destinationChild == sourceRow + 1) return false;
    return moveNavigationNode(_footerNodeList.at(sourceRow)->getNodeKey(),
                              destinationChild - (destinationChild > sourceRow ? 1 : 0)) == NNavigationType::Success;
}
