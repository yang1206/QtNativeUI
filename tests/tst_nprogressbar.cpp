#include <QImage>
#include <QPainter>
#include <QTest>
#include <QtNativeUI/NProgressBar.h>

class TestProgressBar : public NProgressBar {
  public:
    QImage paintedText() {
        QImage image(size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        drawText(&painter);
        painter.end();
        return image;
    }
};

class tst_NProgressBar : public QObject {
    Q_OBJECT

  private slots:
    void formatsNonZeroMinimum();
    void busyTextIsEmpty();
    void followsAcceptedValue();
    void animationStops();
    void busyAnimationStopsAndResumes();
};

void tst_NProgressBar::formatsNonZeroMinimum() {
    TestProgressBar bar;
    bar.resize(240, 32);
    bar.setRange(50, 150);
    bar.setValue(75);
    bar.setFormat(QStringLiteral("%p%"));
    const QImage actual = bar.paintedText();
    bar.setFormat(QStringLiteral("25%"));
    QCOMPARE(actual, bar.paintedText());
}

void tst_NProgressBar::busyTextIsEmpty() {
    TestProgressBar bar;
    bar.resize(240, 32);
    bar.setIndeterminate(true);
    bar.setFormat(QStringLiteral("%p%"));
    QImage blank(bar.size(), QImage::Format_ARGB32_Premultiplied);
    blank.fill(Qt::transparent);
    QCOMPARE(bar.paintedText(), blank);
}

void tst_NProgressBar::followsAcceptedValue() {
    NProgressBar bar;
    bar.setAnimationEnabled(false);
    bar.setValue(40);
    bar.setValue(120);
    QCOMPARE(bar.value(), 40);
    QCOMPARE(bar.progressPosition(), 0.4);

    QProgressBar* base = &bar;
    base->setValue(60);
    QCOMPARE(bar.progressPosition(), 0.6);

    base->setRange(0, 120);
    bar.grab();
    QCOMPARE(bar.progressPosition(), 0.5);

    base->setRange(60, 60);
    bar.grab();
    QVERIFY(!bar.isIndeterminate());
    QCOMPARE(bar.progressPosition(), 1.0);
}

void tst_NProgressBar::animationStops() {
    NProgressBar bar;
    bar.setAnimationDuration(1000);
    bar.show();
    bar.setValue(100);
    QTRY_VERIFY(bar.progressPosition() > 0.0);
    bar.setAnimationEnabled(false);
    QCOMPARE(bar.progressPosition(), 1.0);

    bar.setAnimationEnabled(true);
    bar.setValue(0);
    QTRY_VERIFY(bar.progressPosition() < 1.0);
    bar.setPaused(true);
    const qreal paused = bar.progressPosition();
    bar.setValue(50);
    bar.resize(bar.width() + 1, bar.height());
    QTest::qWait(80);
    QCOMPARE(bar.progressPosition(), paused);

    bar.resume();
    bar.hide();
    QCOMPARE(bar.progressPosition(), 0.5);
}

void tst_NProgressBar::busyAnimationStopsAndResumes() {
    NProgressBar bar;
    bar.resize(240, 16);
    bar.setIndeterminate(true);
    bar.show();
    const QImage opening = bar.grab().toImage();
    QTRY_VERIFY(bar.grab().toImage() != opening);

    bar.setError(true);
    bar.resize(260, 16);
    const QImage error = bar.grab().toImage();
    QTest::qWait(80);
    QCOMPARE(bar.grab().toImage(), error);

    bar.setAnimationEnabled(false);
    bar.resume();
    const QImage still = bar.grab().toImage();
    QTest::qWait(80);
    QCOMPARE(bar.grab().toImage(), still);

    bar.hide();
    bar.setAnimationEnabled(true);
    bar.show();
    const QImage reopened = bar.grab().toImage();
    QTRY_VERIFY(bar.grab().toImage() != reopened);
}

QTEST_MAIN(tst_NProgressBar)

#include "tst_nprogressbar.moc"
