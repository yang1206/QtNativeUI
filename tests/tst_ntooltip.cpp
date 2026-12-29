#include <QApplication>
#include <QEnterEvent>
#include <QPointer>
#include <QPushButton>
#include <QScreen>
#include <QScopeGuard>
#include <QStyleHints>
#include <QTest>
#include <QtNativeUI/NToolTip.h>

class TestNToolTip : public QObject {
    Q_OBJECT

  private slots:
    void firstHoverUsesFinalSize();
    void delayedHoverChecksCurrentText();
    void showTextFollowsOwnerWindow();
    void screenEdgeUsesOppositeSide();
    void visibleHoverTracksText();
    void customPaddingUpdatesSize();
    void longTextWraps();
    void keyboardFocusShowsAndDismisses();
};

void TestNToolTip::firstHoverUsesFinalSize() {
    QWidget window;
    const QRect available = QApplication::primaryScreen()->availableGeometry();
    window.setGeometry(QRect(available.center() - QPoint(100, 60), QSize(200, 120)));
    QWidget anchor(&window);
    anchor.setGeometry(40, 45, 120, 30);
    anchor.setToolTip(QStringLiteral("Hover tooltip"));
    NToolTipFilter filter(&anchor, 0, NToolTipPosition::TOP);
    window.show();

    const QPoint local = anchor.rect().center();
    const QPoint global = anchor.mapToGlobal(local);
    QEnterEvent enter(local, window.mapFromGlobal(global), global);
    QApplication::sendEvent(&anchor, &enter);
    NToolTip* tip = nullptr;
    QTRY_VERIFY((tip = window.findChild<NToolTip*>()) && tip->isVisible());

    const QPoint anchorOrigin = anchor.mapToGlobal(QPoint());
    const QPoint expected(anchorOrigin.x() + anchor.width() / 2 - tip->width() / 2,
                          anchorOrigin.y() - tip->height());
    const QPoint first = tip->mapToGlobal(QPoint());
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(&anchor, &leave);
    QVERIFY(!tip->isVisible());
    QApplication::sendEvent(&anchor, &enter);
    QTRY_VERIFY(tip->isVisible());
    QCOMPARE(tip->mapToGlobal(QPoint()), expected);
    QCOMPARE(first, expected);
}

void TestNToolTip::delayedHoverChecksCurrentText() {
    QWidget window;
    QWidget anchor(&window);
    anchor.setToolTip(QStringLiteral("Temporary tooltip"));
    NToolTipFilter filter(&anchor, 0);
    window.show();
    QEnterEvent enter(QPointF(1, 1), QPointF(1, 1), anchor.mapToGlobal(QPoint(1, 1)));
    QApplication::sendEvent(&anchor, &enter);
    anchor.setToolTip(QString());
    // Run the pending hover timer before asserting that no empty popup was shown.
    QTest::qWait(20);
    const auto* tip = window.findChild<NToolTip*>();
    QVERIFY(!tip || !tip->isVisible());
}

void TestNToolTip::showTextFollowsOwnerWindow() {
    QWidget firstWindow;
    QWidget secondWindow;
    NToolTip::showText(QStringLiteral("First"), &firstWindow);
    QPointer<NToolTip> firstTip = firstWindow.findChild<NToolTip*>();
    QVERIFY(firstTip && firstTip->isVisible());

    NToolTip::showText(QStringLiteral("Second"), &secondWindow);
    const auto* secondTip = secondWindow.findChild<NToolTip*>();
    QVERIFY(secondTip && secondTip->isVisible());
    QCOMPARE(secondTip->text(), QStringLiteral("Second"));
    QVERIFY(!firstTip || !firstTip->isVisible());
}

void TestNToolTip::screenEdgeUsesOppositeSide() {
    const QRect screen = QApplication::primaryScreen()->availableGeometry();
    QWidget anchor;
    anchor.setWindowFlags(Qt::FramelessWindowHint);
    anchor.setGeometry(screen.center().x() - 60, screen.top() + 2, 120, 30);
    anchor.show();
    NToolTip tip(QStringLiteral("Near the top"), &anchor);
    tip.adjustPosition(&anchor, NToolTipPosition::TOP);
    tip.show();
    const QRect geometry(tip.mapToGlobal(QPoint()), tip.size());
    QVERIFY(screen.contains(geometry));
    QCOMPARE(geometry.top(), anchor.mapToGlobal(QPoint(0, anchor.height())).y());
}

