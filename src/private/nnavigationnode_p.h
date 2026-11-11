#ifndef NNAVIGATIONNODE_H
#define NNAVIGATIONNODE_H

#include <QPersistentModelIndex>
#include <QObject>
#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"

class NNavigationNode : public QObject {
    Q_OBJECT
    Q_PROPERTY_CREATE(QList<NNavigationNode*>, ChildrenNodes)
    Q_PRIVATE_CREATE(NNavigationNode*, ParentNode)
    Q_PROPERTY_CREATE(NRegularIconType::Icon, Icon)
    Q_PROPERTY_CREATE(NFilledIconType::Icon, FilledIcon)
    Q_PROPERTY_CREATE(QPersistentModelIndex, ModelIndex)
    Q_PROPERTY_CREATE(int, KeyPoints)
    Q_PROPERTY_CREATE(int, Depth)
    Q_PROPERTY_CREATE(bool, IsRootNode)
    Q_PROPERTY_CREATE(bool, IsHasFooterPage)
    Q_PROPERTY_CREATE(bool, IsVisible)
    Q_PROPERTY_CREATE(QString, NodeTitle)
    Q_PROPERTY_CREATE(bool, IsEnabled)
    Q_PROPERTY_CREATE(bool, IsHidden)

  public:
    explicit NNavigationNode(QString nodeTitle, NNavigationNode* parent = nullptr,
                             NNavigationType::NavigationNodeType type = NNavigationType::PageNode);
    ~NNavigationNode();

    QString getNodeKey() const;
    bool isEffectivelyEnabled() const;
    bool isEffectivelyVisible() const;
    bool hasPage() const { return _hasPage || getIsHasFooterPage(); }
    void setHasPage(bool hasPage) { _hasPage = hasPage; }
    NNavigationType::NavigationNodeType getNodeType() const { return _nodeType; }
    bool getIsExpanderNode() const { return _nodeType == NNavigationType::ExpanderNode; }
    bool getIsFooterNode() const { return _nodeType == NNavigationType::FooterNode; }
    bool isDecorative() const {
        return _nodeType == NNavigationType::SeparatorNode || _nodeType == NNavigationType::HeaderNode;
    }

  signals:
    void presentationChanged();

  public:

    void setIsExpanded(bool isExpanded);
    bool getIsExpanded() const;

    void setChildVisible(bool isVisible);
    bool getIsHasChild() const;
    bool getIsHasPageChild() const;

    void appendChildNode(NNavigationNode* childNode);
    void insertChildNode(int index, NNavigationNode* childNode);
    void removeChildNode(NNavigationNode* childNode);

    bool getIsChildHasKeyPoints() const;

    NNavigationNode* getOriginalNode();
    bool             getIsChildNode(NNavigationNode* node);

    int getRow() const;

  private:
    QString _nodeKey   = "";
    const NNavigationType::NavigationNodeType _nodeType;
    bool    _isExpanded{false};
    bool    _hasPage{false};
};

#endif // NNAVIGATIONNODE_H
