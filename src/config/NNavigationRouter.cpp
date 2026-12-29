#include "QtNativeUI/NNavigationRouter.h"

#include <QHash>
#include <QScopeGuard>
#include <algorithm>
#include "QtNativeUI/NPageComponent.h"

namespace {
// Ownership is indexed by the page object; route keys are local to each router.
QHash<const QWidget*, QPointer<NNavigationRouter>> pageOwners;
}

NNavigationRouter::NNavigationRouter(QObject* parent) : QObject(parent), m_maxHistorySize(25) {}

NNavigationRouter::~NNavigationRouter() {
    for (const auto& entry : m_pages) {
        if (!entry.page) continue;
        pageOwners.remove(entry.page);
        if (auto* component = qobject_cast<NPageComponent*>(entry.page.data())) component->_routeKey.clear();
    }
}

NNavigationRouter* NNavigationRouter::pageRouter(const QWidget* page) { return pageOwners.value(page); }

void NNavigationRouter::setMaxHistorySize(int size) {
    if (size <= 0) return;
    m_maxHistorySize = size;
    while (m_history.size() > size) m_history.dequeue();
}

int NNavigationRouter::maxHistorySize() const { return m_maxHistorySize; }

bool NNavigationRouter::registerPage(const QString& pageKey, QWidget* page) {
    return !m_managed && attachPage(pageKey, page);
}

bool NNavigationRouter::attachPage(const QString& pageKey, QWidget* page) {
    if (pageKey.isEmpty() || !page || m_pages.contains(pageKey) || pageRouter(page)) return false;
    pageOwners.insert(page, this);
    auto destroyed = connect(page, &QObject::destroyed, this, [this, pageKey, page] {
        pageOwners.remove(page);
        detachPages({pageKey});
    });
    m_pages.insert(pageKey, {page, destroyed});
    if (auto* component = qobject_cast<NPageComponent*>(page)) component->_routeKey = pageKey;
    return true;
}

bool NNavigationRouter::containsPage(const QString& pageKey) const { return !m_pages.value(pageKey).page.isNull(); }

void NNavigationRouter::unregisterPage(const QString& pageKey) { unregisterPages({pageKey}); }

void NNavigationRouter::unregisterPages(const QStringList& keys) {
    if (!m_managed) detachPages(keys);
}

void NNavigationRouter::detachPages(const QStringList& keys) {
    QPointer<NNavigationRouter> self(this);
    const bool wasNavigating = m_isNavigating;
    m_isNavigating = true;
    const auto navigating = qScopeGuard([self, wasNavigating] { if (self) self->m_isNavigating = wasNavigating; });
    bool removed = false;
    for (const auto& key : keys) {
        auto it = m_pages.find(key);
        if (it == m_pages.end()) continue;
        const auto entry = it.value();
        disconnect(entry.destroyed);
        if (entry.page) {
            pageOwners.remove(entry.page);
            if (auto* component = qobject_cast<NPageComponent*>(entry.page.data())) component->_routeKey.clear();
        }
        m_pages.erase(it);
        removed = true;
    }
    if (!removed) return;
    const auto expired = [this](const RouteInfo& route) { return !containsPage(route.pageKey); };
    m_history.erase(std::remove_if(m_history.begin(), m_history.end(), expired), m_history.end());
    if (!m_currentRoute.pageKey.isEmpty() && !containsPage(m_currentRoute.pageKey)) {
        m_currentRoute = {};
        emit routeCommitted({}, {}, false);
        if (!self) return;
        emit routeChanged({}, {});
        if (!self) return;
    }
    emit navigationStateChanged(!m_history.isEmpty());
}

NNavigationRouterType::NavigationRouteType NNavigationRouter::navigateTo(const QString& key, const QVariantMap& params) {
    return navigateToImpl(key, params, true);
}

NNavigationRouterType::NavigationRouteType NNavigationRouter::replaceRoute(const QString& key, const QVariantMap& params) {
    return navigateToImpl(key, params, false);
}

NNavigationRouterType::NavigationRouteType NNavigationRouter::navigateToImpl(const QString& pageKey,
                                                                          const QVariantMap& params, bool recordHistory) {
    if (m_isNavigating) return NNavigationRouterType::RouteRejected;
    if (!containsPage(pageKey)) return NNavigationRouterType::PageNotFound;
    if (m_currentRoute.pageKey == pageKey && m_currentRoute.params == params) return NNavigationRouterType::Success;

    QPointer<NNavigationRouter> self(this);
    m_isNavigating = true;
    const auto navigating = qScopeGuard([self] { if (self) self->m_isNavigating = false; });
    QPointer<QWidget> target = m_pages.value(pageKey).page;
    const bool allowed = executePageLifecycle(pageKey, params);
    if (!self || !target || m_pages.value(pageKey).page != target) return NNavigationRouterType::ObjectInvalid;
    if (!allowed) return NNavigationRouterType::RouteRejected;

    if (recordHistory && !m_currentRoute.pageKey.isEmpty() && m_currentRoute.pageKey != pageKey) {
        while (m_history.size() >= m_maxHistorySize) m_history.dequeue();
        m_history.enqueue(m_currentRoute);
    }
    return commitRoute({pageKey, params}, false);
}

