#ifndef NNavigationTreeView_H
#define NNavigationTreeView_H

#include <QTreeView>
#include <QPixmap>

class NNavigationStyle;
class NToolTip;
class NScrollBar;
class QVariantAnimation;

class NNavigationTreeView : public QTreeView {
    Q_OBJECT

  public:
    explicit NNavigationTreeView(QWidget* parent = nullptr);
    ~NNavigationTreeView();

    void navigationNodeStateChange(QVariantMap data);
    void setNodeExpanded(const QModelIndex& index, bool expanded);
    void setModel(QAbstractItemModel* model) override;
    void setCompactMode(bool compact);
    bool isCompactMode() const { return _compactMode; }
    void setAnimationEnabled(bool enabled);
    void setPaneExpansionProgress(qreal progress, int compactIconAreaWidth);

  public slots:
    void onCustomContextMenuRequested(const QPoint& pos);

  signals:
    void navigationClicked(const QModelIndex& index);
    void expansionRequested(const QModelIndex& index, bool expanded);
    void presentationChanged();
    void menuStateChanged(const QString& key);

  protected:
    void currentChanged(const QModelIndex& current, const QModelIndex& previous) override;
    void selectionChanged(const QItemSelection& selected, const QItemSelection& deselected) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void changeEvent(QEvent* event) override;
    void scrollContentsBy(int dx, int dy) override;
    void updateGeometries() override;
    virtual void mouseMoveEvent(QMouseEvent* event) override;
    virtual void mouseDoubleClickEvent(QMouseEvent* event) override;
    virtual void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void leaveEvent(QEvent* event) override;
    virtual bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    NToolTip* compactToolTip();
    QPixmap renderRows(const QRect& rect) const;
    int expandedChildrenHeight(const QModelIndex& index) const;
    void finishGroupAnimation();

    NNavigationStyle* _navigationStyle{nullptr};
    NToolTip*         _compactToolTip{nullptr};
    QVariantAnimation* _groupAnimation{nullptr};
    QPersistentModelIndex _animatedGroup;
    QPixmap _groupRows, _followingRows;
    int _groupTop{0}, _groupHeight{0};
    qreal _visibleGroupHeight{0};
    QList<QMetaObject::Connection> _animationModelConnections;
    bool _arrowClick{false};
    bool _compactMode{false};
    bool _animationEnabled{true};
};

#endif // NNavigationTreeView_H
