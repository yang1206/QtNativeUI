#include <QApplication>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>

#include <QtNativeUI/NMainWindow.h>
#include <QtNativeUI/NWindowBar.h>
#include <QtNativeUI/NTheme.h>
#include <QtNativeUI/NDialog.h>
#include <QWKWidgets/widgetwindowagent.h>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

namespace {
class TopLevelShowRecorder : public QObject {
  public:
    QStringList shownWindows;

    bool eventFilter(QObject* object, QEvent* event) override {
        if (event->type() == QEvent::Show) {
            if (auto* widget = qobject_cast<QWidget*>(object); widget && widget->isWindow()) {
                shownWindows.append(QStringLiteral("%1 %2x%3")
                    .arg(QString::fromLatin1(widget->metaObject()->className()))
                    .arg(widget->width()).arg(widget->height()));
            }
        }
        return false;
    }
};

void drainDeferredDeletes() {
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}
}

class TestNMainWindow : public QObject {
    Q_OBJECT

  private slots:
    void customTitleBarClearsDefaultBar();
    void resetTitleBarRestoresDefault();
    void settingCurrentTitleBarKeepsItAlive();
    void oldTitleBarCannotOperateWindow();
    void deletingTitleBarClearsAccessors();
    void replacingButtonReplacesLayoutAndGetter();
    void customTitleBarButtonOperatesWindow();
    void replacingCustomButtonDisconnectsOldButton();
    void settingCurrentMenuBarKeepsItAlive();
    void replacingEachDefaultButton_data();
    void replacingEachDefaultButton();
    void changingBarDirectlyUpdatesWindow();
    void addedWidgetsAndMenusAreInteractive();
    void changingTitleBarClearsNativeRegistrations();
    void removingDefaultButtonDisconnectsIt();
    void settingCurrentButtonDoesNotDuplicateOperation();
    void customButtonMustBelongToTitleBar();
    void aButtonCannotHaveTwoRoles();
    void hostMayBeDestroyedBeforeBar();
    void titleBarCallbackMayDeleteWindow();
    void titleBarCallbackMayReplaceTitleBar();
    void buttonCallbackMayDeleteWindow();
    void buttonCallbackMayReplaceButton();
    void nativeButtonHitTests_data();
    void nativeButtonHitTests();
    void nativeInteractiveWidgetHitTest();
    void activeTitleBarCannotBeSharedByWindows();
    void activeButtonCannotBeSharedByWindows();
    void pinStateInitializationDoesNotTriggerUserActions_data();
    void pinStateInitializationDoesNotTriggerUserActions();
    void customButtonsPerformWindowOperations_data();
    void customButtonsPerformWindowOperations();
    void detachedWidgetCanBeUnregistered();
    void constructionDoesNotShowTopLevelWindows_data();
    void constructionDoesNotShowTopLevelWindows();
};

void TestNMainWindow::customTitleBarClearsDefaultBar() {
    NMainWindow window;
    QPointer<NWindowBar> original = window.windowBar();
    auto* custom = new QWidget;
    window.setTitleBarWidget(custom);
    drainDeferredDeletes();

    QVERIFY(original.isNull());
    QCOMPARE(window.titleBarWidget(), custom);
    QCOMPARE(window.windowBar(), nullptr);
    QCOMPARE(window.systemButton(NMainWindow::Close), nullptr);
    QCOMPARE(window.menuBar(), nullptr);
}

void TestNMainWindow::resetTitleBarRestoresDefault() {
    NMainWindow window;
    QPointer<QWidget> custom = new QWidget;
    window.setTitleBarWidget(custom);
    window.setTitleBarWidget(nullptr);
    drainDeferredDeletes();

    QVERIFY(custom.isNull());
    QVERIFY(window.windowBar());
    QCOMPARE(window.titleBarWidget(), window.windowBar());
#ifndef Q_OS_MAC
    QVERIFY(window.systemButton(NMainWindow::Close));
#endif
}

void TestNMainWindow::settingCurrentTitleBarKeepsItAlive() {
    NMainWindow window;
    QPointer<NWindowBar> original = window.windowBar();
    window.setTitleBarWidget(original);
    window.setTitleBarWidget(original);
    drainDeferredDeletes();

    QVERIFY(original);
    QCOMPARE(window.windowBar(), original.data());
    QCOMPARE(window.titleBarWidget(), original.data());
}

