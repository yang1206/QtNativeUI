#include <QActionGroup>
#include <QAccessible>
#include <QApplication>
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QGraphicsEffect>
#include <QKeySequence>
#include <QMainWindow>
#include <QPainter>
#include <QPointer>
#include <QScreen>
#include <QSignalSpy>
#include <QTest>
#include <QStyleOptionMenuItem>
#include <algorithm>
#include <QtNativeUI/NMenu.h>
#include <QtNativeUI/NDropDownButton.h>
#include <QtNativeUI/NDoubleSpinBox.h>
#include <QtNativeUI/NLineEdit.h>
#include <QtNativeUI/NMenuBar.h>
#include <QtNativeUI/NSpinBox.h>

class tst_NMenu : public QObject {
    Q_OBJECT

  private slots:
    void initTestCase();
    void cleanupTestCase();
    void disabledAnimationLeavesMenuOpaque();
    void quickReopenKeepsPosition();
    void checkmarkWithIcon_data();
    void checkmarkWithIcon();
    void anchoredMenuFlipsAboveAtScreenEdge();
    void destroyedMenuClearsDropDownButton();
    void keyboardNavigation_data();
    void keyboardNavigation();
    void radioItemsAreExclusive();
    void radioItemsShowSelectedDot();
    void editorContextMenuRunsActionAndDisposes_data();
    void editorContextMenuRunsActionAndDisposes();
    void tooltipAndShortcutDisplay();
    void windowShortcutWhenMenuIsClosed();
    void accessibleActionStates();
    void longMenuScrollsToLastItem();
    void firstPaintBenchmark_data();
    void firstPaintBenchmark();

  private:
    bool nativeMenuEffect = false;
};

void tst_NMenu::initTestCase() {
    // These cases exercise the library animation, independently of the desktop effect.
    nativeMenuEffect = QApplication::isEffectEnabled(Qt::UI_AnimateMenu);
    QApplication::setEffectEnabled(Qt::UI_AnimateMenu, false);
}

void tst_NMenu::cleanupTestCase() {
    QApplication::setEffectEnabled(Qt::UI_AnimateMenu, nativeMenuEffect);
}

void tst_NMenu::disabledAnimationLeavesMenuOpaque() {
    NMenu menu;
    menu.addItem(QStringLiteral("Open"));
    menu.setDropDownAnimation(false);
    menu.popup(QPoint(160, 160));
    QVERIFY(menu.isVisible());
    QCOMPARE(menu.windowOpacity(), 1.0);
    QVERIFY(!menu.graphicsEffect());
}

void tst_NMenu::quickReopenKeepsPosition() {
    NMenu menu;
    menu.addItem(QStringLiteral("Open"));
    menu.setDropDownAnimation(true);
    const QPoint first(100, 100);
    const QPoint second(200, 180);
    menu.popup(first);
    QCOMPARE(menu.pos(), first);
    menu.hide();
    menu.popup(second);
    QCOMPARE(menu.pos(), second);
    menu.setDropDownAnimation(false);
    QCOMPARE(menu.windowOpacity(), 1.0);
    QTest::qWait(350);
    QCOMPARE(menu.pos(), second);
}

void tst_NMenu::checkmarkWithIcon_data() {
    QTest::addColumn<Qt::LayoutDirection>("direction");
    QTest::newRow("LTR") << Qt::LeftToRight;
    QTest::newRow("RTL") << Qt::RightToLeft;
}

void tst_NMenu::checkmarkWithIcon() {
    QFETCH(Qt::LayoutDirection, direction);
    NMenu menu;
    menu.setLayoutDirection(direction);
    QAction* action = menu.addCheckableItem(QStringLiteral("Mark"), false);
    QPixmap icon(16, 16);
    icon.fill(Qt::magenta);
    action->setIcon(QIcon(icon));
    menu.popup(QPoint(160, 160));
    const auto unchecked = menu.grab().toImage();
    action->setChecked(true);
    const auto checked = menu.grab().toImage();
    const QRect row = menu.actionGeometry(action);
    // The first column is reserved for the checkmark, with the icon in its own column.
    const int firstColumnX = direction == Qt::LeftToRight ? row.left() + 8 : row.right() - 8 - 17;
    const qreal dpr = checked.devicePixelRatio();
    const QRect mark = QRect(QPoint(firstColumnX, row.center().y() - 8) * dpr, QSize(18, 16) * dpr);
    int differing = 0;
    int magenta = 0;
    for (int y = mark.top(); y <= mark.bottom(); ++y)
        for (int x = mark.left(); x <= mark.right(); ++x) {
            differing += checked.pixel(x, y) != unchecked.pixel(x, y);
            magenta += checked.pixelColor(x, y) == Qt::magenta;
        }
    QVERIFY(differing > 0);
    QCOMPARE(magenta, 0);
    QCOMPARE(checked.pixelColor(QPoint(direction == Qt::LeftToRight ? row.left() + 43 : row.right() - 43,
                                     row.center().y()) * dpr), QColor(Qt::magenta));
}

