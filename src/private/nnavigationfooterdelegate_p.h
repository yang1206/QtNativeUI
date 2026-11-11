#ifndef NNavigationFooterDelegate_H
#define NNavigationFooterDelegate_H

#include <QPersistentModelIndex>
#include <QPointer>
#include "nnavigationnode_p.h"
#include <QStyledItemDelegate>
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/stdafx.h"
#include "nbaselistview.h"

class NNavigationNode;
class NSelectionIndicatorSession;

class NNavigationFooterDelegate : public QStyledItemDelegate {
    Q_OBJECT
    Q_PRIVATE_CREATE(QPointer<NBaseListView>, ListView)
    Q_PRIVATE_CREATE(QPersistentModelIndex, PressIndex)

  public:
    explicit NNavigationFooterDelegate(QObject* parent = nullptr);
    ~NNavigationFooterDelegate();

    void navigationNodeStateChange(QVariantMap data);
    void setAnimationEnabled(bool enabled);
    void setPaneExpansionProgress(qreal progress, int compactIconAreaWidth) {
        _paneExpansionProgress = progress;
        _compactIconAreaWidth = compactIconAreaWidth;
        if (_pListView) _pListView->viewport()->update();
    }

  protected:
    void  paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;

  private:
    int                   _leftPadding{11};
    bool _animationEnabled{true};
    int                   _iconAreaWidth{40};
    int                   _textRightSpacing{3};
    int                   _indicatorIconAreaWidth{24};
    qreal _paneExpansionProgress{1.0};
    int _compactIconAreaWidth{42};
    NThemeType::ThemeMode _themeMode{NThemeType::Light};
    NSelectionIndicatorSession* _selectionIndicator{nullptr};
};

#endif // NNavigationFooterDelegate_H
