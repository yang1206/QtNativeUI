#include "QtNativeUI/NNavigationView.h"
#include "../private/nnavigationview_p.h"
#include "QtNativeUI/NNavigationBar.h"
#include "QtNativeUI/NStackedWidget.h"

#include <QResizeEvent>
#include "nnavigationanimation_p.h"

#include "QtNativeUI/NNavigationRouter.h"

NNavigationView::NNavigationView(QWidget* parent) : QWidget(parent), d_ptr(new NNavigationViewPrivate()) {
    Q_D(NNavigationView);
    d->q_ptr = this;
    d->setupUI();
    connect(d->_navigationBar, &NNavigationBar::itemInvoked, this, &NNavigationView::itemInvoked);
    connect(d->_navigationBar, &NNavigationBar::selectionChanged, this, &NNavigationView::selectionChanged);
    connect(d->_navigationBar, &NNavigationBar::navigationNodeMoved, this, &NNavigationView::navigationNodeMoved);

    setMinimumWidth(300);
    setMinimumHeight(200);

    NNavigationRouter* router = d->_navigationBar->router();
    connect(router, &NNavigationRouter::routeChanged, this, &NNavigationView::routeChanged);
    connect(router, &NNavigationRouter::routeBack, this, &NNavigationView::routeBack);
    connect(router, &NNavigationRouter::navigationStateChanged, this, &NNavigationView::navigationStateChanged);
}

NNavigationView::~NNavigationView() {}

void NNavigationView::setPanePosition(NNavigationType::NavigationPanePosition position) {
    Q_D(NNavigationView);
    QPointer<NNavigationView> self(this);
    if ((position != NNavigationType::LeftPane && position != NNavigationType::TopPane) || d->_panePosition == position) return;
    const bool wasOpen = isPaneOpen();
    d->_panePosition = position;
    d->updateLayout();
    if (!self) return;
    if (wasOpen != isPaneOpen()) emit paneOpenChanged(isPaneOpen());
    if (!self) return;
    emit panePositionChanged(position);
}
NNavigationType::NavigationPanePosition NNavigationView::panePosition() const { return d_ptr->_panePosition; }

void NNavigationView::setExpandedPaneWidth(int width) {
    d_ptr->_navigationBar->setExpandedPaneWidth(width);
    d_ptr->updateLayout();
}
int NNavigationView::expandedPaneWidth() const { return d_ptr->_navigationBar->expandedPaneWidth(); }
void NNavigationView::setCompactPaneWidth(int width) {
    d_ptr->_navigationBar->setCompactPaneWidth(width);
    d_ptr->updateLayout();
}
int NNavigationView::compactPaneWidth() const { return d_ptr->_navigationBar->compactPaneWidth(); }
void NNavigationView::setCompactModeThresholdWidth(int width) {
    Q_D(NNavigationView);
    width = qMax(0, width);
    if (d->_compactModeThresholdWidth == width) return;
    d->_compactModeThresholdWidth = width;
    d->_expandedModeThresholdWidth = qMax(d->_expandedModeThresholdWidth, width);
    d->handleNavigationDisplayMode();
}
int NNavigationView::compactModeThresholdWidth() const { return d_ptr->_compactModeThresholdWidth; }
void NNavigationView::setExpandedModeThresholdWidth(int width) {
    Q_D(NNavigationView);
    width = qMax(0, width);
    if (d->_expandedModeThresholdWidth == width) return;
    d->_expandedModeThresholdWidth = width;
    d->_compactModeThresholdWidth = qMin(d->_compactModeThresholdWidth, width);
    d->handleNavigationDisplayMode();
}
int NNavigationView::expandedModeThresholdWidth() const { return d_ptr->_expandedModeThresholdWidth; }

void NNavigationView::setBackButtonVisible(bool visible) { d_ptr->_navigationBar->setBackButtonVisible(visible); }
bool NNavigationView::isBackButtonVisible() const { return d_ptr->_navigationBar->isBackButtonVisible(); }

