#include <QApplication>
#include <QMouseEvent>
#include <QPointer>
#include <QTest>

#include "nrangeslider_p.h"

class InspectableRangeSlider : public NRangeSlider {
  public:
    QPropertyAnimation* lowerAnimation() const { return d_ptr->_lowerThumbAnimation; }
    QPropertyAnimation* upperAnimation() const { return d_ptr->_upperThumbAnimation; }
};

class tst_NRangeSliderAnimation : public QObject {
    Q_OBJECT

  private slots:
    void releasesBothAnimations_data() {
        QTest::addColumn<int>("handle");
        QTest::newRow("idle") << int(NRangeSliderPrivate::None);
        QTest::newRow("lower") << int(NRangeSliderPrivate::Lower);
        QTest::newRow("upper") << int(NRangeSliderPrivate::Upper);
    }

    void releasesBothAnimations() {
        QFETCH(int, handle);
        QPointer<QPropertyAnimation> lower;
        QPointer<QPropertyAnimation> upper;
        {
            InspectableRangeSlider slider;
            slider.setShowTooltip(false);
            slider.setRange(0, 100);
            slider.setValues(0, 100);
            slider.resize(300, 40);
            lower = slider.lowerAnimation();
            upper = slider.upperAnimation();
            QVERIFY(lower && upper);
            if (handle != NRangeSliderPrivate::None) {
                const bool   isLower = handle == NRangeSliderPrivate::Lower;
                const int    radius  = slider.getThumbDiameter() / 2;
                const QPoint pos(isLower ? radius : slider.width() - radius, slider.height() / 2);
                QMouseEvent press(QEvent::MouseButtonPress, pos, slider.mapToGlobal(pos), Qt::LeftButton,
                                  Qt::LeftButton, Qt::NoModifier);
                QApplication::sendEvent(&slider, &press);
                QCOMPARE((isLower ? lower : upper)->state(), QAbstractAnimation::Running);
            }
        }
        QVERIFY(lower.isNull());
        QVERIFY(upper.isNull());
    }
};

QTEST_MAIN(tst_NRangeSliderAnimation)
#include "tst_nrangeslideranimation.moc"