void tst_NMenu::anchoredMenuFlipsAboveAtScreenEdge() {
    QWidget anchor;
    anchor.setWindowFlags(Qt::FramelessWindowHint);
    anchor.setLayoutDirection(Qt::RightToLeft);
    const QRect bounds = anchor.screen()->availableGeometry();
    anchor.setGeometry(bounds.center().x(), bounds.bottom() - 36, 160, 32);
    anchor.show();

    NMenu menu(&anchor);
    menu.addItem(QStringLiteral("Open"));
    menu.addItem(QStringLiteral("Save"));
    menu.popupAt(&anchor);
    QVERIFY(menu.isVisible());
    const QRect anchorRect(anchor.mapToGlobal(QPoint()), anchor.size());
    QCOMPARE(menu.geometry().right(), anchorRect.right());
    QCOMPARE(menu.geometry().bottom() + 1, anchorRect.top());
    QVERIFY(bounds.contains(menu.geometry()));
}

void tst_NMenu::destroyedMenuClearsDropDownButton() {
    NDropDownButton button;
    auto* menu = new NMenu;
    button.setMenu(menu);
    delete menu;
    QVERIFY(!button.menu());
    button.click();
}

void tst_NMenu::keyboardNavigation_data() {
    checkmarkWithIcon_data();
}

void tst_NMenu::keyboardNavigation() {
    QFETCH(Qt::LayoutDirection, direction);
    NMenu menu;
    menu.setLayoutDirection(direction);
    auto* first = menu.addItem(QStringLiteral("&Open"));
    auto* disabled = menu.addItem(QStringLiteral("Disabled"));
    disabled->setEnabled(false);
    auto* submenu = menu.addSubMenu(QStringLiteral("&More"));
    submenu->addItem(QStringLiteral("&Details"));
    menu.popup(QPoint(160, 160));
    menu.setActiveAction(first);
    QTest::keyClick(&menu, Qt::Key_Down);
    QCOMPARE(menu.activeAction(), submenu->menuAction());
    QTest::keyClick(&menu, direction == Qt::RightToLeft ? Qt::Key_Left : Qt::Key_Right);
    QTRY_VERIFY(submenu->isVisible());
    QTest::keyClick(submenu, Qt::Key_Escape);
    QTRY_VERIFY(!submenu->isVisible());
    QVERIFY(menu.isVisible());
    QSignalSpy triggered(first, &QAction::triggered);
    if (QKeySequence::mnemonic(first->text()).isEmpty()) {
        // macOS disables menu mnemonics by default.
        QTest::keyClick(&menu, Qt::Key_Up);
        QCOMPARE(menu.activeAction(), first);
        QTest::keyClick(&menu, Qt::Key_Return);
    } else {
        QTest::keyClick(&menu, Qt::Key_O);
    }
    QCOMPARE(triggered.count(), 1);
    QVERIFY(!menu.isVisible());
}

void tst_NMenu::radioItemsAreExclusive() {
    NMenu menu;
    QActionGroup group(&menu);
    auto* first = menu.addRadioItem(QStringLiteral("First"), group, true);
    auto* second = menu.addRadioItem(QStringLiteral("Second"), group);
    auto* independent = menu.addCheckableItem(QStringLiteral("Independent"), true);
    auto* defaultItem = menu.addRadioItem(QStringLiteral("Default"), group, true);
    QCOMPARE(group.checkedAction(), defaultItem);
    QVERIFY(!first->isChecked());

    menu.popup(QPoint(160, 160));
    menu.setActiveAction(second);
    QTest::keyClick(&menu, Qt::Key_Return);
    QVERIFY(!menu.isVisible());
    QCOMPARE(group.checkedAction(), second);
    QVERIFY(!defaultItem->isChecked());
    second->trigger();
    QVERIFY(second->isChecked());
    QVERIFY(independent->isChecked());
}

