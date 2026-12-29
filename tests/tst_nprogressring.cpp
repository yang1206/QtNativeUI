#include <QTest>
#include <QtNativeUI/NProgressRing.h>

#include "nprogressring_p.h"

namespace {
class Ring : public NProgressRing {
  public:
    using NProgressRing::NProgressRing;

    QVariantAnimation* loop() const {
        for (auto* animation : d_ptr->findChildren<QVariantAnimation*>()) {
            if (animation->loopCount() < 0)
                return animation;
        }
        return nullptr;
    }
};
} // namespace

class tst_NProgressRing : public QObject {
    Q_OBJECT

  private slots:
    void hidingPreservesPhase() {
        QWidget panel;
        Ring    ring(&panel);
        auto*   loop = ring.loop();
        QVERIFY(loop);
        ring.setIndeterminate(true);
        ring.grab();
        QCOMPARE(loop->state(), QAbstractAnimation::Stopped);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        loop->setCurrentTime(725);
        const auto frame = ring.grab().toImage();
        panel.hide();
        QCOMPARE(loop->state(), QAbstractAnimation::Paused);
        QVERIFY(!ring.isPaused());
        QCOMPARE(ring.grab().toImage(), frame);
        ring.pause();
        ring.resume();
        QCOMPARE(loop->state(), QAbstractAnimation::Paused);
        panel.show();
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        QCOMPARE(loop->currentTime(), 725);
        QCOMPARE(ring.grab().toImage(), frame);
        QTRY_VERIFY(ring.grab().toImage() != frame);
    }

    void rangeChangesStopLoop() {
        Ring  ring;
        auto* loop = ring.loop();
        QVERIFY(loop);
        ring.setIndeterminate(true);
        ring.show();
        QVERIFY(QTest::qWaitForWindowExposed(&ring));
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        ring.setRange(0, 100);
        ring.setValue(100);
        QCOMPARE(loop->state(), QAbstractAnimation::Stopped);
        QTRY_COMPARE(ring.progressPosition(), 1.0);
        ring.setMinimum(100);
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        ring.setMinimum(0);
        QCOMPARE(loop->state(), QAbstractAnimation::Stopped);
        ring.setMaximum(-1);
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        ring.setMaximum(100);
        QCOMPARE(loop->state(), QAbstractAnimation::Stopped);
    }

    void visibilityRespectsUserState() {
        Ring  ring;
        auto* loop = ring.loop();
        QVERIFY(loop);
        ring.setIndeterminate(true);
        ring.show();
        QVERIFY(QTest::qWaitForWindowExposed(&ring));
        ring.pause();
        ring.hide();
        ring.show();
        QVERIFY(ring.isPaused());
        QCOMPARE(loop->state(), QAbstractAnimation::Paused);
        ring.resume();
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        ring.error();
        ring.hide();
        ring.show();
        QVERIFY(ring.isError());
        QCOMPARE(loop->state(), QAbstractAnimation::Stopped);
        ring.hide();
        ring.setError(false);
        QVERIFY(loop->state() != QAbstractAnimation::Running);
        ring.show();
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
        ring.setAnimationEnabled(false);
        QVERIFY(loop->state() != QAbstractAnimation::Running);
        ring.setAnimationEnabled(true);
        QCOMPARE(loop->state(), QAbstractAnimation::Running);
    }
};

QTEST_MAIN(tst_NProgressRing)
#include "tst_nprogressring.moc"
