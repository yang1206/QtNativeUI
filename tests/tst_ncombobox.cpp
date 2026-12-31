#include <QAbstractItemView>
#include <QApplication>
#include <QElapsedTimer>
#include <QGraphicsEffect>
#include <QListView>
#include <QPainter>
#include <QScopeGuard>
#include <QScreen>
#include <QScrollBar>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStyleOptionComboBox>
#include <QTest>
#include <QVariantAnimation>
#include <QtNativeUI/NComboBox.h>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

class TestComboBox : public NComboBox {
  public:
    using NComboBox::hidePopup;
    using NComboBox::initStyleOption;
    using NComboBox::NComboBox;
    using NComboBox::showPopup;
};

class tst_NComboBox : public QObject {
    Q_OBJECT

  private slots:
    void styleIsOwnedByCombo();
    void bottomEdgeAndReopenUseQtGeometry();
    void scrollBarRequiresOverflow();
    void popupVisibilityTracksRealWindow();
    void popupRevealReleasesItsEffect();
    void rightToLeftMirrorsArrow();
    void displaysModelIcons();
    void longLabelTracksStyleInputs();
    void customViewUsesItsRowHeights();
    void sizeAdjustPolicyBoundsWidth();
};

void tst_NComboBox::styleIsOwnedByCombo() {
    auto*        applicationStyle = QApplication::style();
    QObject*     originalParent   = applicationStyle->parent();
    TestComboBox combo;
    QCOMPARE(applicationStyle->parent(), originalParent);
    QCOMPARE(combo.style()->parent(), &combo);
}

void tst_NComboBox::bottomEdgeAndReopenUseQtGeometry() {
    TestComboBox combo;
    combo.setWindowFlags(Qt::FramelessWindowHint);
    const QRect bounds = combo.screen()->availableGeometry();
    combo.setGeometry(bounds.center().x(), bounds.bottom() - 40, 190, 35);
    for (int i = 0; i < 24; ++i)
        combo.addItem(QStringLiteral("Option %1").arg(i));
    combo.setMaxVisibleItems(3);
    combo.show();
    combo.showPopup();
    QTRY_VERIFY(combo.view()->isVisible());
    QWidget* popup = combo.view()->window();
    QVERIFY(popup->testAttribute(Qt::WA_TranslucentBackground));
#ifdef Q_OS_WIN
    QVERIFY(popup->windowFlags().testFlag(Qt::FramelessWindowHint));
    QVERIFY(popup->windowFlags().testFlag(Qt::NoDropShadowWindowHint));
#endif
    const QRect shortPopup = popup->geometry();
    QVERIFY(bounds.contains(shortPopup));
    QVERIFY(shortPopup.bottom() <= combo.mapToGlobal(QPoint()).y());
    combo.hidePopup();
    combo.setMaxVisibleItems(6);
    combo.showPopup();
    QTRY_VERIFY(combo.view()->isVisible());
    QVERIFY(popup->height() > shortPopup.height());
    QVERIFY(bounds.contains(popup->geometry()));
    QVERIFY(popup->minimumHeight() != popup->maximumHeight());
}

void tst_NComboBox::scrollBarRequiresOverflow() {
    TestComboBox combo;
    combo.addItems({QStringLiteral("One"),
                    QStringLiteral("Two"),
                    QStringLiteral("Three"),
                    QStringLiteral("Four"),
                    QStringLiteral("Five")});
    combo.setMaxVisibleItems(5);
    combo.resize(200, 35);
    combo.show();
    combo.showPopup();
    QTRY_VERIFY(combo.view()->isVisible());
    auto* scrollBar = combo.view()->verticalScrollBar();
    QCOMPARE(scrollBar->maximum(), scrollBar->minimum());
    QVERIFY(!scrollBar->isVisible());

    combo.hidePopup();
    combo.addItem(QStringLiteral("Six"));
    combo.showPopup();
    QTRY_VERIFY(scrollBar->isVisible());
    QVERIFY(scrollBar->maximum() > scrollBar->minimum());
}

