#include <QApplication>
#include <QMouseEvent>
#include <QPointer>
#include <QTest>

#include "nslider_p.h"

class InspectableSlider : public NSlider {
  public:
    QPropertyAnimation* thumbAnimation() const { return d_ptr->_thumbAnimation; }
};

class tst_NSliderAnimation : public QObject {
    Q_OBJECT

  private slots:
    void releasesThumbAnimation_data() {
        QTest::addColumn<bool>("press");
        QTest::newRow("idle") << false;
        QTest::newRow("pressed") << true;
    }

    void releasesThumbAnimation() {
        QFETCH(bool, press);
        QPointer<QPropertyAnimation> animation;
        {
            InspectableSlider slider;
            slider.setShowTooltip(false);
            slider.setRange(0, 100);
            slider.setValue(50);
            animation = slider.thumbAnimation();
            QVERIFY(animation);
            if (press) {
                const QPoint pos = slider.rect().center();
                QMouseEvent event(QEvent::MouseButtonPress, pos, slider.mapToGlobal(pos),
                                  Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
                QApplication::sendEvent(&slider, &event);
                QCOMPARE(animation->state(), QAbstractAnimation::Running);
            }
        }
        QVERIFY(animation.isNull());
    }
};

QTEST_MAIN(tst_NSliderAnimation)
#include "tst_nslideranimation.moc"
