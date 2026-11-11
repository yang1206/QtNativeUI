#ifndef NNAVIGATIONTOPBAR_P_H
#define NNAVIGATIONTOPBAR_P_H

#include <QHash>
#include <QPointer>
#include <QWidget>

class NNavigationNode;
class NNavigationModel;
class NNavigationFooterModel;
class NNavigationTopItem;
class NNavigationTopIndicator;
class NSelectionIndicatorSession;
class QAbstractButton;

class NNavigationTopBar : public QWidget {
    Q_OBJECT
  public:
    NNavigationTopBar(NNavigationModel* model, NNavigationFooterModel* footer, QWidget* parent);
    void refresh();
    void setActive(bool active);
    void setAnimationEnabled(bool enabled);
    QList<QAbstractButton*> accessibleItems() const;
    void notifyMenuStateChange(const QString& key, bool overflow);
    void setSelectedKey(const QString& key);
    QPoint menuAnchor(const QString& key) const;
    QSize minimumSizeHint() const override { return QSize(40, 40); }

  signals:
    void itemTriggered(QString key, bool openChildren);
    void overflowRequested(QStringList keys, QPoint anchor);

  protected:
    void resizeEvent(QResizeEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    NNavigationModel* _model;
    NNavigationFooterModel* _footer;
    QHash<QString, NNavigationTopItem*> _items;
    QList<NNavigationTopItem*> _mainItems, _footerItems, _focusItems;
    NNavigationTopItem* _more;
    NNavigationTopIndicator* _indicator;
    NSelectionIndicatorSession* _selectionIndicator;
    QPointer<NNavigationTopItem> _indicatorTarget;
    QRectF _indicatorEnd;
    QStringList _overflowKeys;
    QString _selectedKey;
    bool _refreshPending{false};
    bool _active{false};
    bool _animationEnabled{true};
    bool _settleIndicator{false};
    void scheduleRefresh();
    void layoutItems(bool settleIndicator = false);
    void updateSelection(bool animate, bool settleIndicator = false);
};

#endif