void TestNToolTip::visibleHoverTracksText() {
    QWidget window;
    const QRect available = QApplication::primaryScreen()->availableGeometry();
    window.setGeometry(QRect(available.center() - QPoint(150, 80), QSize(300, 160)));
    QPushButton anchor(&window);
    anchor.setGeometry(90, 60, 120, 30);
    anchor.setToolTip(QStringLiteral("Short"));
    NToolTipFilter filter(&anchor, 0);
    window.show();
    const QPoint local = anchor.rect().center();
    QEnterEvent enter(local, anchor.mapTo(&window, local), anchor.mapToGlobal(local));
    QApplication::sendEvent(&anchor, &enter);
    NToolTip* tip = nullptr;
    QTRY_VERIFY((tip = window.findChild<NToolTip*>()) && tip->isVisible());

    const QString updated = QStringLiteral("New hint with more detail");
    anchor.setToolTip(updated);
    QCOMPARE(tip->text(), updated);
    const int anchorCenter = anchor.mapToGlobal(QPoint(anchor.width() / 2, 0)).x();
    QCOMPARE(tip->mapToGlobal(QPoint(tip->width() / 2, 0)).x(), anchorCenter);
    anchor.setEnabled(false);
    QVERIFY(!tip->isVisible());
}

void TestNToolTip::customPaddingUpdatesSize() {
    NToolTip tip(QStringLiteral("Styled hint"));
    tip.setDuration(0);
    tip.show();
    const QSize original = tip.size();
    tip.setContentPadding(tip.getContentPadding() + 12);
    QVERIFY(tip.width() > original.width());
    QVERIFY(tip.height() > original.height());
}

void TestNToolTip::longTextWraps() {
    NToolTip tip(QStringLiteral("Short hint"));
    tip.setDuration(0);
    tip.show();
    const QSize shortSize = tip.size();
    tip.setText(QStringLiteral("A longer explanation with several words. ").repeated(8).trimmed());
    QVERIFY(tip.width() <= 360);
    QVERIFY(tip.height() > shortSize.height());
    const int wrappedWidth = tip.width();
    tip.setText(QStringLiteral("Short hint"));
    QVERIFY(tip.width() < wrappedWidth);
    QCOMPARE(tip.height(), shortSize.height());
}

void TestNToolTip::keyboardFocusShowsAndDismisses() {
    if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
        QSKIP("Requires native window activation and keyboard focus traversal.");
    // Tab traversal can be limited to text controls by the macOS keyboard settings.
    auto* hints = QGuiApplication::styleHints();
    const auto previous = hints->tabFocusBehavior();
    const auto restore = qScopeGuard([=] { hints->setTabFocusBehavior(previous); });
    hints->setTabFocusBehavior(Qt::TabFocusAllControls);
    QWidget window;
    QPushButton first(&window);
    QPushButton second(&window);
    second.move(0, 40);
    second.setToolTip(QStringLiteral("Keyboard hint"));
    NToolTipFilter filter(&second, 0);
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    first.setFocus();
    QTRY_COMPARE(QApplication::focusWidget(), &first);
    QTest::keyClick(&first, Qt::Key_Tab);
    QTRY_COMPARE(QApplication::focusWidget(), &second);
    NToolTip* tip = nullptr;
    QTRY_VERIFY((tip = window.findChild<NToolTip*>()) && tip->isVisible());
    QCOMPARE(QApplication::focusWidget(), &second);

    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(&second, &leave);
    QVERIFY(tip->isVisible());
    QTest::keyClick(&second, Qt::Key_Escape);
    QVERIFY(!tip->isVisible());

    QTest::keyClick(&second, Qt::Key_Backtab);
    QTRY_COMPARE(QApplication::focusWidget(), &first);
    QTest::keyClick(&first, Qt::Key_Tab);
    QTRY_VERIFY(tip->isVisible());
    QTest::keyClick(&second, Qt::Key_Tab);
    QTRY_COMPARE(QApplication::focusWidget(), &first);
    QVERIFY(!tip->isVisible());
}

QTEST_MAIN(TestNToolTip)
#include "tst_ntooltip.moc"
