#include <QApplication>
#include <QTest>
#include <QtNativeUI/NPivot.h>
#include <limits>

class UpdateCounter : public QObject {
  public:
    int requests = 0;
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::UpdateRequest)
            ++requests;
        return false;
    }
};

class tst_NPivotBadge : public QObject {
    Q_OBJECT

  private slots:
    void exactCountAndDisplayChanges() {
        NPivot view;
        view.addItem(QStringLiteral("Inbox"));
        view.show();
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(&view, QEvent::UpdateRequest);
        UpdateCounter updates;
        view.installEventFilter(&updates);
        auto changed = [&] {
            QCoreApplication::sendPostedEvents(&view, QEvent::UpdateRequest);
            const bool requested = updates.requests > 0;
            updates.requests = 0;
            return requested;
        };
        view.setItemBadge(0, 99);
        QVERIFY(changed());
        view.setItemBadge(0, 100);
        QVERIFY(changed());
        view.setItemBadge(0, 101);
        QCOMPARE(view.itemBadge(0), 101);
        QVERIFY(!changed());
        view.setItemBadge(0, std::numeric_limits<int>::max());
        QCOMPARE(view.itemBadge(0), std::numeric_limits<int>::max());
        QVERIFY(!changed());
        view.setItemBadge(0, 99);
        QVERIFY(changed());
        view.setItemBadge(0, -1);
        QCOMPARE(view.itemBadge(0), -1);
        QVERIFY(changed());
        view.clearItemBadge(0);
        QCOMPARE(view.itemBadge(0), 0);
        QVERIFY(!changed());
    }

    void subclassCanPaintFullCounts() {
        struct CustomPivot : NPivot {};
        CustomPivot view;
        view.addItem(QStringLiteral("Inbox"));
        view.setItemBadge(0, 100);
        view.show();
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(&view, QEvent::UpdateRequest);
        UpdateCounter updates;
        view.installEventFilter(&updates);
        view.setItemBadge(0, 101);
        QCoreApplication::sendPostedEvents(&view, QEvent::UpdateRequest);
        QVERIFY(updates.requests > 0);
    }

    void subclassRepaintsOnRepeatedEnabledState() {
        struct CustomPivot : NPivot {
            int marker = 0;
            int paintedMarker = -1;
            void paintEvent(QPaintEvent* event) override {
                NPivot::paintEvent(event);
                paintedMarker = marker;
            }
        };
        CustomPivot view;
        view.addItem(QStringLiteral("Inbox"));
        view.show();
        QTRY_COMPARE(view.paintedMarker, 0);
        QCoreApplication::sendPostedEvents(&view, QEvent::UpdateRequest);

        view.marker = 1;
        view.setItemEnabled(0, true);
        QCoreApplication::sendPostedEvents(&view, QEvent::UpdateRequest);
        QCOMPARE(view.paintedMarker, 1);
    }
};

QTEST_MAIN(tst_NPivotBadge)
#include "tst_npivotbadge.moc"
