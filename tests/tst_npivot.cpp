#include <QImage>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QTest>
#include <QtNativeUI/NPivot.h>

namespace {
class RightWidget : public QWidget {
  public:
    QSize sizeHint() const override {
        ++measurements;
        return {42, 20};
    }
    mutable int measurements = 0;
};
} // namespace

class TestNPivot : public QObject {
    Q_OBJECT

  private slots:
    void layoutAndHitTesting_data() {
        QTest::addColumn<int>("alignment");
        QTest::addColumn<int>("offset");
        QTest::newRow("left") << int(NPivotType::Left) << 0;
        QTest::newRow("center") << int(NPivotType::Center) << 25;
        QTest::newRow("right") << int(NPivotType::Right) << 51;
    }

    void layoutAndHitTesting() {
        QFETCH(int, alignment);
        QFETCH(int, offset);
        QWidget     host;
        NPivot      pivot(&host);
        RightWidget right;
        pivot.addRightWidget(&right, 7);
        pivot.setAlignment(static_cast<NPivotType::Alignment>(alignment));
        pivot.setItemFont(QFont(QStringLiteral("Sans Serif"), 10));
        pivot.setItemSpacing(13);
        pivot.setIconSpacing(5);
        QPixmap icon(16, 16);
        icon.fill(Qt::magenta);
        for (int i = 0; i < 32; ++i) {
            pivot.addItem(i % 2 ? QIcon(icon) : QIcon(), QString::number(i));
            if (i % 3 == 0)
                pivot.setItemBadge(i, i + 1);
        }
        const int total = pivot.sizeHint().width();
        // Window managers can constrain a wide top-level window. Keep the
        // tested geometry on a child and expose its right edge for clicks.
        const QSize pivotSize(total + 51 + right.sizeHint().width() + 7, 40);
        host.resize(320, 80);
        pivot.resize(pivotSize);
        pivot.move(host.width() - pivot.width(), 0);
        host.show();
        QCoreApplication::processEvents();
        QCOMPARE(pivot.size(), pivotSize);

        const int last = pivot.count() - 1;
        const int lastWidth =
            16 + pivot.getIconSpacing() + QFontMetrics(pivot.itemFont()).horizontalAdvance(pivot.itemText(last));
        const int x = offset + total - lastWidth;
        QImage image(pivot.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        right.measurements = 0;
        pivot.render(&image);
        // Measuring the right area once per item would repeat the whole alignment calculation.
        QVERIFY(right.measurements <= 1);
        QCOMPARE(image.pixelColor(x + 8, 18), QColor(Qt::magenta));

        const QPoint pos(x + lastWidth - 1, 20);
        QVERIFY(pivot.visibleRegion().contains(QPoint(x - 1, 20)));
        QVERIFY(pivot.visibleRegion().contains(pos));
        QMouseEvent  move(QEvent::MouseMove, pos, pivot.mapToGlobal(pos), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        right.measurements = 0;
        QCoreApplication::sendEvent(&pivot, &move);
        QVERIFY(right.measurements <= 2);
        QTest::mouseClick(&pivot, Qt::LeftButton, Qt::NoModifier, QPoint(x - 1, 20));
        QCOMPARE(pivot.currentIndex(), 0);
        QTest::mouseClick(&pivot, Qt::LeftButton, Qt::NoModifier, pos);
        QCOMPARE(pivot.currentIndex(), last);
        for (auto* animation : pivot.findChildren<QPropertyAnimation*>())
            animation->setCurrentTime(animation->duration());
        QCOMPARE(pivot.indicatorX(), qreal(x));
        QCOMPARE(pivot.indicatorWidth(), qreal(lastWidth));
    }

    void itemWidthsTrackChanges() {
        NPivot pivot;
        pivot.setItemFont(QFont(QStringLiteral("Sans Serif"), 10));
        pivot.addItem(QString::number(123456));
        pivot.addItem(QString::number(987654));
        auto check = [&] {
            const QFontMetrics fm(pivot.itemFont());
            int width = pivot.getItemSpacing() + fm.horizontalAdvance(pivot.itemText(0)) +
                        fm.horizontalAdvance(pivot.itemText(1));
            if (pivot.itemBadge(0) > 0)
                width += pivot.getBadgeSize() + 4;
            if (!pivot.itemIcon(1).isNull())
                width += 16 + pivot.getIconSpacing();
            QCOMPARE(pivot.sizeHint().width(), width);
            QCOMPARE(pivot.minimumSizeHint().width(), width);
        };
        check();
        pivot.setItemText(1, QString(17, QLatin1Char('W')));
        check();
        pivot.setItemFont(QFont(QStringLiteral("Sans Serif"), 18));
        check();
        pivot.setItemBadge(0, 4);
        QPixmap pixmap(16, 16);
        pixmap.fill(Qt::magenta);
        pivot.setItemIcon(1, QIcon(pixmap));
        check();
        pivot.setBadgeSize(28);
        pivot.setIconSpacing(10);
        check();
        pivot.removeItem(1);
        pivot.insertItem(0, QString::number(7));
        pivot.clearItemBadge(1);
        check();
    }
};

QTEST_MAIN(TestNPivot)
#include "tst_npivot.moc"
