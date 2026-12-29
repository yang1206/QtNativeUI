#include <QImage>
#include <QPainter>
#include <QStyleOptionSlider>
#include <QTest>
#include <QtNativeUI/NSlider.h>
#include <limits>

class tst_NSlider : public QObject {
    Q_OBJECT

  private slots:
    void denseTicks_data() {
        QTest::addColumn<bool>("vertical");
        QTest::addColumn<bool>("upsideDown");
        QTest::addColumn<int>("remainder");
        QTest::newRow("horizontal") << false << false << 0;
        QTest::newRow("horizontal-inexact") << false << true << 1;
        QTest::newRow("vertical") << true << false << 0;
        QTest::newRow("vertical-inexact") << true << true << 2;
    }

    void denseTicks() {
        QFETCH(bool, vertical);
        QFETCH(bool, upsideDown);
        QFETCH(int, remainder);
        NSlider slider(vertical ? Qt::Vertical : Qt::Horizontal);
        const QColor ink(23, 101, 213, 9);
        slider.setLightTickColor(ink);
        slider.setDarkTickColor(ink);
        // Leave the tick marks clear of the handle, so the reference can draw them last.
        slider.setTrackHeight(24);
        slider.setThumbDiameter(20);
        slider.setTickLength(6);
        slider.setTickThickness(1);
        QStyleOptionSlider option;
        option.initFrom(&slider);
        option.rect = QRect(0, 0, 80, 80);
        option.orientation = slider.orientation();
        option.upsideDown = upsideDown;
        option.maximum = std::numeric_limits<int>::max();
        option.minimum = option.maximum - 39600 - remainder;
        option.sliderPosition = option.sliderValue = option.minimum + 19800;
        option.tickInterval = 3;
        option.tickPosition = QSlider::TicksBothSides;
        option.subControls = QStyle::SC_SliderGroove | QStyle::SC_SliderHandle;

        QImage expected(100, 100, QImage::Format_ARGB32_Premultiplied);
        expected.setDevicePixelRatio(1.25);
        expected.fill(QColor(110, 60, 10, 130));
        QImage actual = expected;
        QPainter reference(&expected);
        slider.style()->drawComplexControl(QStyle::CC_Slider, &option, &reference, &slider);
        reference.setRenderHint(QPainter::Antialiasing);
        reference.setPen(QPen(ink, 1));
        const int range = option.maximum - option.minimum;
        for (int i = 0; i <= range; i += option.tickInterval) {
            const int offset = int(44 * (double(i) / range));
            if (vertical) {
                const int y = upsideDown ? 18 + offset : 62 - offset;
                reference.drawLine(24, y, 18, y);
                reference.drawLine(56, y, 62, y);
            } else {
                const int x = 18 + offset;
                reference.drawLine(x, 24, x, 18);
                reference.drawLine(x, 56, x, 62);
            }
        }
        reference.end();
        option.subControls |= QStyle::SC_SliderTickmarks;
        QPainter painter(&actual);
        slider.style()->drawComplexControl(QStyle::CC_Slider, &option, &painter, &slider);
        painter.end();
        QCOMPARE(actual, expected);
    }
};

QTEST_MAIN(tst_NSlider)
#include "tst_nslider.moc"
