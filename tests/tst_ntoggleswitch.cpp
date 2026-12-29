// Copyright (C) 2024 QtNativeUI Project
// SPDX-License-Identifier: GPL-3.0-only

#include <QAnimationDriver>
#include <QApplication>
#include <QEnterEvent>
#include <QSignalSpy>
#include <QTest>

#include "ntoggleswitch_p.h"

class AnimationClock : public QAnimationDriver {
  public:
    AnimationClock() {
        install();
        // Keep the driver running between successive thumb animations.
        pulse.setStartValue(0.0);
        pulse.setEndValue(1.0);
        pulse.setDuration(5000);
        pulse.start();
        advanceBy(0);
    }
    ~AnimationClock() override {
        pulse.stop();
        uninstall();
    }

    qint64 elapsed() const override { return now; }
    void advanceBy(int milliseconds) {
        // Register newly started animations before advancing the clock.
        QApplication::processEvents();
        now += milliseconds;
        advanceAnimation();
    }

  private:
    QVariantAnimation pulse;
    qint64 now{0};
};

class TestSwitch : public NToggleSwitch {
  public:
    qreal thumbRadius() const { return d_ptr->property("thumbRadius").toReal(); }
    qreal thumbCenter() const { return d_ptr->property("thumbCenterX").toReal(); }
    qreal thumbStretch() const { return d_ptr->property("thumbStretchFactor").toReal(); }
};

class tst_NToggleSwitch : public QObject {
    Q_OBJECT

  private slots:
    void hoverRestarts() {
        AnimationClock clock;
        TestSwitch widget;
        QEnterEvent enter(QPointF(3, 3), QPointF(3, 3), QPointF(3, 3));
        QEvent leave(QEvent::Leave);
        for (int cycle = 0; cycle < 2; ++cycle) {
            for (int i = 0; i < 100; ++i) {
                QApplication::sendEvent(&widget, &enter);
                QApplication::sendEvent(&widget, &leave);
            }
            QApplication::sendEvent(&widget, &enter);
            clock.advanceBy(200);
            QCOMPARE(widget.thumbRadius(), 7.2);
            QApplication::sendEvent(&widget, &leave);
            clock.advanceBy(200);
            QCOMPARE(widget.thumbRadius(), 6.0);
        }
        QVERIFY(!widget.isChecked());
    }

    void clicksAfterRestart() {
        AnimationClock clock;
        TestSwitch widget;
        QSignalSpy changed(&widget, &NToggleSwitch::checkedChanged);
        const QPoint pos(8, 8);
        QTest::mousePress(&widget, Qt::LeftButton, Qt::NoModifier, pos);
        clock.advanceBy(50);
        QVERIFY(widget.thumbStretch() > 1.0);
        QTest::mouseRelease(&widget, Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, pos);
        QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, pos);
        clock.advanceBy(200);
        QCOMPARE(widget.thumbCenter(), 30.0);
        QCOMPARE(widget.thumbStretch(), 1.0);
        QCOMPARE(changed.size(), 3);
        QVERIFY(widget.isChecked());

        QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, pos);
        clock.advanceBy(200);
        QCOMPARE(widget.thumbCenter(), 10.0);
        QCOMPARE(changed.size(), 4);
        QVERIFY(!widget.isChecked());
    }
};

QTEST_MAIN(tst_NToggleSwitch)
#include "tst_ntoggleswitch.moc"