void tst_NMenu::radioItemsShowSelectedDot() {
    NMenu menu;
    QActionGroup group(&menu);
    auto* action = menu.addRadioItem(QStringLiteral("Option"), group);
    menu.popup(QPoint(160, 160));
    const auto unchecked = menu.grab().toImage();
    action->setChecked(true);
    const auto checked = menu.grab().toImage();
    const QRect row = menu.actionGeometry(action);
    const QPoint center(row.left() + 17, row.center().y());
    const qreal dpr = checked.devicePixelRatio();
    QVERIFY(checked.pixelColor(center * dpr) != unchecked.pixelColor(center * dpr));
    const QColor background = unchecked.pixelColor(center * dpr);
    int ringPixels = 0;
    for (int offset = 4; offset <= 8; ++offset) {
        const QPoint edge = (center + QPoint(0, offset)) * dpr;
        const QColor ringColor = unchecked.pixelColor(edge);
        QCOMPARE(checked.pixelColor(edge), ringColor);
        ringPixels += ringColor != background;
    }
    QVERIFY(ringPixels > 0);
}

void tst_NMenu::editorContextMenuRunsActionAndDisposes_data() {
    QTest::addColumn<int>("control");
    QTest::newRow("line") << 0;
    QTest::newRow("spin") << 1;
    QTest::newRow("doubleSpin") << 2;
}

void tst_NMenu::editorContextMenuRunsActionAndDisposes() {
    QFETCH(int, control);
    NLineEdit line;
    NSpinBox spin;
    NDoubleSpinBox doubleSpin;
    line.setText(QStringLiteral("Select this"));
    spin.setValue(42);
    doubleSpin.setValue(42.5);
    const QList<QWidget*> fields{&line, &spin, &doubleSpin};
    const QList<QLineEdit*> editors{&line, spin.getLineEdit(), doubleSpin.getLineEdit()};
    QWidget* field = fields.at(control);
    QLineEdit* editor = editors.at(control);
    field->show();
    field->activateWindow();
    field->setFocus();
    if (QGuiApplication::platformName() != QStringLiteral("offscreen"))
        QTRY_VERIFY(field->hasFocus() || editor->hasFocus());
    editor->deselect();
    const QPoint point = field->rect().center();
    QContextMenuEvent event(QContextMenuEvent::Keyboard, point, field->mapToGlobal(point));
    event.ignore();
    QApplication::sendEvent(field, &event);
    QVERIFY(event.isAccepted());
    QPointer<NMenu> menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    menu->setActiveAction(menu->actions().last());
    QTest::keyClick(menu, Qt::Key_Return);
    QCOMPARE(editor->selectedText(), editor->text());
    QTRY_VERIFY(menu.isNull());
    if (QGuiApplication::platformName() != QStringLiteral("offscreen"))
        QTRY_VERIFY(field->hasFocus() || editor->hasFocus());
}

void tst_NMenu::tooltipAndShortcutDisplay() {
    class InspectableMenu : public NMenu {
      public:
        using NMenu::initStyleOption;
    } menu;
    auto* action = menu.addItem(QStringLiteral("Open"), QKeySequence(QStringLiteral("Ctrl+Shift+Y")));
    menu.setItemToolTip(action, QStringLiteral("Open a file"));
    QCOMPARE(action->toolTip(), QStringLiteral("Open a file"));
    QVERIFY(menu.toolTipsVisible());
    QVERIFY(action->isShortcutVisibleInContextMenu());

    QStyleOptionMenuItem option;
    menu.initStyleOption(&option, action);
    QVERIFY(option.text.contains(u'\t'));
    QVERIFY(option.text.endsWith(action->shortcut().toString(QKeySequence::NativeText)));
}

