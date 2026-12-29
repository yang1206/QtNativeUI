#include <QSignalSpy>
#include <QTest>
#include <QtNativeUI/NDatePicker.h>
#include <QtNativeUI/NPicker.h>

class tst_NDatePicker : public QObject {
    Q_OBJECT

    static NPicker* yearPicker(NDatePicker& picker) {
        for (auto* wheel : picker.findChildren<NPicker*>()) {
            if (!wheel->getLoopEnabled())
                return wheel;
        }
        return nullptr;
    }

  private slots:
    void sharedDefaultYearsRemainIndependent() {
        NDatePicker first, second;
        auto* left = yearPicker(first);
        auto* right = yearPicker(second);
        QVERIFY(left && right);
        const auto years = right->getItems();
        QCOMPARE(years.size(), 8100);
        QCOMPARE(years.first(), QStringLiteral("1900"));
        QCOMPARE(years.last(), QStringLiteral("9999"));
        QVERIFY(left->getItems().constData() == years.constData());

        QSignalSpy changed(right, &NPicker::pItemsChanged);
        auto edited = left->getItems();
        edited[0] = QStringLiteral("custom");
        left->setItems(edited);
        QCOMPARE(left->getItems().first(), QStringLiteral("custom"));
        QCOMPARE(right->getItems().first(), QStringLiteral("1900"));
        QCOMPARE(changed.count(), 0);

        NDatePicker third;
        QVERIFY(yearPicker(third));
        QVERIFY(yearPicker(third)->getItems().constData() == years.constData());
    }

    void rebuildRangeAndLocale() {
        NDatePicker picker;
        picker.setDate(QDate(2024, 2, 29));
        QSignalSpy dates(&picker, &NDatePicker::dateChanged);
        picker.setMinimumDate(QDate(2023, 12, 31));
        picker.setMaximumDate(QDate(2025, 1, 1));
        picker.setLocale(QLocale(QLocale::German));
        QVERIFY(yearPicker(picker));
        QCOMPARE(yearPicker(picker)->getItems(), QStringList({"2023", "2024", "2025"}));
        QCOMPARE(picker.getDate(), QDate(2024, 2, 29));
        picker.setMinimumDate(QDate(1900, 5, 1));
        picker.setMaximumDate(QDate(9999, 10, 1));
        picker.setLocale(QLocale(QLocale::Chinese));
        QVERIFY(yearPicker(picker));
        QCOMPARE(yearPicker(picker)->getItems().size(), 8100);
        QCOMPARE(picker.getDate(), QDate(2024, 2, 29));
        QCOMPARE(dates.count(), 0);
    }
};

QTEST_MAIN(tst_NDatePicker)
#include "tst_ndatepicker.moc"
