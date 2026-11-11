#ifndef NNAVIGATIONACCESSIBLE_P_H
#define NNAVIGATIONACCESSIBLE_P_H

#include "nbaselistview.h"

class QMenu;

class NNavigationFooterView : public NBaseListView {
    Q_OBJECT
  public:
    using NBaseListView::NBaseListView;
  protected:
    void currentChanged(const QModelIndex& current, const QModelIndex& previous) override {
        QAbstractItemView::currentChanged(current, previous);
    }
    void selectionChanged(const QItemSelection& selected, const QItemSelection& deselected) override {
        QAbstractItemView::selectionChanged(selected, deselected);
    }
};

void installNavigationAccessibility();
QMenu* navigationMenuFor(const QWidget* widget, const QString& key, bool overflow = false);

#endif