void tst_NComboBox::popupVisibilityTracksRealWindow() {
    TestComboBox combo;
    QVERIFY(combo.metaObject()->indexOfProperty("popupVisible") >= 0);
    QSignalSpy visibility(&combo, SIGNAL(popupVisibleChanged(bool)));
    combo.show();
    combo.showPopup();
    QVERIFY(!combo.property("popupVisible").toBool());
    QCOMPARE(visibility.count(), 0);
    combo.addItems({QStringLiteral("One"), QStringLiteral("Two")});
    combo.showPopup();
    QTRY_VERIFY(combo.isPopupVisible());
    QTRY_COMPARE(visibility.count(), 1);
    QTest::keyClick(combo.view(), Qt::Key_Escape);
    QTRY_VERIFY(!combo.property("popupVisible").toBool());
    QTRY_COMPARE(visibility.count(), 2);
}

void tst_NComboBox::popupRevealReleasesItsEffect() {
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("This test exercises the Windows popup transition.");
#ifdef Q_OS_WIN
    BOOL systemAnimations = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &systemAnimations, 0) && !systemAnimations)
        QSKIP("Windows client-area animations are disabled.");
#endif
    const bool qtComboEffect = QApplication::isEffectEnabled(Qt::UI_AnimateCombo);
    const auto restoreEffect =
        qScopeGuard([qtComboEffect] { QApplication::setEffectEnabled(Qt::UI_AnimateCombo, qtComboEffect); });
    QApplication::setEffectEnabled(Qt::UI_AnimateCombo, false);
    TestComboBox combo;
    combo.addItems({QStringLiteral("One"), QStringLiteral("Two"), QStringLiteral("Three")});
    combo.resize(200, 35);
    combo.show();
    QVERIFY(QTest::qWaitForWindowExposed(&combo));
    combo.showPopup();
    QWidget*     popup    = combo.view()->window();
    const QPoint position = popup->pos();
    auto*        effect   = popup->graphicsEffect();
    QVERIFY(effect && effect->isEnabled());
    auto* motion = effect->findChild<QVariantAnimation*>();
    QVERIFY(motion);
    motion->pause();
    const QImage opening = popup->grab().toImage();
    const qreal  dpr     = opening.devicePixelRatio();
    const QPoint top     = QPoint(popup->width() - 25, 12) * dpr;
    const QPoint bottom  = QPoint(popup->width() - 25, popup->height() - 12) * dpr;
    QVERIFY(opening.pixelColor(top).alpha() > 0);
    QCOMPARE(opening.pixelColor(bottom).alpha(), 0);
    motion->resume();
    class PaintCounter : public QObject {
      public:
        int  paints = 0;
        bool eventFilter(QObject*, QEvent* event) override {
            if (event->type() == QEvent::Paint)
                ++paints;
            return false;
        }
    } counter;
    combo.view()->viewport()->installEventFilter(&counter);
    QElapsedTimer timer;
    timer.start();
    QSignalSpy frames(motion, &QVariantAnimation::valueChanged);
    QTRY_VERIFY(!effect->isEnabled());
    QVERIFY(frames.size() > 1);
    QVERIFY(counter.paints < frames.size());
    QVERIFY(popup->grab().toImage().pixelColor(bottom).alpha() > 0);
    qInfo() << "Popup reveal:" << frames.size() << "animation updates," << counter.paints << "list paints,"
            << timer.elapsed() << "ms including test polling";
    QCOMPARE(popup->pos(), position);
    combo.hidePopup();
    combo.showPopup();
    combo.hidePopup();
    QVERIFY(!effect->isEnabled());
    combo.showPopup();
    QCOMPARE(popup->graphicsEffect(), effect);
    QVERIFY(effect->isEnabled());
    QTRY_VERIFY(!effect->isEnabled());
    QCOMPARE(popup->pos(), position);
}

void tst_NComboBox::rightToLeftMirrorsArrow() {
    TestComboBox combo;
    combo.resize(160, 40);
    QStyleOptionComboBox option;
    combo.initStyleOption(&option);
    const auto ltr = combo.style()->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, &combo);
    combo.setLayoutDirection(Qt::RightToLeft);
    combo.initStyleOption(&option);
    const auto rtl = combo.style()->subControlRect(QStyle::CC_ComboBox, &option, QStyle::SC_ComboBoxArrow, &combo);
    QCOMPARE(rtl, QStyle::visualRect(Qt::RightToLeft, combo.rect(), ltr));
}

