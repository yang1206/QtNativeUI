#ifndef NNAVIGATIONBAR_H
#define NNAVIGATIONBAR_H

#include <QWidget>

#include "NIconEnums.h"
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"

class NPageComponent;
class NNavigationBarPrivate;
class NNavigationNode;
class NNavigationRouter;

class QTNATIVEUI_EXPORT NNavigationBar : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool animationEnabled READ isAnimationEnabled WRITE setAnimationEnabled NOTIFY animationEnabledChanged)
    Q_Q_CREATE(NNavigationBar)
    Q_PROPERTY_CREATE_Q_H(bool, IsTransparent)
  public:
    explicit NNavigationBar(QWidget* parent = nullptr);
    ~NNavigationBar();

    void setAnimationEnabled(bool enabled);
    bool isAnimationEnabled() const;

    void     setHeaderWidget(QWidget* widget);
    QWidget* headerWidget() const;

    void setBackButtonVisible(bool visible);
    bool isBackButtonVisible() const;

    void setPanePosition(NNavigationType::NavigationPanePosition position);
    NNavigationType::NavigationPanePosition panePosition() const;

    void setExpandedPaneWidth(int width);
    int expandedPaneWidth() const;
    void setCompactPaneWidth(int width);
    int compactPaneWidth() const;

    // 导航节点操作函数
    NNavigationType::NodeOperateReturnType addActionNode(QString title, QString& key, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addActionNode(QString title, QString& key, QString targetExpanderKey, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addActionNode(QString title, QString& key, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addActionNode(QString title, QString& key, QString targetExpanderKey, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addExpanderNode(QString title, QWidget* page, QString& key, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addExpanderNode(QString title, QWidget* page, QString& key, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addExpanderNode(QString title, QWidget* page, QString& key, QString targetExpanderKey, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addExpanderNode(QString title, QWidget* page, QString& key, QString targetExpanderKey, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addSeparatorNode(QString& nodeKey, QString targetExpanderKey = QString());
    NNavigationType::NodeOperateReturnType addHeaderNode(QString title, QString& nodeKey, QString targetExpanderKey = QString());
    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addExpanderNode(QString                expanderTitle,
                                                           QString&               expanderKey,
                                                           QString                targetExpanderKey,
                                                           NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageNode(QString pageTitle, QWidget* page, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, int keyPoints, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addPageNode(QString                pageTitle,
                                                       QWidget*               page,
                                                       QString                targetExpanderKey,
                                                       int                    keyPoints,
                                                       NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QWidget* page, QString& footerKey, int keyPoints, NRegularIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, QString targetExpanderKey, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageNode(QString pageTitle, QWidget* page, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, int keyPoints, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, int keyPoints, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QWidget* page, QString& footerKey, int keyPoints, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageComponent(NPageComponent*        page,
                                                            NRegularIconType::Icon icon = NRegularIconType::None);
    NNavigationType::NodeOperateReturnType addPageComponent(NPageComponent* page, NFilledIconType::Icon icon);
    // 添加页面组件到展开节点
    NNavigationType::NodeOperateReturnType addPageComponent(NPageComponent*        page,
                                                            const QString&         expanderKey,
                                                            NRegularIconType::Icon icon = NRegularIconType::None);
    NNavigationType::NodeOperateReturnType
    addPageComponent(NPageComponent* page, const QString& expanderKey, NFilledIconType::Icon icon);

    bool getNavigationNodeIsExpanded(QString expanderKey) const;
    void expandNavigationNode(QString expanderKey);
    void collapseNavigationNode(QString expanderKey);
    void removeNavigationNode(QString nodeKey);
    NNavigationType::NodeOperateReturnType moveNavigationNode(QString nodeKey, int index);
    NNavigationType::NodeOperateReturnType moveNavigationNode(QString nodeKey, QString targetExpanderKey, int index = -1);
    int getNodeIndex(const QString& nodeKey) const;
    QString getNodeParentKey(const QString& nodeKey) const;

    void setNodeKeyPoints(QString nodeKey, int keyPoints);
    int  getNodeKeyPoints(QString nodeKey) const;

    bool setNodeTitle(const QString& nodeKey, const QString& title);
    QString getNodeTitle(const QString& nodeKey) const;
    bool setNodeIcon(const QString& nodeKey, NRegularIconType::Icon icon);
    bool setNodeIcon(const QString& nodeKey, NFilledIconType::Icon icon);
    NRegularIconType::Icon getNodeIcon(const QString& nodeKey) const;
    NFilledIconType::Icon getNodeFilledIcon(const QString& nodeKey) const;
    bool setNodeEnabled(const QString& nodeKey, bool enabled);
    bool isNodeEnabled(const QString& nodeKey) const;
    bool setNodeVisible(const QString& nodeKey, bool visible);
    bool isNodeVisible(const QString& nodeKey) const;

    void setSearchVisible(bool visible);
    bool isSearchVisible() const;

    NNavigationRouterType::NavigationRouteType navigateTo(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType replaceRoute(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType navigateBack(const QVariantMap& params = {});
    void setDisplayMode(NNavigationType::NavigationDisplayMode displayMode, bool isAnimation = true);
    NNavigationRouter* router() const;
    NNavigationType::NavigationDisplayMode displayMode() const;

  signals:
    void animationEnabledChanged(bool enabled);
    void panePositionChanged(NNavigationType::NavigationPanePosition position);
    void itemInvoked(NNavigationType::NavigationNodeType nodeType, QString nodeKey);
    void selectionChanged(QString nodeKey);
    void navigationNodeAdded(NNavigationType::NavigationNodeType nodeType, QString nodeKey, QWidget* page);
    void navigationNodeRemoved(NNavigationType::NavigationNodeType nodeType, QString nodeKey);
    void navigationNodeMoved(NNavigationType::NavigationNodeType nodeType, QString nodeKey, QString parentKey, int index);
    void displayModeChanged(NNavigationType::NavigationDisplayMode displayMode);
    void paneToggleRequested();

  protected:
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

};

#endif // NNAVIGATIONBAR_H
