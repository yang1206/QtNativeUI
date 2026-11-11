#ifndef NNAVIGATIONROUTER_H
#define NNAVIGATIONROUTER_H

#include <QObject>
#include <QMap>
#include <QPointer>
#include <QQueue>
#include <QVariantMap>

#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"

class NPageComponent;
class QWidget;
class NNavigationBar;
class NNavigationBarPrivate;
class NNavigationViewPrivate;

class QTNATIVEUI_EXPORT NNavigationRouter : public QObject {
    Q_OBJECT

  public:
    explicit NNavigationRouter(QObject* parent = nullptr);
    ~NNavigationRouter() override;

  Q_SIGNALS:
    void navigationStateChanged(bool state);
    void routeChanged(const QString& pageKey, const QVariantMap& params);
    void routeBack(const QString& fromPageKey, const QString& toPageKey, const QVariantMap& params);

  public:
    // 设置最大历史记录数
    void setMaxHistorySize(int size);
    int  maxHistorySize() const;
    // 导航到指定页面
    NNavigationRouterType::NavigationRouteType navigateTo(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType replaceRoute(const QString& pageKey, const QVariantMap& params = {});
    // 返回上一页
    NNavigationRouterType::NavigationRouteType navigateBack(const QVariantMap& params = {});
    // 清除路由历史
    void clearHistory();

    // 获取当前路由信息
    QString     currentRouteKey() const;
    QVariantMap currentRouteParams() const;

    // 获取历史记录数量
    int historyCount() const;

    bool registerPage(const QString& pageKey, QWidget* page);
    void unregisterPage(const QString& pageKey);
    void unregisterPages(const QStringList& pageKeys);
    bool containsPage(const QString& pageKey) const;

  private:
    friend class NNavigationBar;
    friend class NNavigationBarPrivate;
    friend class NNavigationViewPrivate;
    friend class NPageComponent;

    struct RouteInfo {
        QString pageKey;
        QVariantMap params;
    };
    struct PageEntry {
        QPointer<QWidget> page;
        QMetaObject::Connection destroyed;
    };
    Q_SIGNAL void routeCommitted(const QString& pageKey, const QVariantMap& params, bool back);
    static NNavigationRouter* pageRouter(const QWidget* page);

    int               m_maxHistorySize;
    QQueue<RouteInfo> m_history;
    RouteInfo         m_currentRoute;
    QMap<QString, PageEntry> m_pages;
    bool m_isNavigating{false};
    bool m_managed{false};

    bool attachPage(const QString& pageKey, QWidget* page);
    void detachPages(const QStringList& pageKeys);
    bool executePageLifecycle(const QString& pageKey, const QVariantMap& params);
    NNavigationRouterType::NavigationRouteType navigateToImpl(const QString& pageKey, const QVariantMap& params, bool recordHistory);
    NNavigationRouterType::NavigationRouteType commitRoute(RouteInfo route, bool back, const QString& fromKey = {});
};

#endif // NNAVIGATIONROUTER_H
