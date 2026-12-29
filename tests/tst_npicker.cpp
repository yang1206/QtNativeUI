#include <QTest>
#include <QtNativeUI/NPicker.h>

class tst_NPicker : public QObject {
    Q_OBJECT

  private slots:
    void paintKeepsItemsShared();
    void paintMatchesVisibleRows();
};

void tst_NPicker::paintKeepsItemsShared() {
    NPicker picker;
    QStringList rows;
    for (int i = 0; i < 10000; ++i)
        rows.append(QStringLiteral("Account"));
    picker.setItems(rows);
    picker.setCurrentIndex(5000);
    QVERIFY(!picker.grab().isNull());
    QVERIFY(picker.getItems().isSharedWith(rows));
}

void tst_NPicker::paintMatchesVisibleRows() {
    QStringList rows;
    for (int i = 0; i < 101; ++i)
        rows.append(QString::number(i));

    NPicker picker;
    NPicker reference;
    picker.setItems(rows);
    reference.setLoopEnabled(false);
    for (int visible : {4, 5}) {
        picker.setVisibleItemCount(visible);
        reference.setVisibleItemCount(visible);
        for (bool loop : {true, false}) {
            picker.setLoopEnabled(loop);
            for (int current : {0, 1, 50, 99, 100}) {
                picker.setCurrentIndex(current);
                // The reference has one slot per visible row, with explicit blanks at non-looping edges.
                QStringList window;
                for (int i = 0; i < visible; ++i) {
                    int row = current + i - visible / 2;
                    if (loop)
                        row = (row + rows.size()) % rows.size();
                    window.append(rows.value(row));
                }
                reference.setItems(window);
                reference.setCurrentIndex(visible / 2);
                QCOMPARE(picker.grab().toImage(), reference.grab().toImage());
                QCOMPARE(picker.getCurrentData(), rows.at(current));
            }
        }
    }
}

QTEST_MAIN(tst_NPicker)
#include "tst_npicker.moc"
