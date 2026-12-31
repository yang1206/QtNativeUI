// Copyright (C) 2024 QtNativeUI Project
// SPDX-License-Identifier: GPL-3.0-only

#include <QApplication>
#include <QCoreApplication>
#include <QMouseEvent>
#include <QPointer>
#include <QProxyStyle>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QStyle>
#include <QTest>
#include <QVariantAnimation>

#include <QAbstractItemDelegate>

#include <QtNativeUI/NEnums.h>
#include <QtNativeUI/NLineEdit.h>
#include <QtNativeUI/NListView.h>

class tst_NListView : public QObject {
    Q_OBJECT

  private slots:
    void placeholderWhenEmpty();
    void reversingDragRestoresDisplacedRows();
    void selectionIndicatorToggle();
    void subtitleIncreasesRowHeight();
    void multiSelectionSharesOnlySimultaneousReveals();
    void placeholderAccessibleDescription();
    void modelDestroyWhileViewAlive();
    void singleIndicatorWithSharedSelection();
    void editableEditorUsesNLineEdit();
    void selectionIndicatorSurvivesModelReset();
    void selectionIndicatorAfterRowRemoved();
    void multiSelectionPaintOnlyVisitsVisibleRows();
    void multiSelectionRespectsCustomRowOrder();
    void multiSelectionPreservesActiveDragMark();
    void sectionHeaderIncreasesRowHeight();
    void iconModeSizeHintUsesGrid();
    void iconModeSizeHintSkipsModelReads();
    void stickySectionHeaderAfterScroll();
    void toggleInLargeSelection();
    void viewReleasesItsProxyStyle();
};

void tst_NListView::placeholderWhenEmpty() {
    NListView view;
    view.setPlaceholderText(QStringLiteral("empty"));
    QVERIFY(view.isShowingPlaceholder());
    auto* model = new QStandardItemModel(&view);
    view.setModel(model);
    QVERIFY(view.isShowingPlaceholder());
    model->appendRow(new QStandardItem(QStringLiteral("a")));
    QVERIFY(!view.isShowingPlaceholder());
}