void TestNMainWindow::oldTitleBarCannotOperateWindow() {
    NMainWindow window;
    auto* original = window.windowBar();
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);
    window.setTitleBarWidget(new QWidget);
    original->maximizeRequested();

    QCOMPARE(maximized.size(), 0);
    QVERIFY(!window.isMaximized());
}

void TestNMainWindow::deletingTitleBarClearsAccessors() {
    NMainWindow window;
    delete window.titleBarWidget();

    QCOMPARE(window.titleBarWidget(), nullptr);
    QCOMPARE(window.windowBar(), nullptr);
    QCOMPARE(window.systemButton(NMainWindow::Close), nullptr);
}

void TestNMainWindow::replacingButtonReplacesLayoutAndGetter() {
#ifdef Q_OS_MAC
    QSKIP("The default macOS title bar uses native system buttons.");
#endif
    NMainWindow window;
    QPointer<QAbstractButton> original = window.systemButton(NMainWindow::Maximize);
    auto* replacement = new QPushButton("Maximize");
    window.setSystemButton(NMainWindow::Maximize, replacement);

    QCOMPARE(static_cast<QAbstractButton*>(window.systemButton(NMainWindow::Maximize)), replacement);
    QCOMPARE(replacement->parentWidget(), window.windowBar());
    QVERIFY(window.windowBar()->isAncestorOf(replacement));
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);
    replacement->click();
    QCOMPARE(maximized.size(), 1);
    QVERIFY(window.isMaximized());
    drainDeferredDeletes();
    QVERIFY(original.isNull());
}

void TestNMainWindow::customTitleBarButtonOperatesWindow() {
    NMainWindow window;
    auto* custom = new QWidget;
    auto* layout = new QHBoxLayout(custom);
    auto* maximize = new QPushButton("Maximize");
    layout->addWidget(maximize);
    window.setTitleBarWidget(custom);
    window.setSystemButton(NMainWindow::Maximize, maximize);
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);

    maximize->click();
    QCOMPARE(maximized.size(), 1);
    QVERIFY(window.isMaximized());
    maximize->click();
    QCOMPARE(maximized.size(), 2);
    QVERIFY(!window.isMaximized());
}

void TestNMainWindow::replacingCustomButtonDisconnectsOldButton() {
    NMainWindow window;
    auto* custom = new QWidget;
    auto* layout = new QHBoxLayout(custom);
    auto* original = new QPushButton("Old");
    auto* replacement = new QPushButton("New");
    layout->addWidget(original);
    layout->addWidget(replacement);
    window.setTitleBarWidget(custom);
    window.setSystemButton(NMainWindow::Maximize, original);
    window.setSystemButton(NMainWindow::Maximize, replacement);
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);

    original->click();
    QCOMPARE(maximized.size(), 0);
    replacement->click();
    QCOMPARE(maximized.size(), 1);
    window.setSystemButton(NMainWindow::Maximize, nullptr);
    replacement->click();
    QCOMPARE(maximized.size(), 1);
}

void TestNMainWindow::settingCurrentMenuBarKeepsItAlive() {
    NMainWindow window;
    QPointer<QMenuBar> menu = new QMenuBar;
    window.setMenuBar(menu);
    window.setMenuBar(menu);
    drainDeferredDeletes();

    QVERIFY(menu);
    QCOMPARE(window.menuBar(), menu.data());
}

void TestNMainWindow::replacingEachDefaultButton_data() {
    QTest::addColumn<int>("role");
    QTest::addColumn<int>("nativeRole");
    QTest::newRow("icon") << int(NMainWindow::WindowIcon) << int(QWK::WindowAgentBase::WindowIcon);
    QTest::newRow("minimize") << int(NMainWindow::Minimize) << int(QWK::WindowAgentBase::Minimize);
    QTest::newRow("maximize") << int(NMainWindow::Maximize) << int(QWK::WindowAgentBase::Maximize);
    QTest::newRow("close") << int(NMainWindow::Close) << int(QWK::WindowAgentBase::Close);
    QTest::newRow("pin") << int(NMainWindow::Pin) << int(QWK::WindowAgentBase::Unknown);
    QTest::newRow("theme") << int(NMainWindow::Theme) << int(QWK::WindowAgentBase::Unknown);
}

