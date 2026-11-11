#ifndef NNAVIGATIONVIEW_H
#define NNAVIGATIONVIEW_H

#include <QWidget>

#include "NIconEnums.h"
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"

class NPageComponent;
class NNavigationViewPrivate;
class NNavigationRouter;
class QWidget;

class QTNATIVEUI_EXPORT NNavigationView : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool animationEnabled READ isAnimationEnabled WRITE setAnimationEnabled NOTIFY animationEnabledChanged)
    Q_Q_CREATE(NNavigationView)
    Q_PROPERTY_CREATE_Q_H(NNavigationType::NavigationDisplayMode, DisplayMode)
    Q_PROPERTY_CREATE_Q_H(NNavigationType::PageTransitionType, PageTransitionType)

  public:
    explicit NNavigationView(QWidget* parent = nullptr);
    ~NNavigationView();

    // 导航栏相关方法
    void     setHeaderWidget(QWidget* widget);
    QWidget* headerWidget() const;

    void setSearchVisible(bool visible);
    bool isSearchVisible() const;

    void setBackButtonVisible(bool visible);
    bool isBackButtonVisible() const;

    void setPanePosition(NNavigationType::NavigationPanePosition position);
    NNavigationType::NavigationPanePosition panePosition() const;

    void setExpandedPaneWidth(int width);
    int expandedPaneWidth() const;
    void setCompactPaneWidth(int width);
    int compactPaneWidth() const;
    void setCompactModeThresholdWidth(int width);
    int compactModeThresholdWidth() const;
    void setExpandedModeThresholdWidth(int width);
    int expandedModeThresholdWidth() const;

    // 导航节点操作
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
    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addExpanderNode(QString                expanderTitle,
                                                           QString&               expanderKey,
                                                           QString                targetExpanderKey,
                                                           NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addExpanderNode(QString expanderTitle, QString& expanderKey, QString targetExpanderKey, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageNode(QString pageTitle, QWidget* page, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addPageNode(QString pageTitle, QWidget* page, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, int keyPoints, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, int keyPoints, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addPageNode(QString                pageTitle,
                                                       QWidget*               page,
                                                       QString                targetExpanderKey,
                                                       int                    keyPoints,
                                                       NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, int keyPoints, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QWidget* page, QString& footerKey, int keyPoints, NRegularIconType::Icon icon);
    NNavigationType::NodeOperateReturnType
    addFooterNode(QString footerTitle, QWidget* page, QString& footerKey, int keyPoints, NFilledIconType::Icon icon);

    NNavigationType::NodeOperateReturnType addPageComponent(NPageComponent*        page,
                                                            NRegularIconType::Icon icon = NRegularIconType::None);
    NNavigationType::NodeOperateReturnType addPageComponent(NPageComponent* page, NFilledIconType::Icon icon);
    NNavigationType::NodeOperateReturnType addPageComponent(NPageComponent*        page,
                                                            QString                targetExpanderKey,
                                                            NRegularIconType::Icon icon = NRegularIconType::None);
    NNavigationType::NodeOperateReturnType
    addPageComponent(NPageComponent* page, QString targetExpanderKey, NFilledIconType::Icon icon);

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

    void setNavigationBarVisible(bool visible);
    bool isNavigationBarVisible() const;

    // 路由系统方法
    NNavigationRouterType::NavigationRouteType navigateTo(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType replaceRoute(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType navigateBack(const QVariantMap& params = {});
    QString     currentRouteKey() const;
    QVariantMap currentRouteParams() const;
    int         historyCount() const;
    void        clearNavigationHistory();
    bool        hasNavigationHistory() const;
    NNavigationRouter* router() const;

    // 显示模式是布局策略，面板打开状态可独立控制。
    NNavigationType::NavigationDisplayMode effectiveDisplayMode() const;
    void setPaneOpen(bool open);
    bool isPaneOpen() const;

    // 动画设置
    void setAnimationEnabled(bool enabled);
    bool isAnimationEnabled() const;
    void setPageTransitionDuration(int duration);
    int  pageTransitionDuration() const;

    // 当前页面
    QWidget* currentWidget() const;
    int      currentIndex() const;
    int      count() const;

  signals:
    void animationEnabledChanged(bool enabled);
    void panePositionChanged(NNavigationType::NavigationPanePosition position);
    void itemInvoked(NNavigationType::NavigationNodeType nodeType, QString nodeKey);
    void selectionChanged(QString nodeKey);
    void navigationNodeAdded(NNavigationType::NavigationNodeType nodeType, QString nodeKey, QWidget* page);
    void navigationNodeRemoved(NNavigationType::NavigationNodeType nodeType, QString nodeKey);
    void navigationNodeMoved(NNavigationType::NavigationNodeType nodeType, QString nodeKey, QString parentKey, int index);
    void displayModeChanged(NNavigationType::NavigationDisplayMode displayMode);
    void currentChanged(int index);
    void routeChanged(const QString& pageKey, const QVariantMap& params);
    void routeBack(const QString& fromPageKey, const QString& toPageKey, const QVariantMap& params);
    void navigationStateChanged(bool hasHistory);
    void paneOpenChanged(bool open);

  protected:
    void changeEvent(QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
};

#endif // NNAVIGATIONVIEW_H