void tst_NComboBox::displaysModelIcons() {
    TestComboBox combo;
    QPixmap      icon(16, 16);
    icon.fill(Qt::magenta);
    combo.addItem(QIcon(icon), QStringLiteral("Item with icon"));
    combo.resize(200, 35);
    combo.show();
    const auto hasIcon = [](const QImage& frame) {
        for (int y = 0; y < frame.height(); ++y)
            for (int x = 0; x < frame.width(); ++x)
                if (frame.pixelColor(x, y) == Qt::magenta)
                    return true;
        return false;
    };
    QVERIFY(hasIcon(combo.grab().toImage()));
    combo.showPopup();
    QTRY_VERIFY(combo.isPopupVisible());
    QVERIFY(hasIcon(combo.view()->viewport()->grab().toImage()));
}

void tst_NComboBox::longLabelTracksStyleInputs() {
    TestComboBox combo;
    QStyleOptionComboBox option;
    combo.initStyleOption(&option);
    option.rect = QRect(0, 0, 280, 40);
    QFont font = combo.font();
    font.setPixelSize(16);
    const auto render = [&](const TestComboBox& box) {
        QImage frame(option.rect.size(), QImage::Format_ARGB32_Premultiplied);
        frame.fill(Qt::transparent);
        QPainter painter(&frame);
        painter.setFont(font);
        box.style()->drawControl(QStyle::CE_ComboBoxLabel, &option, &painter, &box);
        painter.end();
        return frame;
    };
    QString text(512, u'W');
    option.currentText = QString::fromRawData(text.constData(), text.size());
    const auto before = render(combo);
    QCOMPARE(render(combo), before);
    option.currentText.clear();
    text[0] = u'i';
    option.currentText = QString::fromRawData(text.constData(), text.size());
    QCOMPARE(render(combo), render(TestComboBox{}));
    QVERIFY(render(combo) != before);
    option.rect.setWidth(160);
    QCOMPARE(render(combo), render(TestComboBox{}));
    font.setPixelSize(21);
    QCOMPARE(render(combo), render(TestComboBox{}));
    option.direction = Qt::RightToLeft;
    QCOMPARE(render(combo), render(TestComboBox{}));
    option.currentText = QStringLiteral("世界 e\u0301 العربية ").repeated(40);
    QCOMPARE(render(combo), render(TestComboBox{}));
}

void tst_NComboBox::customViewUsesItsRowHeights() {
    TestComboBox       combo;
    QStandardItemModel model(3, 1);
    for (int i = 0; i < model.rowCount(); ++i) {
        model.setData(model.index(i, 0), QStringLiteral("Row %1").arg(i));
        model.setData(model.index(i, 0), QSize(100, 24 + 30 * i), Qt::SizeHintRole);
    }
    combo.setModel(&model);
    combo.setView(new QListView);
    combo.setMaxVisibleItems(2);
    combo.resize(200, 35);
    combo.show();
    combo.showPopup();
    QTRY_VERIFY(combo.isPopupVisible());
    const auto first  = combo.view()->visualRect(model.index(0, 0));
    const auto second = combo.view()->visualRect(model.index(1, 0));
    QCOMPARE(first.height(), 24);
    QCOMPARE(second.height(), 54);
    QVERIFY(combo.view()->viewport()->rect().contains(second.center()));
    combo.hidePopup();
    QVERIFY(!combo.isPopupVisible());
}

void tst_NComboBox::sizeAdjustPolicyBoundsWidth() {
    TestComboBox combo;
    combo.addItem(QString(160, u'W'));
    combo.setSizeAdjustPolicy(QComboBox::AdjustToContents);
    const int contentWidth = combo.sizeHint().width();
    combo.setMinimumContentsLength(12);
    combo.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    QVERIFY(combo.sizeHint().width() < contentWidth);
}

QTEST_MAIN(tst_NComboBox)
#include "tst_ncombobox.moc"