void TestNMainWindow::replacingEachDefaultButton() {
#ifdef Q_OS_MAC
    QSKIP("The default macOS title bar uses native system buttons.");
#endif
    QFETCH(int, role);
    QFETCH(int, nativeRole);
    NMainWindow window;
    const auto type = static_cast<NMainWindow::SystemButtonType>(role);
    QPointer<QAbstractButton> original = window.systemButton(type);
    auto* replacement = new QPushButton("Replacement");
    window.setSystemButton(type, replacement);

    QCOMPARE(window.systemButton(type), replacement);
    QCOMPARE(replacement->parentWidget(), window.windowBar());
    if (nativeRole == QWK::WindowAgentBase::Unknown) {
        QVERIFY(window.windowAgent()->isHitTestVisible(replacement));
        QVERIFY(!window.windowAgent()->isHitTestVisible(original));
    } else {
        QCOMPARE(window.windowAgent()->systemButton(static_cast<QWK::WindowAgentBase::SystemButton>(nativeRole)), replacement);
    }
    drainDeferredDeletes();
    QVERIFY(original.isNull());
    delete replacement;
    QCOMPARE(window.systemButton(type), nullptr);
}

void TestNMainWindow::changingBarDirectlyUpdatesWindow() {
    NMainWindow window;
    auto* replacement = new QPushButton("Maximize");
    window.windowBar()->setSystemButton(NWindowButton::Maximize, replacement);
    QCOMPARE(window.systemButton(NMainWindow::Maximize), replacement);
#ifndef Q_OS_MAC
    QCOMPARE(window.windowAgent()->systemButton(QWK::WindowAgentBase::Maximize), replacement);
#endif
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);
    replacement->click();
    QCOMPARE(maximized.size(), 1);
}

void TestNMainWindow::addedWidgetsAndMenusAreInteractive() {
    NMainWindow window;
    auto* bar = new NWindowBar;
    auto* before = new QLineEdit;
    auto* menu = new QMenuBar;
    bar->addWidget(before);
    bar->setMenuBar(menu);
    window.setTitleBarWidget(bar);
    QVERIFY(window.windowAgent()->isHitTestVisible(before));
    QVERIFY(window.windowAgent()->isHitTestVisible(menu));

    auto* after = new QLineEdit;
    bar->insertWidget(0, after);
    QVERIFY(window.windowAgent()->isHitTestVisible(after));
    auto* replacement = new QMenuBar;
    bar->setMenuBar(replacement);
    QVERIFY(window.windowAgent()->isHitTestVisible(replacement));
    QVERIFY(!window.windowAgent()->isHitTestVisible(menu));
    QCOMPARE(window.menuBar(), replacement);
    bar->setMenuBar(nullptr);
    QVERIFY(!window.windowAgent()->isHitTestVisible(replacement));
    QCOMPARE(window.menuBar(), nullptr);
}

void TestNMainWindow::changingTitleBarClearsNativeRegistrations() {
    NMainWindow window;
    auto* field = new QLineEdit;
    window.windowBar()->addWidget(field);
    auto* custom = new QWidget;
    window.setTitleBarWidget(custom);

    QCOMPARE(window.windowAgent()->titleBar(), custom);
    QVERIFY(!window.windowAgent()->isHitTestVisible(field));
    for (const auto role : {QWK::WindowAgentBase::WindowIcon, QWK::WindowAgentBase::Minimize,
                            QWK::WindowAgentBase::Maximize, QWK::WindowAgentBase::Close}) {
        QCOMPARE(window.windowAgent()->systemButton(role), nullptr);
    }
}

void TestNMainWindow::removingDefaultButtonDisconnectsIt() {
#ifdef Q_OS_MAC
    QSKIP("The default macOS title bar uses native system buttons.");
#endif
    NMainWindow window;
    QPointer<QAbstractButton> original = window.systemButton(NMainWindow::Maximize);
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);
    window.setSystemButton(NMainWindow::Maximize, nullptr);
    QCOMPARE(window.systemButton(NMainWindow::Maximize), nullptr);
    QCOMPARE(window.windowAgent()->systemButton(QWK::WindowAgentBase::Maximize), nullptr);
    original->click();
    QCOMPARE(maximized.size(), 0);
    drainDeferredDeletes();
    QVERIFY(original.isNull());
}

