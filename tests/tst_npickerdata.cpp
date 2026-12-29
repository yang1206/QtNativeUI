// SPDX-License-Identifier: GPL-3.0-only

#include <QSignalSpy>
#include <QTest>
#include <QtNativeUI/NPicker.h>

class tst_NPickerData : public QObject {
    Q_OBJECT

  private slots:
    void selectsFirstMatch_data() {
        QTest::addColumn<int>("size");
        QTest::newRow("short") << 32;
        QTest::newRow("long") << 33;
    }

    void selectsFirstMatch() {
        QFETCH(int, size);
        NPicker picker;
        QStringList items{"first", "First", "two", "three", "four", "five", "first", "", "end"};
        while (items.size() < size) {
            items << QString::number(items.size());
        }
        picker.setItems(items);
        QSignalSpy indexChanges(&picker, &NPicker::pCurrentIndexChanged);
        QSignalSpy dataChanges(&picker, &NPicker::currentDataChanged);
        for (int i : {6, 1, 6, 1, 2, 3, 4, 5, 6, 7, 8, 7}) {
            picker.setCurrentIndex(6);
            picker.setCurrentData(items.at(i));
            QCOMPARE(picker.getCurrentIndex(), items.indexOf(items.at(i)));
            QCOMPARE(picker.getCurrentData(), items.at(i));
            picker.setCurrentData("missing");
            QCOMPARE(picker.getCurrentIndex(), items.indexOf(items.at(i)));
        }
        QCOMPARE(indexChanges.count(), 0);
        QCOMPARE(dataChanges.count(), 0);
    }

    void refreshesBeforeItemsChanged() {
        NPicker picker;
        QStringList items{"a", "b", "c"};
        while (items.size() < 33) {
            items << QString::number(items.size());
        }
        picker.setItems(items);
        picker.setCurrentData("c");
        QCOMPARE(picker.getCurrentIndex(), 2);
        connect(&picker, &NPicker::pItemsChanged, &picker, [&] { picker.setCurrentData("c"); });
        // The old position still matches, but the new list has an earlier duplicate.
        items[0] = "c";
        QVERIFY(picker.setProperty("pItems", items));
        QCOMPARE(picker.getCurrentIndex(), 0);
        picker.setItems({});
        QCOMPARE(picker.getCurrentData(), QString());
        picker.setItems({"b", "c"});
        QCOMPARE(picker.getCurrentIndex(), 1);
    }
};

QTEST_MAIN(tst_NPickerData)
#include "tst_npickerdata.moc"
