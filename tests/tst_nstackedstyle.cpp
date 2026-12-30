#include <QTest>
#include <QtNativeUI/NStackedWidget.h>

class PaintCounter : public QObject {
  public:
    int paints = 0;

  protected:
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::Paint)
            ++paints;
        return false;
    }
};

class CountingStack : public NStackedWidget {
  public:
    int paints = 0;

  protected:
    void paintEvent(QPaintEvent* event) override {
        ++paints;
        NStackedWidget::paintEvent(event);
    }
};

class tst_NStackedStyle : public QObject {
    Q_OBJECT

  private slots:
    void repeatedSettingsDoNotRepaint() {
        NStackedWidget stack;
        PaintCounter counter;
        stack.installEventFilter(&counter);
        stack.addWidget(new QWidget);
        stack.resize(300, 200);
        const QColor color = QColor::fromRgba64(1000, 2000, 3000, 32000);
        stack.setBackGroundColor(color);
        stack.setBorderRadius(12);
        stack.show();
        QTRY_VERIFY(counter.paints > 0);
        QCoreApplication::sendPostedEvents(&stack, QEvent::UpdateRequest);
        counter.paints = 0;

        stack.setBackGroundColor(color);
        stack.setBorderRadius(12);
        QCoreApplication::sendPostedEvents(&stack, QEvent::UpdateRequest);
        QCOMPARE(counter.paints, 0);

        stack.setBorderRadius(0);
        QCOMPARE(stack.borderRadius(), 0);
        QTRY_VERIFY(counter.paints > 0);
        counter.paints = 0;
        const QColor next = QColor::fromRgba64(1001, 2000, 3000, 32001);
        stack.setBackGroundColor(next);
        QCOMPARE(stack.backgroundColor(), next);
        QTRY_VERIFY(counter.paints > 0);
    }

    void derivedWidgetsStillRepaint() {
        CountingStack stack;
        stack.setBackGroundColor(Qt::red);
        stack.show();
        QTRY_VERIFY(stack.paints > 0);

        stack.paints = 0;
        stack.setBorderRadius(stack.borderRadius());
        QTRY_VERIFY(stack.paints > 0);

        stack.paints = 0;
        stack.setBackGroundColor(stack.backgroundColor());
        QTRY_VERIFY(stack.paints > 0);
    }

    void preservesColorRepresentation() {
        NStackedWidget stack;
        const QColor rgb(Qt::red);
        stack.setBackGroundColor(rgb);
        stack.setBackGroundColor(rgb.toHsv());
        QCOMPARE(stack.backgroundColor().spec(), QColor::Hsv);
        stack.setBackGroundColor(QColor());
        QVERIFY(!stack.backgroundColor().isValid());
        stack.setBackGroundColor(Qt::transparent);
        QVERIFY(stack.backgroundColor().isValid());
        QCOMPARE(stack.backgroundColor().alpha(), 0);
    }
};

QTEST_MAIN(tst_NStackedStyle)
#include "tst_nstackedstyle.moc"