void TestNMainWindow::settingCurrentButtonDoesNotDuplicateOperation() {
    NMainWindow window;
    auto* custom = new QWidget;
    auto* button = new QPushButton("Maximize", custom);
    window.setTitleBarWidget(custom);
    for (int i = 0; i < 5; ++i)
        window.setSystemButton(NMainWindow::Maximize, button);
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);
    button->click();
    QCOMPARE(maximized.size(), 1);
}

void TestNMainWindow::customButtonMustBelongToTitleBar() {
    NMainWindow window;
    window.setTitleBarWidget(new QWidget);
    QPushButton unrelated;
    window.setSystemButton(NMainWindow::Close, &unrelated);
    QCOMPARE(window.systemButton(NMainWindow::Close), nullptr);
    QVERIFY(!window.windowAgent()->isHitTestVisible(&unrelated));
}

void TestNMainWindow::aButtonCannotHaveTwoRoles() {
    NMainWindow window;
    auto* custom = new QWidget;
    auto* button = new QPushButton("Maximize", custom);
    window.setTitleBarWidget(custom);
    window.setSystemButton(NMainWindow::Maximize, button);
    window.setSystemButton(NMainWindow::Close, button);
    QCOMPARE(window.systemButton(NMainWindow::Maximize), button);
    QCOMPARE(window.systemButton(NMainWindow::Close), nullptr);
}

void TestNMainWindow::hostMayBeDestroyedBeforeBar() {
    NWindowBar bar;
    auto* host = new QWidget;
    bar.setHostWidget(host);
    delete host;
    QCOMPARE(bar.hostWidget(), nullptr);
    QWidget other;
    other.setWindowTitle("Other");
    bar.setHostWidget(&other);
    QCOMPARE(bar.title(), QStringLiteral("Other"));
}

void TestNMainWindow::titleBarCallbackMayDeleteWindow() {
    QPointer<NMainWindow> window = new NMainWindow;
    connect(window->windowAgent(), &QWK::WidgetWindowAgent::titleBarChanged, window, [window] {
        delete window.data();
    });
    window->setTitleBarWidget(new QWidget);
    QVERIFY(window.isNull());
}

void TestNMainWindow::titleBarCallbackMayReplaceTitleBar() {
    NMainWindow window;
    auto* finalBar = new NWindowBar;
    bool replaced = false;
    connect(window.windowAgent(), &QWK::WidgetWindowAgent::titleBarChanged, &window, [&] {
        if (!replaced) {
            replaced = true;
            window.setTitleBarWidget(finalBar);
        }
    });
    window.setTitleBarWidget(new QWidget);
    QCOMPARE(window.windowBar(), finalBar);
    QCOMPARE(window.windowAgent()->titleBar(), finalBar);
#ifndef Q_OS_MAC
    QCOMPARE(window.windowAgent()->systemButton(QWK::WindowAgentBase::Close), window.systemButton(NMainWindow::Close));
#endif
}

void TestNMainWindow::buttonCallbackMayDeleteWindow() {
#ifdef Q_OS_MAC
    QSKIP("Native system-button registration is not used on macOS.");
#endif
    QPointer<NMainWindow> window = new NMainWindow;
    connect(window->windowAgent(), &QWK::WidgetWindowAgent::systemButtonChanged, window, [window] {
        delete window.data();
    });
    window->setSystemButton(NMainWindow::Close, new QPushButton("Close"));
    QVERIFY(window.isNull());
}

void TestNMainWindow::buttonCallbackMayReplaceButton() {
#ifdef Q_OS_MAC
    QSKIP("Native system-button registration is not used on macOS.");
#endif
    NMainWindow window;
    auto* replacement = new QPushButton("Replacement");
    bool replaced = false;
    connect(window.windowAgent(), &QWK::WidgetWindowAgent::systemButtonChanged, &window, [&] {
        if (!replaced) {
            replaced = true;
            window.setSystemButton(NMainWindow::Maximize, replacement);
        }
    });
    window.setSystemButton(NMainWindow::Maximize, new QPushButton("First"));
    QCOMPARE(window.systemButton(NMainWindow::Maximize), replacement);
    QCOMPARE(window.windowAgent()->systemButton(QWK::WindowAgentBase::Maximize), replacement);
    QSignalSpy maximized(&window, &NMainWindow::maximizeButtonToggled);
    replacement->click();
    QCOMPARE(maximized.size(), 1);
}

