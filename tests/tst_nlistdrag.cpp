// SPDX-License-Identifier: GPL-3.0-only

#include <QApplication>
#include <QMouseEvent>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QTest>
#include <QVariantAnimation>

#include <QtNativeUI/NEnums.h>
#include <QtNativeUI/NListView.h>

namespace {
void sendMouse(NListView& view, QEvent::Type type, const QPoint& pos) {
    QWidget* viewport = view.viewport();
    QMouseEvent event(type, pos, viewport->mapToGlobal(pos),
                      type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton,
                      type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(viewport, &event);
}
} // namespace

class tst_NListDrag : public QObject {
    Q_OBJECT

  private slots:
    void dropAfterScrolling_data();
    void dropAfterScrolling();
};

void tst_NListDrag::dropAfterScrolling_data() {
    QTest::addColumn<int>("target");
    QTest::addColumn<int>("dy");
    QTest::addColumn<int>("spacing");
    QTest::addColumn<bool>("displace");
    QTest::addColumn<int>("destination");

    QTest::newRow("above-centre") << 125 << -1 << 0 << false << 125;
    QTest::newRow("on-centre") << 125 << 0 << 0 << false << 126;
    QTest::newRow("hidden-next-row") << 130 << 0 << 0 << false << 131;
    QTest::newRow("spaced") << 130 << -1 << 5 << false << 129;
    QTest::newRow("displaced-from-above") << 126 << -10 << 0 << true << 125;
}

void tst_NListDrag::dropAfterScrolling() {
    QFETCH(int, target);
    QFETCH(int, dy);
    QFETCH(int, spacing);
    QFETCH(bool, displace);
    QFETCH(int, destination);

    QStandardItemModel model;
    for (int row = 0; row < 256; ++row) {
        auto* item = new QStandardItem(QString::number(row));
        if (row == 130)
            item->setData(QStringLiteral("subtitle"), NListViewType::SubtitleRole);
        model.appendRow(item);
    }
    NListView view;
    view.resize(360, 480);
    view.setReorderEnabled(true);
    view.setSpacing(spacing);
    view.setModel(&model);
    view.setRowHidden(131, true);
    view.show();
    QApplication::processEvents();
    const int source = 128;
    view.scrollTo(model.index(source, 0), QAbstractItemView::PositionAtCenter);
    QApplication::processEvents();
    QSignalSpy reordered(&view, &NListView::rowsReordered);
    // The reorder handler maps view coordinates into the viewport.
    const auto centre = [&](int row) {
        return view.viewport()->mapTo(&view, view.visualRect(model.index(row, 0)).center());
    };
    sendMouse(view, QEvent::MouseButtonPress, view.visualRect(model.index(source, 0)).center());
    if (displace) {
        // Row 125 slides down into the original bounds of row 126.
        sendMouse(view, QEvent::MouseMove, centre(125) - QPoint(0, 1));
        for (auto* animation : view.findChildren<QVariantAnimation*>()) {
            if (animation->state() == QAbstractAnimation::Running)
                animation->setCurrentTime(animation->duration());
        }
    }
    const QPoint pos = centre(target) + QPoint(0, dy);
    sendMouse(view, QEvent::MouseMove, pos);
    sendMouse(view, QEvent::MouseButtonRelease, pos);
    QCOMPARE(reordered.count(), 1);
    QCOMPARE(reordered.first().at(0).toInt(), source);
    QCOMPARE(reordered.first().at(1).toInt(), destination);
    QCOMPARE(view.currentIndex().row(), destination);
    QCOMPARE(model.item(destination)->text(), QString::number(source));
}

QTEST_MAIN(tst_NListDrag)
#include "tst_nlistdrag.moc"