NNavigationType::NodeOperateReturnType NNavigationView::addExpanderNode(QString title, QWidget* page, QString& key, NRegularIconType::Icon icon) {
    return d_ptr->_navigationBar->addExpanderNode(title, page, key, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addExpanderNode(QString title, QWidget* page, QString& key, QString parentKey, NRegularIconType::Icon icon) {
    return d_ptr->_navigationBar->addExpanderNode(title, page, key, parentKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addExpanderNode(QString title, QWidget* page, QString& key, NFilledIconType::Icon icon) {
    return d_ptr->_navigationBar->addExpanderNode(title, page, key, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addExpanderNode(QString title, QWidget* page, QString& key, QString parentKey, NFilledIconType::Icon icon) {
    return d_ptr->_navigationBar->addExpanderNode(title, page, key, parentKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addActionNode(QString title, QString& key, NRegularIconType::Icon icon) {
    return d_ptr->_navigationBar->addActionNode(title, key, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addActionNode(QString title, QString& key, QString targetExpanderKey, NRegularIconType::Icon icon) {
    return d_ptr->_navigationBar->addActionNode(title, key, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addActionNode(QString title, QString& key, NFilledIconType::Icon icon) {
    return d_ptr->_navigationBar->addActionNode(title, key, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addActionNode(QString title, QString& key, QString targetExpanderKey, NFilledIconType::Icon icon) {
    return d_ptr->_navigationBar->addActionNode(title, key, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addSeparatorNode(QString& key, QString parentKey) {
    return d_ptr->_navigationBar->addSeparatorNode(key, parentKey);
}

NNavigationType::NodeOperateReturnType NNavigationView::addHeaderNode(QString title, QString& key, QString parentKey) {
    return d_ptr->_navigationBar->addHeaderNode(title, key, parentKey);
}

void NNavigationView::setHeaderWidget(QWidget* widget) {
    Q_D(NNavigationView);
    d->_navigationBar->setHeaderWidget(widget);
}

QWidget* NNavigationView::headerWidget() const {
    Q_D(const NNavigationView);
    return d->_navigationBar->headerWidget();
}

bool NNavigationView::setNodeTitle(const QString& key, const QString& title) {
    return d_ptr->_navigationBar->setNodeTitle(key, title);
}

NNavigationType::NodeOperateReturnType NNavigationView::moveNavigationNode(QString nodeKey, int index) {
    return d_ptr->_navigationBar->moveNavigationNode(nodeKey, index);
}

NNavigationType::NodeOperateReturnType NNavigationView::moveNavigationNode(QString nodeKey, QString targetExpanderKey, int index) {
    return d_ptr->_navigationBar->moveNavigationNode(nodeKey, targetExpanderKey, index);
}

int NNavigationView::getNodeIndex(const QString& nodeKey) const {
    return d_ptr->_navigationBar->getNodeIndex(nodeKey);
}

QString NNavigationView::getNodeParentKey(const QString& nodeKey) const {
    return d_ptr->_navigationBar->getNodeParentKey(nodeKey);
}

QString NNavigationView::getNodeTitle(const QString& key) const {
    return d_ptr->_navigationBar->getNodeTitle(key);
}

bool NNavigationView::setNodeIcon(const QString& key, NRegularIconType::Icon icon) {
    return d_ptr->_navigationBar->setNodeIcon(key, icon);
}

bool NNavigationView::setNodeIcon(const QString& key, NFilledIconType::Icon icon) {
    return d_ptr->_navigationBar->setNodeIcon(key, icon);
}

NRegularIconType::Icon NNavigationView::getNodeIcon(const QString& key) const {
    return d_ptr->_navigationBar->getNodeIcon(key);
}

NFilledIconType::Icon NNavigationView::getNodeFilledIcon(const QString& key) const {
    return d_ptr->_navigationBar->getNodeFilledIcon(key);
}

bool NNavigationView::setNodeEnabled(const QString& key, bool enabled) {
    return d_ptr->_navigationBar->setNodeEnabled(key, enabled);
}

bool NNavigationView::isNodeEnabled(const QString& key) const {
    return d_ptr->_navigationBar->isNodeEnabled(key);
}

bool NNavigationView::setNodeVisible(const QString& key, bool visible) {
    return d_ptr->_navigationBar->setNodeVisible(key, visible);
}

bool NNavigationView::isNodeVisible(const QString& key) const {
    return d_ptr->_navigationBar->isNodeVisible(key);
}

void NNavigationView::setSearchVisible(bool visible) {
    Q_D(const NNavigationView);
    d->_navigationBar->setSearchVisible(visible);
}

bool NNavigationView::isSearchVisible() const {
    Q_D(const NNavigationView);
    return d->_navigationBar->isSearchVisible();
}

NNavigationType::NodeOperateReturnType
NNavigationView::addExpanderNode(QString expanderTitle, QString& expanderKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addExpanderNode(expanderTitle, expanderKey, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addExpanderNode(QString expanderTitle, QString& expanderKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addExpanderNode(expanderTitle, expanderKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addExpanderNode(QString                expanderTitle,
                                                                        QString&               expanderKey,
                                                                        QString                targetExpanderKey,
                                                                        NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addExpanderNode(expanderTitle, expanderKey, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addExpanderNode(QString               expanderTitle,
                                                                        QString&              expanderKey,
                                                                        QString               targetExpanderKey,
                                                                        NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addExpanderNode(expanderTitle, expanderKey, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageNode(QString pageTitle, QWidget* page, NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageNode(QString pageTitle, QWidget* page, NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageNode(QString pageTitle, QWidget* page, int keyPoints, NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageNode(QString pageTitle, QWidget* page, int keyPoints, NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addPageNode(QString                pageTitle,
                                                                    QWidget*               page,
                                                                    QString                targetExpanderKey,
                                                                    int                    keyPoints,
                                                                    NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, targetExpanderKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addPageNode(QString               pageTitle,
                                                                    QWidget*              page,
                                                                    QString               targetExpanderKey,
                                                                    int                   keyPoints,
                                                                    NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageNode(pageTitle, page, targetExpanderKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addFooterNode(footerTitle, footerKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addFooterNode(footerTitle, footerKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addFooterNode(QString                footerTitle,
                                                                      QWidget*               page,
                                                                      QString&               footerKey,
                                                                      int                    keyPoints,
                                                                      NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addFooterNode(footerTitle, page, footerKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addFooterNode(QString               footerTitle,
                                                                      QWidget*              page,
                                                                      QString&              footerKey,
                                                                      int                   keyPoints,
                                                                      NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addFooterNode(footerTitle, page, footerKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addPageComponent(NPageComponent*        page,
                                                                         NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageComponent(page, icon);
}

NNavigationType::NodeOperateReturnType NNavigationView::addPageComponent(NPageComponent*       page,
                                                                         NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageComponent(page, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageComponent(NPageComponent* page, QString targetExpanderKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageComponent(page, targetExpanderKey, icon);
}

NNavigationType::NodeOperateReturnType
NNavigationView::addPageComponent(NPageComponent* page, QString targetExpanderKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationView);
    return d->_navigationBar->addPageComponent(page, targetExpanderKey, icon);
}

bool NNavigationView::getNavigationNodeIsExpanded(QString expanderKey) const {
    Q_D(const NNavigationView);
    return d->_navigationBar->getNavigationNodeIsExpanded(expanderKey);
}

void NNavigationView::expandNavigationNode(QString expanderKey) {
    Q_D(NNavigationView);
    d->_navigationBar->expandNavigationNode(expanderKey);
}

void NNavigationView::collapseNavigationNode(QString expanderKey) {
    Q_D(NNavigationView);
    d->_navigationBar->collapseNavigationNode(expanderKey);
}

void NNavigationView::removeNavigationNode(QString nodeKey) {
    Q_D(NNavigationView);
    d->_navigationBar->removeNavigationNode(nodeKey);
}

void NNavigationView::setNodeKeyPoints(QString nodeKey, int keyPoints) {
    Q_D(NNavigationView);
    d->_navigationBar->setNodeKeyPoints(nodeKey, keyPoints);
}

int NNavigationView::getNodeKeyPoints(QString nodeKey) const {
    Q_D(const NNavigationView);
    return d->_navigationBar->getNodeKeyPoints(nodeKey);
}

NNavigationRouterType::NavigationRouteType NNavigationView::navigateTo(const QString& pageKey, const QVariantMap& params) {
    return router()->navigateTo(pageKey, params);
}

NNavigationRouterType::NavigationRouteType NNavigationView::replaceRoute(const QString& pageKey, const QVariantMap& params) {
    return router()->replaceRoute(pageKey, params);
}

NNavigationRouterType::NavigationRouteType NNavigationView::navigateBack(const QVariantMap& params) {
    return router()->navigateBack(params);
}

QString NNavigationView::currentRouteKey() const { return router()->currentRouteKey(); }

QVariantMap NNavigationView::currentRouteParams() const {
    return router()->currentRouteParams();
}

int NNavigationView::historyCount() const { return router()->historyCount(); }

void NNavigationView::clearNavigationHistory() { router()->clearHistory(); }

bool NNavigationView::hasNavigationHistory() const { return router()->historyCount() > 0; }

NNavigationRouter* NNavigationView::router() const { return d_ptr->_navigationBar->router(); }

NNavigationType::NavigationDisplayMode NNavigationView::effectiveDisplayMode() const { return d_ptr->_effectiveDisplayMode; }

bool NNavigationView::isPaneOpen() const { return d_ptr->_panePosition == NNavigationType::LeftPane && d_ptr->_isPaneOpen; }

void NNavigationView::setPaneOpen(bool open) {
    Q_D(NNavigationView);
    if (d->_panePosition == NNavigationType::TopPane) return;
    if (d->_isPaneOpen == open) return;
    d->_isPaneOpen = open;
    d->updateLayout();
    emit paneOpenChanged(open);
}

void NNavigationView::setNavigationBarVisible(bool visible) {
    Q_D(NNavigationView);
    d->_isNavigationBarVisible = visible;
    d->_navigationBar->setVisible(visible);
    d->updateLayout();
}

bool NNavigationView::isNavigationBarVisible() const {
    Q_D(const NNavigationView);
    return d->_isNavigationBarVisible;
}

void NNavigationView::setAnimationEnabled(bool enabled) {
    Q_D(NNavigationView);
    d->_navigationBar->setAnimationEnabled(enabled);
}

bool NNavigationView::isAnimationEnabled() const {
    Q_D(const NNavigationView);
    return d->_navigationBar->isAnimationEnabled();
}

void NNavigationView::setPageTransitionDuration(int duration) {
    Q_D(NNavigationView);
    d->_pageTransitionDuration = qMax(0, duration);
}

int NNavigationView::pageTransitionDuration() const {
    Q_D(const NNavigationView);
    return d->_pageTransitionDuration;
}

QWidget* NNavigationView::currentWidget() const {
    Q_D(const NNavigationView);
    return d->_currentPage;
}

int NNavigationView::currentIndex() const {
    Q_D(const NNavigationView);
    return d->_currentPageIndex;
}

int NNavigationView::count() const {
    Q_D(const NNavigationView);
    return d->_stackedWidget->count();
}

NNavigationType::NavigationDisplayMode NNavigationView::getDisplayMode() const {
    Q_D(const NNavigationView);
    return d->_pDisplayMode;
}

void NNavigationView::setDisplayMode(NNavigationType::NavigationDisplayMode mode) {
    Q_D(NNavigationView);
    QPointer<NNavigationView> self(this);
    if (d->_pDisplayMode != mode) {
        d->setDisplayMode(mode);
        if (!self) return;
        emit pDisplayModeChanged();
    }
}

NNavigationType::PageTransitionType NNavigationView::getPageTransitionType() const {
    Q_D(const NNavigationView);
    return d->_pPageTransitionType;
}

void NNavigationView::setPageTransitionType(NNavigationType::PageTransitionType type) {
    Q_D(NNavigationView);
    if (d->_pPageTransitionType != type) {
        d->_pPageTransitionType = type;
        emit pPageTransitionTypeChanged();
    }
}

void NNavigationView::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    Q_D(NNavigationView);
    if (event->type() == QEvent::StyleChange && d->_navigationBar && d->_stackedWidget) {
        d->_navigationBar->setAnimationEnabled(isAnimationEnabled());
        if (!NNavigationAnimation::isEnabled(d->_navigationBar, isAnimationEnabled()))
            d->_stackedWidget->doPageSwitch(NNavigationType::NoTransition, d->_stackedWidget->currentIndex(), false, 0);
    }
}

void NNavigationView::resizeEvent(QResizeEvent* event) {
    Q_D(NNavigationView);
    QWidget::resizeEvent(event);

    d->handleNavigationDisplayMode();
}