void TestNMainWindow::nativeButtonHitTests_data() {
    QTest::addColumn<int>("role");
    QTest::addColumn<int>("hit");
#ifdef Q_OS_WIN
    QTest::newRow("icon") << int(NMainWindow::WindowIcon) << int(HTSYSMENU);
    QTest::newRow("minimize") << int(NMainWindow::Minimize) << int(HTMINBUTTON);
    QTest::newRow("maximize") << int(NMainWindow::Maximize) << int(HTMAXBUTTON);
    QTest::newRow("close") << int(NMainWindow::Close) << int(HTCLOSE);
#else
    QTest::newRow("unsupported") << 0 << 0;
#endif
}

void TestNMainWindow::nativeButtonHitTests() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires the native Windows platform plugin.");
    QFETCH(int, role);
    QFETCH(int, hit);
    NMainWindow window;
    auto* replacement = new QPushButton("Replacement");
    window.setSystemButton(static_cast<NMainWindow::SystemButtonType>(role), replacement);
    window.resize(900, 500);
    window.move(100, 100);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCoreApplication::processEvents();
    const QPoint local = replacement->mapTo(&window, replacement->rect().center());
    const qreal dpr = window.devicePixelRatioF();
    POINT native = {qRound(local.x() * dpr), qRound(local.y() * dpr)};
    const auto hwnd = reinterpret_cast<HWND>(window.winId());
    QVERIFY(ClientToScreen(hwnd, &native));
    QCOMPARE(SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(native.x, native.y)), LRESULT(hit));
#else
    QSKIP("Requires Windows.");
#endif
}

void TestNMainWindow::nativeInteractiveWidgetHitTest() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires the native Windows platform plugin.");
    NMainWindow window;
    auto* field = new QLineEdit;
    window.windowBar()->addWidget(field);
    window.resize(900, 500);
    window.move(100, 100);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCoreApplication::processEvents();
    const QPoint local = field->mapTo(&window, field->rect().center());
    const qreal dpr = window.devicePixelRatioF();
    POINT native = {qRound(local.x() * dpr), qRound(local.y() * dpr)};
    const auto hwnd = reinterpret_cast<HWND>(window.winId());
    QVERIFY(ClientToScreen(hwnd, &native));
    QCOMPARE(SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(native.x, native.y)), LRESULT(HTCLIENT));
    field->setFocus();
    QTest::keyClicks(field, "input");
    QCOMPARE(field->text(), QStringLiteral("input"));
#else
    QSKIP("Requires Windows.");
#endif
}

void TestNMainWindow::activeTitleBarCannotBeSharedByWindows() {
    NMainWindow first;
    NMainWindow second;
    auto* custom = new QWidget;
    first.setTitleBarWidget(custom);
    auto* original = second.titleBarWidget();
    second.setTitleBarWidget(custom);
    QCOMPARE(second.titleBarWidget(), original);
    QCOMPARE(first.titleBarWidget(), custom);
    QCOMPARE(custom->parentWidget(), &first);
}

void TestNMainWindow::activeButtonCannotBeSharedByWindows() {
#ifdef Q_OS_MAC
    QSKIP("The default macOS title bar uses native system buttons.");
#endif
    NMainWindow first;
    NMainWindow second;
    auto* button = first.systemButton(NMainWindow::Close);
    auto* original = second.systemButton(NMainWindow::Close);
    second.setSystemButton(NMainWindow::Close, button);
    QCOMPARE(second.systemButton(NMainWindow::Close), original);
    QCOMPARE(first.systemButton(NMainWindow::Close), button);
    QCOMPARE(button->parentWidget(), first.windowBar());
}

void TestNMainWindow::pinStateInitializationDoesNotTriggerUserActions_data() {
    QTest::addColumn<bool>("managedBar");
    QTest::newRow("window-bar") << true;
    QTest::newRow("custom-bar") << false;
}

