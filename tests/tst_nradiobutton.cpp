// SPDX-License-Identifier: GPL-3.0-only

#include <QPointer>
#include <QTest>

#include "nradiobutton_p.h"

class TestRadioButton : public NRadioButton {
  public:
    QPropertyAnimation* innerCircleAnimation() const { return d_ptr->_innerCircleAnimation; }
};

class tst_NRadioButton : public QObject {
    Q_OBJECT

  private slots:
    void releasesAnimation_data() {
        QTest::addColumn<bool>("start");
        QTest::newRow("idle") << false;
        QTest::newRow("running") << true;
    }

    void releasesAnimation() {
        QFETCH(bool, start);
        QPointer<QPropertyAnimation> animation;
        {
            TestRadioButton button;
            animation = button.innerCircleAnimation();
            QVERIFY(animation);
            if (start) {
                button.setChecked(true);
                QCOMPARE(animation->state(), QAbstractAnimation::Running);
            }
        }
        QVERIFY(animation.isNull());
    }
};

QTEST_MAIN(tst_NRadioButton)
#include "tst_nradiobutton.moc"
