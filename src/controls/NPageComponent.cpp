#include "QtNativeUI/NPageComponent.h"

#include "QtNativeUI/NNavigationRouter.h"

NPageComponent::NPageComponent(QWidget* parent) : QWidget(parent) {}

NPageComponent::~NPageComponent() {}

void NPageComponent::onRouteEnter(const QVariantMap& params) {
    // 默认实现为空，子类可以重写
    Q_UNUSED(params);
}

void NPageComponent::onRouteLeave(QVariantMap& outParams) {
    // 默认实现为空，子类可以重写
    Q_UNUSED(outParams);
}

bool NPageComponent::beforeRouteEnter(const QVariantMap& params) {
    // 默认允许导航
    Q_UNUSED(params);
    return true;
}

bool NPageComponent::beforeRouteLeave(QVariantMap& outParams) {
    // 默认允许导航
    Q_UNUSED(outParams);
    return true;
}

QString NPageComponent::routeKey() const { return _routeKey; }

NNavigationRouter* NPageComponent::router() const { return NNavigationRouter::pageRouter(this); }

NNavigationRouterType::NavigationRouteType NPageComponent::navigateTo(const QString& pageKey, const QVariantMap& params) {
    auto* owner = router();
    return owner ? owner->navigateTo(pageKey, params) : NNavigationRouterType::ObjectInvalid;
}

NNavigationRouterType::NavigationRouteType NPageComponent::replaceRoute(const QString& pageKey, const QVariantMap& params) {
    auto* owner = router();
    return owner ? owner->replaceRoute(pageKey, params) : NNavigationRouterType::ObjectInvalid;
}

QString NPageComponent::pageTitle() const { return m_pageTitle; }

void NPageComponent::setPageTitle(const QString& title) { m_pageTitle = title; }

NNavigationRouterType::NavigationRouteType NPageComponent::navigateBack(const QVariantMap& params) {
    auto* owner = router();
    return owner ? owner->navigateBack(params) : NNavigationRouterType::ObjectInvalid;
}
