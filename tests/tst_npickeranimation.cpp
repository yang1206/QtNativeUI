#include <QApplication>
#include <QPointer>
#include <QPropertyAnimation>
#include <QTest>
#include <QWheelEvent>

#include "npicker_p.h"

class InspectablePicker : public NPicker {
  public:
    QPropertyAnimation* scrollAnimation() const {
        return d_ptr->findChild<QPropertyAnimation*>();
    }
};

class tst_NPickerAnimation : public QObject {
    Q_OBJECT

  private slots:
    void releasesScrollAnimation_data() {
        QTest::addColumn<bool>("scroll");
        QTest::newRow("idle") << false;
        QTest::newRow("scrolling") << true;
    }

    void releasesScrollAnimation() {
        QFETCH(bool, scroll);
        QPointer<QPropertyAnimation> animation;
        {
            InspectablePicker picker;
            picker.setItems({QStringLiteral("One"), QStringLiteral("Two")});
            animation = picker.scrollAnimation();
            QVERIFY(animation);
            QCOMPARE(animation->propertyName(), QByteArray("pScrollOffset"));
            if (scroll) {
                const QPoint center = picker.rect().center();
                QWheelEvent event(center, picker.mapToGlobal(center), {}, QPoint(0, -120), Qt::NoButton,
                                  Qt::NoModifier, Qt::NoScrollPhase, false);
                QApplication::sendEvent(&picker, &event);
                QCOMPARE(animation->state(), QAbstractAnimation::Running);
            }
        }
        QVERIFY(animation.isNull());
    }
};

QTEST_MAIN(tst_NPickerAnimation)
#include "tst_npickeranimation.moc"