void tst_NMenu::windowShortcutWhenMenuIsClosed() {
    QMainWindow owner;
    owner.resize(300, 200);
    auto* editor = new NLineEdit(&owner);
    owner.setCentralWidget(editor);
    auto* bar = new NMenuBar(&owner);
    bar->setNativeMenuBar(false);
    owner.setMenuBar(bar);
    auto* menu = bar->addMenu(QStringLiteral("&File"));
    auto* action = menu->addItem(QStringLiteral("Open"), QKeySequence(QStringLiteral("Ctrl+Shift+Y")));
    owner.addAction(action);
    QSignalSpy triggered(action, &QAction::triggered);
    owner.show();
    QWidget other;
    other.show();
    other.activateWindow();
    QTRY_VERIFY(other.isActiveWindow());
    QTest::keyClick(&other, Qt::Key_Y, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(triggered.count(), 0);
    owner.activateWindow();
    QTRY_VERIFY(owner.isActiveWindow());
    editor->setFocus();
    QTRY_VERIFY(editor->hasFocus());
    QVERIFY(!menu->isVisible());
    QAction control(&owner);
    control.setShortcut(action->shortcut());
    owner.addAction(&control);
    action->setEnabled(false);
    QSignalSpy controlTriggered(&control, &QAction::triggered);
    QTest::keyClick(editor, Qt::Key_Y, Qt::ControlModifier | Qt::ShiftModifier);
    if (controlTriggered.isEmpty())
        QSKIP("This platform did not dispatch the synthetic shortcut to a plain window action.");
    owner.removeAction(&control);
    action->setEnabled(true);
    QTest::keyClick(editor, Qt::Key_Y, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(triggered.count(), 1);
    action->setEnabled(false);
    QTest::keyClick(editor, Qt::Key_Y, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(triggered.count(), 1);
}

void tst_NMenu::accessibleActionStates() {
    NMenu menu;
    auto* checked = menu.addCheckableItem(QStringLiteral("Enabled toggle"), true);
    QActionGroup group(&menu);
    auto* radio = menu.addRadioItem(QStringLiteral("Choice"), group, true);
    auto* disabled = menu.addItem(QStringLiteral("Unavailable"));
    disabled->setEnabled(false);
    auto* accessible = QAccessible::queryAccessibleInterface(&menu);
    QVERIFY(accessible);
    QCOMPARE(accessible->childCount(), 3);
    QVERIFY(accessible->child(0)->state().checkable);
    QVERIFY(accessible->child(0)->state().checked);
    QVERIFY(!accessible->child(0)->state().disabled);
    QVERIFY(accessible->child(1)->state().checkable);
    QVERIFY(accessible->child(1)->state().checked);
    QVERIFY(accessible->child(2)->state().disabled);
    QVERIFY(!accessible->child(2)->state().checkable);
    checked->setChecked(false);
    QVERIFY(!accessible->child(0)->state().checked);
    QVERIFY(radio->isChecked());
}

void tst_NMenu::longMenuScrollsToLastItem() {
    NMenu menu;
    for (int i = 0; i < 100; ++i)
        menu.addItem(QStringLiteral("Command %1").arg(i));
    menu.popup(QPoint(120, 160));
    const QRect bounds = menu.screen()->geometry();
    QVERIFY2(bounds.contains(menu.geometry()),
             qPrintable(QStringLiteral("menu %1,%2 %3×%4, screen %5,%6 %7×%8")
                            .arg(menu.x()).arg(menu.y()).arg(menu.width()).arg(menu.height())
                            .arg(bounds.x()).arg(bounds.y()).arg(bounds.width()).arg(bounds.height())));
    const auto actions = menu.actions();
    QCOMPARE(menu.actionGeometry(actions.first()).left(), menu.actionGeometry(actions.last()).left());
    menu.setActiveAction(actions.last());
    QTRY_VERIFY(menu.rect().contains(menu.actionGeometry(actions.last()).center()));
    QSignalSpy triggered(actions.last(), &QAction::triggered);
    QTest::keyClick(&menu, Qt::Key_Return);
    QCOMPARE(triggered.count(), 1);
}

void tst_NMenu::firstPaintBenchmark_data() {
    QTest::addColumn<int>("items");
    QTest::newRow("context") << 10;
    QTest::newRow("with-submenus") << 40;
}

void tst_NMenu::firstPaintBenchmark() {
    if (!qEnvironmentVariableIsSet("QTNATIVEUI_MENU_BENCH"))
        QSKIP("Set QTNATIVEUI_MENU_BENCH to measure time to first paint.");
    QFETCH(int, items);
    class PaintProbe : public NMenu {
      public:
        const QElapsedTimer* timer = nullptr;
        qint64 firstPaint = -1;
      protected:
        void paintEvent(QPaintEvent* event) override {
            NMenu::paintEvent(event);
            if (firstPaint < 0)
                firstPaint = timer->nsecsElapsed();
        }
    };
    QList<qint64> timings;
    for (int sample = 0; sample < 33; ++sample) {
        QElapsedTimer timer;
        timer.start();
        PaintProbe menu;
        menu.timer = &timer;
        for (int i = 0; i < items; ++i) {
            const QString label = QStringLiteral("Command %1").arg(i);
            if (items > 10 && i % 8 == 0) {
                auto* submenu = menu.addSubMenu(label, NRegularIconType::FolderOpen16Regular);
                submenu->addItem(QStringLiteral("Details"));
            } else {
                menu.addItem(label, NRegularIconType::DocumentAdd16Regular);
            }
        }
        menu.popup(QPoint(160, 140));
        while (menu.firstPaint < 0 && timer.elapsed() < 1000)
            QCoreApplication::processEvents(QEventLoop::AllEvents);
        QVERIFY(menu.firstPaint >= 0);
        if (sample >= 3)
            timings.append(menu.firstPaint);
        menu.close();
    }
    std::sort(timings.begin(), timings.end());
    qInfo() << "FIRST_PAINT" << items << "median_ms" << (timings[14] + timings[15]) / 2000000.0
            << "p90_ms" << timings[26] / 1000000.0;
}

QTEST_MAIN(tst_NMenu)
#include "tst_nmenu.moc"