NNavigationRouterType::NavigationRouteType NNavigationRouter::navigateBack(const QVariantMap& params) {
    if (m_isNavigating) return NNavigationRouterType::RouteRejected;
    while (!m_history.isEmpty() && !containsPage(m_history.last().pageKey)) m_history.removeLast();
    if (m_history.isEmpty()) return NNavigationRouterType::NoHistory;

    QPointer<NNavigationRouter> self(this);
    m_isNavigating = true;
    const auto navigating = qScopeGuard([self] { if (self) self->m_isNavigating = false; });
    const RouteInfo previous = m_history.last();
    const QString fromKey = m_currentRoute.pageKey;
    QVariantMap merged = previous.params;
    for (auto it = params.cbegin(); it != params.cend(); ++it) merged.insert(it.key(), it.value());
    QPointer<QWidget> target = m_pages.value(previous.pageKey).page;
    const bool allowed = executePageLifecycle(previous.pageKey, merged);
    if (!self || !target || m_pages.value(previous.pageKey).page != target) return NNavigationRouterType::ObjectInvalid;
    if (!allowed) return NNavigationRouterType::RouteRejected;
    for (int i = m_history.size() - 1; i >= 0; --i) {
        if (m_history.at(i).pageKey == previous.pageKey) {
            m_history.removeAt(i);
            break;
        }
    }
    return commitRoute({previous.pageKey, merged}, true, fromKey);
}

NNavigationRouterType::NavigationRouteType NNavigationRouter::commitRoute(RouteInfo route, bool back, const QString& fromKey) {
    QPointer<NNavigationRouter> self(this);
    QPointer<QWidget> target = m_pages.value(route.pageKey).page;
    QPointer<NPageComponent> component = qobject_cast<NPageComponent*>(target.data());
    m_currentRoute = route;
    emit routeCommitted(route.pageKey, route.params, back);
    if (!self || !target || m_currentRoute.pageKey != route.pageKey
        || m_pages.value(route.pageKey).page != target) return NNavigationRouterType::ObjectInvalid;
    emit routeChanged(route.pageKey, route.params);
    if (!self) return NNavigationRouterType::ObjectInvalid;
    if (back) emit routeBack(fromKey, route.pageKey, route.params);
    if (!self) return NNavigationRouterType::ObjectInvalid;
    if (target && m_pages.value(route.pageKey).page == target && component) component->onRouteEnter(route.params);
    if (!self) return NNavigationRouterType::ObjectInvalid;
    emit navigationStateChanged(!m_history.isEmpty());
    return self && target && m_pages.value(route.pageKey).page == target
        ? NNavigationRouterType::Success : NNavigationRouterType::ObjectInvalid;
}

void NNavigationRouter::clearHistory() {
    m_history.clear();
    emit navigationStateChanged(false);
}

QString NNavigationRouter::currentRouteKey() const { return m_currentRoute.pageKey; }
QVariantMap NNavigationRouter::currentRouteParams() const { return m_currentRoute.params; }
int NNavigationRouter::historyCount() const { return m_history.size(); }

bool NNavigationRouter::executePageLifecycle(const QString& pageKey, const QVariantMap& params) {
    QPointer<NNavigationRouter> self(this);
    QPointer<QWidget> target = m_pages.value(pageKey).page;
    QPointer<NPageComponent> from = qobject_cast<NPageComponent*>(m_pages.value(m_currentRoute.pageKey).page.data());
    QPointer<NPageComponent> to = qobject_cast<NPageComponent*>(target.data());
    const auto validTarget = [&] { return self && target && m_pages.value(pageKey).page == target; };
    if (to && !to->beforeRouteEnter(params)) return false;
    if (!validTarget()) return false;
    QVariantMap outParams;
    if (from && pageRouter(from) != this) from.clear();
    if (from && !from->beforeRouteLeave(outParams)) return false;
    if (!validTarget()) return false;
    if (from && pageRouter(from) == this) from->onRouteLeave(outParams);
    return validTarget();
}
