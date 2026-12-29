// SPDX-License-Identifier: GPL-3.0-only

#include <QAbstractListModel>
#include <QApplication>
#include <QSignalBlocker>
#include <QTest>

#include <QtNativeUI/NEnums.h>
#include <QtNativeUI/NListView.h>

namespace {

class SectionModel : public QAbstractListModel {
  public:
    QVector<QString> titles = QVector<QString>(2048, QStringLiteral("A"));
    mutable int reads{0};
    mutable int lastHeader{-1};

    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : titles.size(); }
    QVariant data(const QModelIndex& index, int role) const override {
        if (role == NListViewType::SectionRole) {
            ++reads;
            return titles.at(index.row());
        }
        if (role == NListViewType::SectionForegroundRole) {
            lastHeader = index.row();
            return QColor(Qt::red);
        }
        return {};
    }

    void moveDivider(int from, int to) {
        beginMoveRows({}, from, from, {}, to + 1);
        titles.move(from, to);
        endMoveRows();
    }

    void resetDivider(int row) {
        beginResetModel();
        titles.fill(QStringLiteral("A"));
        titles[row] = QStringLiteral("B");
        endResetModel();
    }
};

int stickyRow(NListView& view, SectionModel& model, int row) {
    view.scrollTo(model.index(row, 0), QAbstractItemView::PositionAtTop);
    QApplication::processEvents();
    model.reads = 0;
    model.lastHeader = -1;
    view.viewport()->grab();
    return model.lastHeader;
}

} // namespace

class tst_NListSections : public QObject {
    Q_OBJECT

  private slots:
    void repeatScrollInLongSection() {
        SectionModel model;
        NListView view;
        view.setSectionsEnabled(true);
        view.resize(300, 160);
        view.setModel(&model);
        view.show();
        QCOMPARE(stickyRow(view, model, 800), 0);
        QCOMPARE(stickyRow(view, model, 801), 0);
        QVERIFY(model.reads < 512);
    }

    void recurringTitleAndModelChanges() {
        SectionModel model;
        SectionModel other;
        model.titles[100] = QStringLiteral("B");
        model.titles[300] = QString();
        other.titles[80] = QStringLiteral("B");
        NListView view;
        view.setSectionsEnabled(true);
        view.resize(300, 160);
        view.setModel(&model);
        view.show();
        QCOMPARE(stickyRow(view, model, 50), 0);
        QCOMPARE(stickyRow(view, model, 200), 101);
        QCOMPARE(stickyRow(view, model, 400), 301);

        model.titles[300] = QStringLiteral("A");
        Q_EMIT model.dataChanged(model.index(300), model.index(300), {NListViewType::SectionRole});
        QCOMPARE(stickyRow(view, model, 400), 101);
        model.moveDivider(100, 150);
        QCOMPARE(stickyRow(view, model, 400), 151);
        model.resetDivider(220);
        QCOMPARE(stickyRow(view, model, 400), 221);
        view.setModel(&other);
        QCOMPARE(stickyRow(view, other, 400), 81);
        {
            QSignalBlocker blocker(&other);
            other.titles[80] = QStringLiteral("A");
            other.titles[120] = QStringLiteral("B");
            QCOMPARE(stickyRow(view, other, 400), 121);
        }
        QCOMPARE(stickyRow(view, other, 400), 121);
    }
};

QTEST_MAIN(tst_NListSections)
#include "tst_nlistsections.moc"