void tst_NListView::reversingDragRestoresDisplacedRows() {
    QImage direct;
    for (int progress : {-1, 0, 50, 100}) {
        QStandardItemModel model;
        for (int row = 0; row < 12; ++row)
            model.appendRow(new QStandardItem(QString::number(row)));
        NListView view;
        view.resize(360, 480);
        view.setModel(&model);
        view.setReorderEnabled(true);
        view.setSelectionIndicatorAnimated(false);
        view.show();
        QApplication::processEvents();
        auto* viewport = view.viewport();
        const auto moveTo = [&](int row) {
            const auto centre = view.visualRect(model.index(row, 0)).center();
            const QPoint pos = viewport->mapTo(&view, centre) - QPoint(0, 3);
            QMouseEvent event(QEvent::MouseMove, pos, viewport->mapToGlobal(pos),
                              Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(viewport, &event);
            return pos;
        };
        const auto advance = [&](int percent) {
            for (auto* animation : view.findChildren<QVariantAnimation*>()) {
                if (animation->state() == QAbstractAnimation::Running)
                    animation->setCurrentTime(animation->duration() * percent / 100);
            }
        };
        QTest::mousePress(viewport, Qt::LeftButton, Qt::NoModifier, view.visualRect(model.index(4, 0)).center());
        if (progress >= 0) {
            moveTo(8);
            advance(progress);
        }
        const auto destination = moveTo(1);
        advance(100);
        const QImage settled = viewport->grab().toImage();
        QTest::mouseRelease(viewport, Qt::LeftButton, Qt::NoModifier, destination);
        QCOMPARE(model.item(1)->text(), QStringLiteral("4"));
        if (progress < 0)
            direct = settled;
        else
            QCOMPARE(settled, direct);
    }
}

void tst_NListView::selectionIndicatorToggle() {
    NListView view;
    QCOMPARE(view.getSelectionIndicatorVisible(), true);
    view.setSelectionIndicatorVisible(false);
    QCOMPARE(view.getSelectionIndicatorVisible(), false);
}

void tst_NListView::subtitleIncreasesRowHeight() {
    NListView view;
    view.setItemHeight(36);
    auto* model = new QStandardItemModel(&view);
    QStandardItem* item = new QStandardItem(QStringLiteral("title"));
    item->setData(QStringLiteral("subtitle"), NListViewType::SubtitleRole);
    model->appendRow(item);
    view.setModel(model);
    const QModelIndex index = model->index(0, 0);
    const QSize       hint  = view.itemDelegate()->sizeHint(QStyleOptionViewItem(), index);
    QVERIFY(hint.height() >= 54);
}

void tst_NListView::multiSelectionSharesOnlySimultaneousReveals() {
    QStandardItemModel model(128, 1);
    NListView view;
    view.setModel(&model);
    view.setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto running = [&] {
        QList<QVariantAnimation*> result;
        for (auto* animation : view.findChildren<QVariantAnimation*>()) {
            if (animation->state() == QAbstractAnimation::Running && animation->duration() == 200)
                result.append(animation);
        }
        return result;
    };
    view.selectAll();
    QCOMPARE(running().size(), 1);
    auto* first = running().first();
    first->setCurrentTime(60);
    auto* selection = view.selectionModel();
    const auto index = model.index(2, 0);
    selection->select(index, QItemSelectionModel::Deselect);
    QCOMPARE(running().size(), 1);
    QCOMPARE(first->currentTime(), 60);
    selection->select(index, QItemSelectionModel::Select);
    QCOMPARE(running().size(), 2);
    first->setCurrentTime(first->duration());
    QCOMPARE(running().size(), 1);
    QVERIFY(running().first() != first);
    QCOMPARE(running().first()->currentTime(), 0);
    selection->select(index, QItemSelectionModel::Deselect);
    QVERIFY(running().isEmpty());
    selection->clearSelection();
    view.selectAll();
    QCOMPARE(running().size(), 1);
    model.clear();
    QVERIFY(running().isEmpty());
}

void tst_NListView::placeholderAccessibleDescription() {
    NListView view;
    view.setPlaceholderText(QStringLiteral("no items"));
    view.setModel(new QStandardItemModel(&view));
    QCOMPARE(view.accessibleDescription(), QStringLiteral("no items"));
}

void tst_NListView::modelDestroyWhileViewAlive() {
    NListView view;
    view.setPlaceholderText(QStringLiteral("empty"));
    auto* model = new QStandardItemModel();
    model->appendRow(new QStandardItem(QStringLiteral("row")));
    view.setModel(model);
    delete model;
    view.setModel(nullptr);
    QCoreApplication::processEvents();
    QVERIFY(view.isShowingPlaceholder());
}

void tst_NListView::singleIndicatorWithSharedSelection() {
    class Model : public QStandardItemModel {
      public:
        mutable int queries{0};
        Qt::ItemFlags flags(const QModelIndex& index) const override {
            ++queries;
            return QStandardItemModel::flags(index);
        }
    } model;
    for (int row = 0; row < 4000; ++row)
        model.appendRow(new QStandardItem(QString::number(row)));
    QItemSelectionModel selection(&model);
    NListView view;
    view.setModel(&model);
    view.setSelectionMode(QAbstractItemView::SingleSelection);
    view.setSelectionModel(&selection);
    view.setSelectionIndicatorAnimated(false);
    view.resize(320, 360);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    const QItemSelection range(model.index(2, 0), model.index(3999, 0));
    selection.select(range, QItemSelectionModel::ClearAndSelect);
    model.queries = 0;
    selection.setCurrentIndex(model.index(1, 0), QItemSelectionModel::NoUpdate);
    QVERIFY2(model.queries < 400, "Moving focus should not visit all 3998 selected rows");

    selection.clearSelection();
    model.item(2)->setEnabled(false);
    model.item(3)->setSelectable(false);
    selection.select(range, QItemSelectionModel::ClearAndSelect);
    const auto first = selection.selectedIndexes().first();
    QCOMPARE(first, model.index(4, 0));
    const QRect row = view.visualRect(first);
    const auto marked = view.viewport()->grab(row).toImage();
    view.setSelectionIndicatorVisible(false);
    QVERIFY(view.viewport()->grab(row).toImage() != marked);
}

void tst_NListView::editableEditorUsesNLineEdit() {
    NListView view;
    view.setEditTriggers(QAbstractItemView::AllEditTriggers);
    auto* model = new QStandardItemModel(&view);
    auto* item  = new QStandardItem(QStringLiteral("edit me"));
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    model->appendRow(item);
    view.setModel(model);
    const QModelIndex idx = model->index(0, 0);
    view.setCurrentIndex(idx);
    view.setFocus(Qt::OtherFocusReason);
    QApplication::processEvents();
    view.edit(idx);
    QApplication::processEvents();
    auto* editor = view.findChild<NLineEdit*>();
    QVERIFY(editor != nullptr);
    QTest::keyClick(editor, Qt::Key_Escape);
}

void tst_NListView::selectionIndicatorSurvivesModelReset() {
    NListView view;
    auto* model = new QStandardItemModel(&view);
    model->appendRow(new QStandardItem(QStringLiteral("a")));
    model->appendRow(new QStandardItem(QStringLiteral("b")));
    view.setModel(model);
    view.setCurrentIndex(model->index(0, 0));
    model->removeRows(0, model->rowCount());
    model->appendRow(new QStandardItem(QStringLiteral("x")));
    view.setCurrentIndex(model->index(0, 0));
    QCoreApplication::processEvents();
    QVERIFY(view.currentIndex().isValid());
    QCOMPARE(view.currentIndex().data().toString(), QStringLiteral("x"));
}

void tst_NListView::selectionIndicatorAfterRowRemoved() {
    NListView view;
    auto* model = new QStandardItemModel(&view);
    model->appendRow(new QStandardItem(QStringLiteral("a")));
    model->appendRow(new QStandardItem(QStringLiteral("b")));
    view.setModel(model);
    view.setCurrentIndex(model->index(0, 0));
    model->removeRow(0);
    QCoreApplication::processEvents();
    QVERIFY(view.currentIndex().isValid());
    QCOMPARE(view.currentIndex().data().toString(), QStringLiteral("b"));
}

void tst_NListView::multiSelectionPaintOnlyVisitsVisibleRows() {
    class Model final : public QAbstractListModel {
      public:
        int rowCount(const QModelIndex& parent) const override { return parent.isValid() ? 0 : 3000; }
        QVariant data(const QModelIndex& index, int role) const override {
            if (role == Qt::DisplayRole)
                return QString::number(index.row());
            if (role == NListViewType::SubtitleRole && index.row() % 3 == 0)
                return QStringLiteral("subtitle");
            return {};
        }
        Qt::ItemFlags flags(const QModelIndex& index) const override {
            ++flagReads;
            return index.row() == 1003 ? Qt::NoItemFlags : QAbstractListModel::flags(index);
        }
        mutable int flagReads = 0;
    } model;

    NListView view;
    view.resize(320, 280);
    view.setModel(&model);
    view.setSelectionMode(QAbstractItemView::ExtendedSelection);
    view.setSelectionIndicatorAnimated(false);
    view.setRowHidden(1001, true);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    view.selectAll();
    view.selectionModel()->select(model.index(1004), QItemSelectionModel::Deselect);
    view.scrollTo(model.index(1000), QAbstractItemView::PositionAtTop);
    view.verticalScrollBar()->setValue(view.verticalScrollBar()->value() + 13);
    const QRect first = view.visualRect(model.index(1000));
    QVERIFY(first.top() < 0 && first.bottom() > 0);
    QVERIFY(view.viewport()->rect().intersects(view.visualRect(model.index(1004))));

    model.flagReads = 0;
    const QImage scrolled = view.viewport()->grab().toImage();
    QVERIFY2(model.flagReads < 256, qPrintable(QString::number(model.flagReads)));

    // A stationary reorderable list must paint the same partial, disabled and deselected rows.
    view.setReorderEnabled(true);
    QCOMPARE(view.viewport()->grab().toImage(), scrolled);
    view.setSelectionIndicatorVisible(false);
    QVERIFY(view.viewport()->grab().toImage() != scrolled);

    // Place both viewport edges inside spacing gaps, retaining the hidden,
    // disabled and deselected rows from the previous check.
    view.setSelectionIndicatorVisible(true);
    view.setReorderEnabled(false);
    view.setSpacing(4);
    view.scrollTo(model.index(1000), QAbstractItemView::PositionAtTop);
    auto* scroll = view.verticalScrollBar();
    scroll->setValue(scroll->value() + view.visualRect(model.index(1000)).top() - 4);
    const int height = view.visualRect(model.index(1006)).bottom() + 1 + 4;
    view.resize(view.width(), view.height() + height - view.viewport()->height());
    QCoreApplication::processEvents();
    const QRect viewport = view.viewport()->rect();
    QVERIFY(!view.indexAt(QPoint(viewport.center().x(), viewport.top())).isValid());
    QVERIFY(!view.indexAt(QPoint(viewport.center().x(), viewport.bottom())).isValid());
    QVERIFY(viewport.contains(view.visualRect(model.index(1000)).center()));
    QVERIFY(viewport.contains(view.visualRect(model.index(1006)).center()));
    model.flagReads = 0;
    const QImage spaced = view.viewport()->grab().toImage();
    QVERIFY2(model.flagReads < 256, qPrintable(QString::number(model.flagReads)));
    view.setReorderEnabled(true);
    QCOMPARE(view.viewport()->grab().toImage(), spaced);
}

void tst_NListView::multiSelectionRespectsCustomRowOrder() {
    QStandardItemModel model(30, 1);
    for (int row = 0; row < model.rowCount(); ++row)
        model.setData(model.index(row, 0), QString::number(row));
    class SwappedRows final : public NListView {
        static QModelIndex swapFirstTwo(const QModelIndex& index) {
            return index.isValid() && index.row() < 2 ? index.siblingAtRow(1 - index.row()) : index;
        }

      public:
        QModelIndex indexAt(const QPoint& point) const override {
            if (model()) {
                for (int row : {0, 1}) {
                    const auto index = model()->index(row, 0);
                    if (visualRect(index).contains(point))
                        return index;
                }
            }
            return NListView::indexAt(point);
        }
        QRect visualRect(const QModelIndex& index) const override {
            return NListView::visualRect(swapFirstTwo(index));
        }
    } view;
    view.setModel(&model);
    view.resize(320, 240);
    view.setSelectionMode(QAbstractItemView::ExtendedSelection);
    view.setSelectionIndicatorAnimated(false);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    view.selectionModel()->select(model.index(0, 0), QItemSelectionModel::Select);
    view.verticalScrollBar()->setValue(8);
    QCOMPARE(view.indexAt(QPoint(view.viewport()->rect().center().x(), 0)).row(), 1);
    QVERIFY(view.viewport()->rect().contains(view.visualRect(model.index(0, 0)).center()));
    const QImage marked = view.viewport()->grab().toImage();
    view.setSelectionIndicatorVisible(false);
    QVERIFY(view.viewport()->grab().toImage() != marked);
}

void tst_NListView::multiSelectionPreservesActiveDragMark() {
    QStandardItemModel model(30, 1);
    NListView view;
    view.setModel(&model);
    view.resize(320, 240);
    view.setSelectionMode(QAbstractItemView::ExtendedSelection);
    view.setSelectionIndicatorAnimated(false);
    view.setReorderEnabled(true);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    const auto source = model.index(0, 0);
    QTest::mousePress(view.viewport(), Qt::LeftButton, Qt::NoModifier, view.visualRect(source).center());
    const QPoint target = view.viewport()->rect().center();
    QMouseEvent move(QEvent::MouseMove, target, view.viewport()->mapToGlobal(target),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view.viewport(), &move);
    view.scrollTo(model.index(12, 0), QAbstractItemView::PositionAtTop);
    const bool sourceOffscreen = view.visualRect(source).bottom() < 0;
    const QImage drag = view.viewport()->grab().toImage();
    view.setReorderEnabled(false);
    const QImage disabled = view.viewport()->grab().toImage();
    view.setSelectionIndicatorVisible(false);
    const QImage unmarked = view.viewport()->grab().toImage();
    view.setReorderEnabled(true);
    QTest::mouseRelease(view.viewport(), Qt::LeftButton, Qt::NoModifier, target);
    QVERIFY(sourceOffscreen);
    QVERIFY(drag != unmarked);
    QCOMPARE(disabled, drag);
}

void tst_NListView::sectionHeaderIncreasesRowHeight() {
    NListView view;
    view.setItemHeight(36);
    view.setSectionsEnabled(true);
    view.setSectionHeaderHeight(28);
    auto* model = new QStandardItemModel(&view);
    auto* first = new QStandardItem(QStringLiteral("a"));
    first->setData(QStringLiteral("Group"), NListViewType::SectionRole);
    model->appendRow(first);
    auto* second = new QStandardItem(QStringLiteral("b"));
    second->setData(QStringLiteral("Group"), NListViewType::SectionRole);
    model->appendRow(second);
    view.setModel(model);
    const int firstHeight  = view.itemDelegate()->sizeHint(QStyleOptionViewItem(), model->index(0, 0)).height();
    const int secondHeight = view.itemDelegate()->sizeHint(QStyleOptionViewItem(), model->index(1, 0)).height();
    QVERIFY(firstHeight >= secondHeight + 28);
    view.setSectionHeaderHeight(40);
    const int taller = view.itemDelegate()->sizeHint(QStyleOptionViewItem(), model->index(0, 0)).height();
    QVERIFY(taller >= secondHeight + 40);
}

void tst_NListView::iconModeSizeHintUsesGrid() {
    NListView view;
    view.setViewMode(QListView::IconMode);
    view.setIconSize(QSize(48, 48));
    view.setGridSize(QSize(104, 112));
    auto* model = new QStandardItemModel(&view);
    auto* item  = new QStandardItem(QStringLiteral("tile"));
    item->setIcon(view.style()->standardIcon(QStyle::SP_FileIcon));
    model->appendRow(item);
    view.setModel(model);
    const QSize hint = view.itemDelegate()->sizeHint(QStyleOptionViewItem(), model->index(0, 0));
    QCOMPARE(hint, QSize(104, 112));
}

void tst_NListView::iconModeSizeHintSkipsModelReads() {
    struct Model : QAbstractListModel {
        mutable int reads = 0;
        int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : 1; }
        QVariant data(const QModelIndex&, int role) const override {
            ++reads;
            return role == Qt::SizeHintRole ? QVariant(QSize(272, 56)) : QVariant();
        }
    } model;
    NListView view;
    view.setModel(&model);
    const auto index = model.index(0, 0);
    const auto hint = [&] { return view.itemDelegate()->sizeHint(QStyleOptionViewItem(), index); };
    view.setViewMode(QListView::IconMode);
    view.setGridSize(QSize(112, 100));
    model.reads = 0;
    QCOMPARE(hint(), QSize(112, 100));
    QCOMPARE(model.reads, 0);

    view.setGridSize(QSize());
    view.setIconSize(QSize(96, 48));
    model.reads = 0;
    QCOMPARE(hint().width(), 120);
    QCOMPARE(model.reads, 0);

    view.setViewMode(QListView::ListMode);
    QCOMPARE(hint().width(), 272);
}