void TestNMainWindow::pinStateInitializationDoesNotTriggerUserActions() {
    QFETCH(bool, managedBar);
    NMainWindow window;
    if (!managedBar)
        window.setTitleBarWidget(new QWidget);
    auto* button = new QPushButton("Pin", window.titleBarWidget());
    button->setCheckable(true);
    button->setChecked(true);
    QSignalSpy toggled(button, &QAbstractButton::toggled);
    window.setSystemButton(NMainWindow::Pin, button);

    QVERIFY(!button->isChecked());
    QCOMPARE(toggled.size(), 0);
}

void TestNMainWindow::customButtonsPerformWindowOperations_data() {
    QTest::addColumn<int>("role");
    QTest::newRow("minimize") << int(NMainWindow::Minimize);
    QTest::newRow("close") << int(NMainWindow::Close);
    QTest::newRow("pin") << int(NMainWindow::Pin);
    QTest::newRow("theme") << int(NMainWindow::Theme);
}

void TestNMainWindow::customButtonsPerformWindowOperations() {
    QFETCH(int, role);
    NMainWindow window;
    auto* custom = new QWidget;
    auto* layout = new QHBoxLayout(custom);
    auto* button = new QPushButton("Action");
    layout->addWidget(button);
    window.setTitleBarWidget(custom);
    window.setSystemButton(static_cast<NMainWindow::SystemButtonType>(role), button);
    window.resize(600, 400);
    window.show();
    QCoreApplication::processEvents();
    QSignalSpy closed(&window, &NMainWindow::windowClosed);
    QSignalSpy pinned(&window, &NMainWindow::pinButtonToggled);
    QSignalSpy themed(&window, &NMainWindow::themeToggled);
    const auto theme = nTheme->themeMode();
    const bool wasDark = nTheme->isDarkMode();

    button->click();
    switch (role) {
        case NMainWindow::Minimize:
            QVERIFY(window.isMinimized());
            break;
        case NMainWindow::Close:
            QVERIFY(!window.isVisible());
            QCOMPARE(closed.size(), 1);
            break;
        case NMainWindow::Pin:
            QVERIFY(window.windowFlags().testFlag(Qt::WindowStaysOnTopHint));
            QCOMPARE(pinned.size(), 1);
            button->click();
            QVERIFY(!window.windowFlags().testFlag(Qt::WindowStaysOnTopHint));
            QCOMPARE(pinned.size(), 2);
            break;
        case NMainWindow::Theme: {
            const bool changedToDark = nTheme->isDarkMode();
            nTheme->setThemeMode(theme);
            QCOMPARE(changedToDark, !wasDark);
            QCOMPARE(themed.size(), 1);
            break;
        }
        default: QFAIL("Unexpected system-button role");
    }
}

void TestNMainWindow::detachedWidgetCanBeUnregistered() {
    NMainWindow window;
    QLineEdit field;
    window.windowBar()->addWidget(&field);
    QVERIFY(window.windowAgent()->isHitTestVisible(&field));
    field.setParent(nullptr);
    window.setHitTestVisible(&field, false);
    QVERIFY(!window.windowAgent()->isHitTestVisible(&field));
}

void TestNMainWindow::constructionDoesNotShowTopLevelWindows_data() {
    QTest::addColumn<int>("component");
    QTest::newRow("main-window") << 0;
    QTest::newRow("dialog") << 1;
    QTest::newRow("window-bar") << 2;
}

void TestNMainWindow::constructionDoesNotShowTopLevelWindows() {
    QFETCH(int, component);
    TopLevelShowRecorder recorder;
    qApp->installEventFilter(&recorder);
    QWidget* widget = nullptr;
    switch (component) {
        case 0: widget = new NMainWindow; break;
        case 1: widget = new NDialog; break;
        case 2: widget = new NWindowBar; break;
    }
    const bool explicitlyHidden = widget->isHidden();
    delete widget;
    qApp->removeEventFilter(&recorder);
    QVERIFY2(recorder.shownWindows.isEmpty(), qPrintable(recorder.shownWindows.join(QStringLiteral(", "))));
    QVERIFY(explicitlyHidden);
}

QTEST_MAIN(TestNMainWindow)
#include "tst_nmainwindow.moc"
