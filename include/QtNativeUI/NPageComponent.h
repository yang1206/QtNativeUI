#ifndef NPAGECOMPONENT_H
#define NPAGECOMPONENT_H

#include <QVariantMap>
#include <QWidget>
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"

class NNavigationRouter;

class QTNATIVEUI_EXPORT NPageComponent : public QWidget {
    Q_OBJECT
  public:
    explicit NPageComponent(QWidget* parent = nullptr);
    virtual ~NPageComponent();

    // 路由生命周期方法
    virtual void onRouteEnter(const QVariantMap& params);
    virtual void onRouteLeave(QVariantMap& outParams);

    // 路由守卫方法
    virtual bool beforeRouteEnter(const QVariantMap& params);
    virtual bool beforeRouteLeave(QVariantMap& outParams);

    // 页面注册后由所属路由分配键值。
    QString routeKey() const;
    NNavigationRouter* router() const;

    // 导航方法
    NNavigationRouterType::NavigationRouteType navigateTo(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType replaceRoute(const QString& pageKey, const QVariantMap& params = {});
    NNavigationRouterType::NavigationRouteType navigateBack(const QVariantMap& params = {});

    QString pageTitle() const;
    void    setPageTitle(const QString& title);
  private:
    friend class NNavigationRouter;
    QString _routeKey;
    QString m_pageTitle;
};

#endif // NPAGECOMPONENT_H
