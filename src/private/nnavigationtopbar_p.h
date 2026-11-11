#ifndef NNAVIGATIONTOPBAR_P_H
#define NNAVIGATIONTOPBAR_P_H

#include <QHash>
#include <QPointer>
#include <QWidget>

class NNavigationNode;
class NNavigationModel;
class NNavigationFooterModel;
class NNavigationTopItem;

class NNavigationTopBar : public QWidget {
    Q_OBJECT
  public:
    NNavigationTopBar(NNavigationModel* model, NNavigationFooterModel* footer, QWidget* parent);
    void refresh();
    void setActive(bool active) { _active = active; }
    void setSelectedKey(const QString& key);
    QPoint menuAnchor(const QString& key) const;
    QSize minimumSizeHint() const override { return QSize(40, 40); }

  signals:
    void itemTriggered(QString key, bool openChildren);
    void overflowRequested(QStringList keys, QPoint anchor);

  protected:
    void resizeEvent(QResizeEvent* event) override;
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    NNavigationModel* _model;
    NNavigationFooterModel* _footer;
    QHash<QString, NNavigationTopItem*> _items;
    QList<NNavigationTopItem*> _mainItems, _footerItems, _focusItems;
    NNavigationTopItem* _more;
    QStringList _overflowKeys;
    QString _selectedKey;
    bool _refreshPending{false};
    bool _active{false};
    void scheduleRefresh();
    void layoutItems();
};

#endif