void tst_NListView::stickySectionHeaderAfterScroll() {
    NListView view;
    view.setSectionsEnabled(true);
    view.setItemHeight(36);
    view.setSectionHeaderHeight(28);
    view.resize(240, 120);
    auto* model = new QStandardItemModel(&view);
    for (int i = 0; i < 10; ++i) {
        auto* item = new QStandardItem(QStringLiteral("row %1").arg(i));
        item->setData(i < 5 ? QStringLiteral("A") : QStringLiteral("B"), NListViewType::SectionRole);
        model->appendRow(item);
    }
    view.setModel(model);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    view.scrollTo(model->index(6, 0), QAbstractItemView::PositionAtTop);
    view.viewport()->repaint();
    QVERIFY(view.visualRect(model->index(0, 0)).bottom() < 0);
    QVERIFY(view.visualRect(model->index(5, 0)).top() <= 0);
}

void tst_NListView::toggleInLargeSelection() {
    class CountingModel : public QStandardItemModel {
      public:
        using QStandardItemModel::QStandardItemModel;
        mutable int reads = 0;
        Qt::ItemFlags flags(const QModelIndex& index) const override {
            ++reads;
            return QStandardItemModel::flags(index);
        }
    } model(4000, 1);
    NListView view;
    view.setModel(&model);
    view.setSelectionMode(QAbstractItemView::ExtendedSelection);
    view.setSelectionIndicatorAnimated(false);
    const QModelIndex item = model.index(4, 0);
    auto* selection = view.selectionModel();
    view.selectAll();
    for (bool animated : {false, true}) {
        view.setSelectionIndicatorAnimated(animated);
        model.reads = 0;
        selection->select(item, QItemSelectionModel::Deselect);
        QVERIFY(!selection->isSelected(item));
        selection->select(item, QItemSelectionModel::Select);
        QVERIFY(selection->isSelected(item));
        QVERIFY(model.reads < 100);
        QCOMPARE(selection->selectedIndexes().size(), model.rowCount());
    }
    selection->clearSelection();
    QVERIFY(!selection->hasSelection());
}

void tst_NListView::viewReleasesItsProxyStyle() {
    QPointer<QStyle> applicationStyle = QApplication::style();
    QPointer<QProxyStyle> proxy;
    {
        NListView view;
        // style() may return Qt's stylesheet wrapper instead of the view's proxy.
        proxy = view.findChild<QProxyStyle*>(QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(proxy);
        QVERIFY(proxy != applicationStyle.data());
    }
    QVERIFY(proxy.isNull());
    QVERIFY(applicationStyle);
    QCOMPARE(QApplication::style(), applicationStyle.data());
}

QTEST_MAIN(tst_NListView)
#include "tst_nlistview.moc"
