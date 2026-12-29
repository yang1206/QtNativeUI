#ifndef NNAVIGATIONSTYLE_H
#define NNAVIGATIONSTYLE_H

#include <QPersistentModelIndex>
#include <QPointer>
#include "nnavigationnode_p.h"
#include "nnavigationtreeview_p.h"
#include <QProxyStyle>
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"

class NNavigationNode;
class NNavigationTreeView;
class QPropertyAnimation;
class NSelectionIndicatorSession;

class NNavigationStyle : public QProxyStyle {
    Q_OBJECT
    Q_PROPERTY_CREATE(qreal, Rotate)
    Q_PROPERTY_CREATE(int, ItemHeight)
    Q_PRIVATE_CREATE(QPointer<NNavigationTreeView>, NavigationView)
    Q_PRIVATE_CREATE(QPersistentModelIndex, PressIndex)

  public:
    explicit NNavigationStyle(QStyle* style = nullptr);
    ~NNavigationStyle();

    int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                  QStyleHintReturn* result = nullptr) const override;

    void drawPrimitive(PrimitiveElement    element,
                       const QStyleOption* option,
                       QPainter*           painter,
                       const QWidget*      widget = nullptr) const override;

    void drawControl(ControlElement      element,
                     const QStyleOption* option,
                     QPainter*           painter,
                     const QWidget*      widget = nullptr) const override;

    QSize sizeFromContents(ContentsType        type,
                           const QStyleOption* option,
                           const QSize&        size,
                           const QWidget*      widget) const override;

    void navigationNodeStateChange(QVariantMap data);
    void setAnimationEnabled(bool enabled);
    void setPaneExpansionProgress(qreal progress, int compactIconAreaWidth) {
        _paneExpansionProgress = progress;
        _compactIconAreaWidth = compactIconAreaWidth;
    }

  private:
    NThemeType::ThemeMode _themeMode{NThemeType::Light};
    bool _animationEnabled{true};
    qreal _paneExpansionProgress{1.0};
    int _compactIconAreaWidth{42};
    int                   _leftPadding{11};
    int                   _iconAreaWidth{40};
    int                   _textRightSpacing{3};
    int                   _indicatorIconAreaWidth{34};
    QPointer<NNavigationNode> _expandAnimationTargetNode{nullptr};
    QPropertyAnimation*   _expandAnimation{nullptr};
    NSelectionIndicatorSession* _selectionIndicator{nullptr};
};

#endif // NNAVIGATIONSTYLE_H
