#include <QPointer>
#include <QTest>
#include <QtNativeUI/NInfoBar.h>

class tst_NInfoBar : public QObject {
    Q_OBJECT

  private slots:
    void followsHostDuringEntry();
    void isolatesHostsAndCompactsStack();
    void wrapsInsideNarrowHost();
    void autoDismissesAndCloses();
    void survivesHostDestruction();
    void repaintNotification();
};

void tst_NInfoBar::followsHostDuringEntry() {
    QWidget host;
    host.resize(640, 480);
    host.show();
    auto* bar = NInfoBar::information(NInfoBarType::BottomRight, "Title", "Message", 0, &host);
    host.resize(800, 560);
    QTRY_COMPARE(host.width() - bar->geometry().right() - 1, 20);
    QCOMPARE(host.height() - bar->geometry().bottom() - 1, 20);

    const QPoint localPosition = bar->pos();
    host.move(host.pos() + QPoint(50, 30));
    QCOMPARE(bar->mapToGlobal(QPoint()), host.mapToGlobal(localPosition));

    auto* side = NInfoBar::information(NInfoBarType::Left, "Title", "Message", 0, &host);
    QTRY_COMPARE(side->x(), 20);
    host.resize(700, 420);
    QCOMPARE(side->y(), host.height() / 2);
}

void tst_NInfoBar::isolatesHostsAndCompactsStack() {
    QWidget firstHost;
    QWidget secondHost;
    firstHost.resize(640, 480);
    secondHost.resize(640, 480);
    firstHost.show();
    secondHost.show();
    QPointer<NInfoBar> first    = NInfoBar::information(NInfoBarType::Top, "First", "Message", 0, &firstHost);
    auto*              next     = NInfoBar::information(NInfoBarType::Top, "Next", "Message", 0, &firstHost);
    auto*              separate = NInfoBar::information(NInfoBarType::Top, "Separate", "Message", 0, &secondHost);
    QTRY_COMPARE(next->y(), 125);
    QTRY_COMPARE(separate->y(), 50);
    first->dismiss();
    QTRY_VERIFY(first.isNull());
    QTRY_COMPARE(next->y(), 50);
    QCOMPARE(separate->y(), 50);
}

void tst_NInfoBar::wrapsInsideNarrowHost() {
    QWidget host;
    host.resize(260, 480);
    host.show();
    auto* bar = NInfoBar::warning(NInfoBarType::Top, "Title", "First line\nSecond line\nThird line", 0, &host);
    QTRY_COMPARE(bar->y(), 50);
    QVERIFY(host.rect().contains(bar->geometry()));
    QVERIFY(bar->height() > 60);
}

void tst_NInfoBar::autoDismissesAndCloses() {
    QWidget host;
    host.resize(640, 480);
    host.show();
    QPointer<NInfoBar> timed = NInfoBar::information(NInfoBarType::Top, "Timed", "Message", 30, &host);
    QTRY_VERIFY(timed.isNull());
    QPointer<NInfoBar> manual = NInfoBar::information(NInfoBarType::Top, "Manual", "Message", 0, &host);
    manual->close();
    QTRY_VERIFY(manual.isNull());
}

void tst_NInfoBar::survivesHostDestruction() {
    QPointer<NInfoBar> old;
    {
        QWidget host;
        host.resize(640, 480);
        host.show();
        old = NInfoBar::information(NInfoBarType::Top, "Old", "Message", 1000, &host);
        NInfoBar::information(NInfoBarType::Top, "Another", "Message", 1000, &host);
    }
    QVERIFY(old.isNull());

    QWidget host;
    host.resize(640, 480);
    host.show();
    auto* bar = NInfoBar::information(NInfoBarType::Top, "New", "Message", 0, &host);
    QTRY_COMPARE(bar->y(), 50);
}

void tst_NInfoBar::repaintNotification() {
    QWidget host;
    host.resize(640, 480);
    host.show();
    auto* bar = NInfoBar::success(NInfoBarType::Top, "Saved", "Your changes were saved.", 0, &host);
    QTRY_COMPARE(bar->y(), 50);
    const qreal dpr = bar->devicePixelRatioF();
    QPixmap     frame(bar->size() * dpr);
    frame.setDevicePixelRatio(dpr);
    QBENCHMARK { bar->render(&frame); }
    QPointer<NInfoBar> guard = bar;
    bar->dismiss();
    QTRY_VERIFY(guard.isNull());
}

QTEST_MAIN(tst_NInfoBar)

#include "tst_ninfobar.moc"
