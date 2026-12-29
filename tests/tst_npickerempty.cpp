#include <QApplication>
#include <QTest>
#include <QWheelEvent>
#include <QtNativeUI/NPicker.h>
#include <QtNativeUI/NTheme.h>

namespace {
void scrollDown(NPicker& picker) {
    const QPoint center = picker.rect().center();
    QWheelEvent event(center, picker.mapToGlobal(center), {}, QPoint(0, -120), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false);
    QApplication::sendEvent(&picker, &event);
}
} // namespace

class tst_NPickerEmpty : public QObject {
    Q_OBJECT

  private slots:
    void refillAfterScroll_data() {
        QTest::addColumn<bool>("loop");
        QTest::addColumn<bool>("clearDuringScroll");
        QTest::newRow("empty") << false << false;
        QTest::newRow("empty-loop") << true << false;
        QTest::newRow("clear") << false << true;
        QTest::newRow("clear-loop") << true << true;
    }

    void refillAfterScroll() {
        QFETCH(bool, loop);
        QFETCH(bool, clearDuringScroll);
        NPicker picker;
        picker.setLoopEnabled(loop);
        if (clearDuringScroll) {
            picker.setItems({"first", "second", "third"});
            picker.setCurrentIndex(1);
        }
        QStringList events;
        connect(&picker, &NPicker::pCurrentIndexChanged, this, [&] { events << "index"; });
        connect(&picker, &NPicker::currentDataChanged, this, [&](const QString& data) { events << data; });

        scrollDown(picker);
        if (clearDuringScroll) {
            picker.setItems({});
        }
        // Finishing with an empty model must not emit a selection signal.
        QTest::qWait(NDesignToken(NDesignTokenKey::AnimationNormal).toInt() + 200);
        QVERIFY(events.isEmpty());
        QVERIFY(picker.getCurrentData().isEmpty());

        picker.setItems({"red", "blue", "green"});
        QCOMPARE(picker.getCurrentIndex(), 0);
        QCOMPARE(picker.getCurrentData(), QStringLiteral("red"));
        scrollDown(picker);
        QTRY_COMPARE(picker.getCurrentIndex(), 1);
        QCOMPARE(picker.getCurrentData(), QStringLiteral("blue"));
        QCOMPARE(events, QStringList({"index", "blue"}));
    }
};

QTEST_MAIN(tst_NPickerEmpty)
#include "tst_npickerempty.moc"
