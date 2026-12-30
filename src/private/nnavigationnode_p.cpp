#include "nnavigationnode_p.h"
#include <QUuid>

NNavigationNode::NNavigationNode(QString nodeTitle, NNavigationNode* parent, NNavigationType::NavigationNodeType type)
    : QObject(parent), _nodeType(type) {
    _pDepth           = 0;
    _pKeyPoints       = 0;
    _nodeKey          = QUuid::createUuid().toString().remove("{").remove("}").remove("-");
    _pNodeTitle       = nodeTitle;
    _pIsEnabled       = true;
    _pIsHidden        = false;
    _pIsRootNode      = false;
    _pIsHasFooterPage = false;
    _pParentNode      = parent;
    _pIsVisible       = false;
    _pIcon            = NRegularIconType::None;
    _pFilledIcon      = NFilledIconType::None;
    connect(this, &NNavigationNode::pNodeTitleChanged, this, &NNavigationNode::presentationChanged);
    connect(this, &NNavigationNode::pIconChanged, this, &NNavigationNode::presentationChanged);
    connect(this, &NNavigationNode::pFilledIconChanged, this, &NNavigationNode::presentationChanged);
    connect(this, &NNavigationNode::pIsEnabledChanged, this, &NNavigationNode::presentationChanged);
    connect(this, &NNavigationNode::pIsHiddenChanged, this, &NNavigationNode::presentationChanged);
}

NNavigationNode::~NNavigationNode() { qDeleteAll(_pChildrenNodes); }

QString NNavigationNode::getNodeKey() const { return _nodeKey; }

bool NNavigationNode::isEffectivelyEnabled() const {
    return _pIsEnabled && (!_pParentNode || _pParentNode->isEffectivelyEnabled());
}

bool NNavigationNode::isEffectivelyVisible() const {
    return !_pIsHidden && (!_pParentNode || _pParentNode->isEffectivelyVisible());
}

void NNavigationNode::setIsExpanded(bool isExpanded) {
    _isExpanded = isExpanded;
    setChildVisible(isExpanded);
}

bool NNavigationNode::getIsExpanded() const { return _isExpanded; }

void NNavigationNode::setChildVisible(bool isVisible) {
    if (isVisible) {
        for (auto node : _pChildrenNodes) {
            node->setIsVisible(isVisible);
            if (node->getIsExpanderNode() && !node->getIsExpanded()) {
                continue;
            }
            node->setChildVisible(isVisible);
        }
    } else {
        for (auto node : _pChildrenNodes) {
            node->setChildVisible(isVisible);
            node->setIsVisible(isVisible);
        }
    }
}

bool NNavigationNode::getIsHasChild() const {
    if (_pChildrenNodes.count() > 0) {
        return true;
    }
    return false;
}

bool NNavigationNode::hasMenuChild() const {
    if (_pChildrenNodes.count() == 0) {
        return false;
    }
    for (auto childNode : _pChildrenNodes) {
        if (!childNode->isEffectivelyVisible()) continue;
        if (childNode->hasPage() || childNode->getNodeType() == NNavigationType::ActionNode) {
            return true;
        }
        if (childNode->hasMenuChild()) {
            return true;
        }
    }
    return false;
}

void NNavigationNode::appendChildNode(NNavigationNode* childNode) {
    if (getIsExpanderNode()) {
        _pChildrenNodes.append(childNode);
    }
}

void NNavigationNode::removeChildNode(NNavigationNode* childNode) {
    if (getIsExpanderNode()) {
        _pChildrenNodes.removeOne(childNode);
    }
}

void NNavigationNode::insertChildNode(int index, NNavigationNode* childNode) {
    _pChildrenNodes.insert(index, childNode);
    childNode->setParentNode(this);
    childNode->setParent(this);
}

bool NNavigationNode::getIsChildHasKeyPoints() const {
    for (auto childNode : _pChildrenNodes) {
        if (childNode->getKeyPoints()) {
            return true;
        }
        if (childNode->getIsChildHasKeyPoints()) {
            return true;
        }
    }
    return false;
}

NNavigationNode* NNavigationNode::getOriginalNode() {
    if (this->getParentNode()->getIsRootNode()) {
        return this;
    } else {
        NNavigationNode* originalNode = this->getParentNode();
        while (!originalNode->getIsRootNode() && !originalNode->getParentNode()->getIsRootNode()) {
            originalNode = originalNode->getParentNode();
        }
        return originalNode;
    }
}

bool NNavigationNode::getIsChildNode(NNavigationNode* node) {
    if (_pChildrenNodes.count() > 0) {
        if (_pChildrenNodes.contains(node)) {
            return true;
        }
        for (auto childNode : _pChildrenNodes) {
            if (childNode->getIsChildNode(node)) {
                return true;
            }
        }
    }
    return false;
}

int NNavigationNode::getRow() const {
    if (_pParentNode) {
        const auto siblings = _pParentNode->getChildrenNodes();
        const int row = _pModelIndex.row();
        // A move can change the sibling list before Qt updates persistent indexes.
        if (_pModelIndex.isValid() && row >= 0 && row < siblings.size() && siblings.at(row) == this)
            return row;
        return siblings.indexOf(const_cast<NNavigationNode*>(this));
    }
    return 0;
}
