#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSignalSpy>
#include <QScopeGuard>
#include <QScreen>
#include <QTest>
#include <QToolButton>

#include <QtNativeUI/NMainWindow.h>
#include <QtNativeUI/NWindowBar.h>
#include <QtNativeUI/NTheme.h>
#include <QtNativeUI/NDialog.h>
#include <QtNativeUI/NMenuBar.h>
#include <QWKWidgets/widgetwindowagent.h>
#include "nframelesshelper_p.h"
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#include <dwmapi.h>
#endif

namespace {
class CloseControlledWindow : public NMainWindow {
  public:
    bool allowClose = true;
    int closeRequests = 0;

  protected:
    void closeEvent(QCloseEvent* event) override {
        ++closeRequests;
        if (allowClose)
            event->accept();
        else
            event->ignore();
    }
};

class PaletteBackdropResetter : public QObject {
  public:
    explicit PaletteBackdropResetter(NMainWindow* host) : window(host) { host->installEventFilter(this); }
    NMainWindow* window;
    bool reset = false;

    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::PaletteChange && !reset && window->windowEffect() != NMainWindow::None) {
            reset = true;
            window->setWindowEffect(NMainWindow::None);
        }
        return false;
    }
};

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
    void nativeMenuBarLeavesTrailingSpaceDraggable_data();
    void nativeMenuBarLeavesTrailingSpaceDraggable();
    void activeTitleBarCannotBeSharedByWindows();
    void activeButtonCannotBeSharedByWindows();
    void pinStateInitializationDoesNotTriggerUserActions_data();
    void pinStateInitializationDoesNotTriggerUserActions();
    void customButtonsPerformWindowOperations_data();
    void customButtonsPerformWindowOperations();
    void detachedWidgetCanBeUnregistered();
    void constructionDoesNotShowTopLevelWindows_data();
    void constructionDoesNotShowTopLevelWindows();
    void programmaticMaximizeNotifiesState();
    void externalTopmostFlagNotifiesState();
    void closeNotificationRespectsAcceptance_data();
    void closeNotificationRespectsAcceptance();
    void deleteOnCloseNotifiesBeforeDestruction();
    void unsupportedBackdropUsesSolidBackground_data();
    void unsupportedBackdropUsesSolidBackground();
    void backdropFallbackPolicy_data();
    void backdropFallbackPolicy();
    void nativeBackdropRejectsInvalidWindow_data();
    void nativeBackdropRejectsInvalidWindow();
    void nativeBackdropMatchesDwmState_data();
    void nativeBackdropMatchesDwmState();
    void nativeBackdropSurvivesReopenAndPin();
    void nativeMaterialPinKeepsVisibleBackground_data();
    void nativeMaterialPinKeepsVisibleBackground();
    void topmostPreservesVisibilityAndState_data();
    void topmostPreservesVisibilityAndState();
    void windowStatePropertyNotifies();
    void hideAndMinimizeDoNotNotifyClose();
    void hiddenAcceptedCloseNotifies();
    void stateCallbackCanRestoreWindow();
    void nonNativePlatformCannotClaimMaterial();
    void backdropCallbackMayReplaceEffect();
    void backdropCallbackMayDeleteWindow();
    void closeCallbackMayRequestCloseAgain();
    void nativeSystemCommandsNotifyState();
    void themeButtonReportsResultAfterCallbacks();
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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);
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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);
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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);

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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);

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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);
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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);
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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);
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
    QSignalSpy maximized(&window, &NMainWindow::windowStateChanged);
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

void TestNMainWindow::nativeMenuBarLeavesTrailingSpaceDraggable_data() {
    QTest::addColumn<bool>("fluent");
    QTest::addColumn<bool>("rtl");
    QTest::newRow("qt-left-to-right") << false << false;
    QTest::newRow("fluent-left-to-right") << true << false;
    QTest::newRow("qt-right-to-left") << false << true;
    QTest::newRow("fluent-right-to-left") << true << true;
}

void TestNMainWindow::nativeMenuBarLeavesTrailingSpaceDraggable() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires native Windows non-client hit testing.");
    QFETCH(bool, fluent);
    QFETCH(bool, rtl);
    NMainWindow window;
    window.setWindowTitle("QtNativeUI by Yang1206");
    window.setLayoutDirection(rtl ? Qt::RightToLeft : Qt::LeftToRight);
    QMenuBar* menu = fluent ? new NMenuBar : new QMenuBar;
    const auto addMenu = [menu, fluent](const QString& title) -> QMenu* {
        return fluent ? static_cast<NMenuBar*>(menu)->addMenu(title) : menu->addMenu(title);
    };
    for (const auto* title : {"File", "View", "Window", "Help"})
        addMenu(title)->addAction("Example");
    window.setMenuBar(menu);
    window.resize(1200, 700);
    window.move(100, 100);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCoreApplication::processEvents();

    const auto hitTest = [&](QPoint inMenu) {
        const QPoint local = menu->mapTo(&window, inMenu);
        const qreal dpr = window.devicePixelRatioF();
        POINT native = {qRound(local.x() * dpr), qRound(local.y() * dpr)};
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        if (!ClientToScreen(hwnd, &native))
            return LRESULT(-1);
        return SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(native.x, native.y));
    };
    const auto checkMenu = [&] {
        for (auto* action : menu->actions())
            QCOMPARE(hitTest(menu->actionGeometry(action).center()), LRESULT(HTCLIENT));
        const QRect last = menu->actionGeometry(menu->actions().last());
        const QPoint trailing(rtl ? last.left() - 32 : last.right() + 32, last.center().y());
        QVERIFY(!menu->actionAt(trailing));
        QCOMPARE(hitTest(trailing), LRESULT(HTCAPTION));
    };
    checkMenu();
    if (QTest::currentTestFailed())
        return;
    addMenu("Additional menu")->addAction("Another example");
    window.resize(1600, 700);
    QCoreApplication::processEvents();
    checkMenu();
    auto* corner = new QPushButton("Menu tool");
    corner->setFixedSize(80, 24);
    menu->setCornerWidget(corner);
    corner->show();
    QCoreApplication::processEvents();
    QCOMPARE(hitTest(corner->mapTo(menu, corner->rect().center())), LRESULT(HTCLIENT));
    menu->setFixedWidth(180);
    QCoreApplication::processEvents();
    auto* extension = menu->findChild<QToolButton*>(QStringLiteral("qt_menubar_ext_button"));
    QVERIFY(extension && extension->isVisible());
    QCOMPARE(hitTest(extension->mapTo(menu, extension->rect().center())), LRESULT(HTCLIENT));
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
    QSignalSpy pinned(&window, &NMainWindow::alwaysOnTopChanged);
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

void TestNMainWindow::programmaticMaximizeNotifiesState() {
    NMainWindow window;
    QSignalSpy changed(&window, &NMainWindow::windowStateChanged);
    QWidget* base = &window;
    base->showMaximized();
    QCOMPARE(changed.size(), 1);
    base->showNormal();
    QCOMPARE(changed.size(), 2);
}

void TestNMainWindow::externalTopmostFlagNotifiesState() {
    NMainWindow window;
    QSignalSpy changed(&window, &NMainWindow::alwaysOnTopChanged);
    QWidget* base = &window;
    base->setWindowFlag(Qt::WindowStaysOnTopHint, true);
    QCOMPARE(changed.size(), 1);
    QCOMPARE(changed.at(0).at(0).toBool(), true);
    base->setWindowFlag(Qt::WindowStaysOnTopHint, false);
    QCOMPARE(changed.size(), 2);
    QCOMPARE(changed.at(1).at(0).toBool(), false);
}

void TestNMainWindow::closeNotificationRespectsAcceptance_data() {
    QTest::addColumn<int>("path");
    QTest::addColumn<bool>("accept");
    QTest::newRow("code-accepted") << 0 << true;
    QTest::newRow("code-rejected") << 0 << false;
    QTest::newRow("button-accepted") << 1 << true;
    QTest::newRow("button-rejected") << 1 << false;
    QTest::newRow("system-accepted") << 2 << true;
    QTest::newRow("system-rejected") << 2 << false;
}

void TestNMainWindow::closeNotificationRespectsAcceptance() {
    QFETCH(int, path);
    QFETCH(bool, accept);
    if (path == 2 && QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Native close requires Windows QPA.");
    CloseControlledWindow window;
    window.allowClose = accept;
    auto* button = new QPushButton("Close");
    window.setSystemButton(NMainWindow::Close, button);
    window.resize(600, 400);
    window.show();
    QCoreApplication::processEvents();
    QSignalSpy closed(&window, &NMainWindow::windowClosed);
    bool hiddenWhenNotified = false;
    connect(&window, &NMainWindow::windowClosed, this, [&] { hiddenWhenNotified = window.isHidden(); });
    if (path == 0) {
        QCOMPARE(window.close(), accept);
    } else if (path == 1) {
        button->click();
    } else {
#ifdef Q_OS_WIN
        SendMessageW(reinterpret_cast<HWND>(window.winId()), WM_CLOSE, 0, 0);
#endif
    }
    QTRY_COMPARE(window.closeRequests, 1);
    QCOMPARE(closed.size(), accept ? 1 : 0);
    QCOMPARE(window.isHidden(), accept);
    if (accept)
        QVERIFY(hiddenWhenNotified);
}

void TestNMainWindow::deleteOnCloseNotifiesBeforeDestruction() {
    QPointer<NMainWindow> window = new NMainWindow;
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->show();
    int notifications = 0;
    bool hiddenWhenNotified = false;
    connect(window, &NMainWindow::windowClosed, this, [&] {
        ++notifications;
        hiddenWhenNotified = window && window->isHidden();
    });
    window->close();
    drainDeferredDeletes();
    QVERIFY(window.isNull());
    QCOMPARE(notifications, 1);
    QVERIFY(hiddenWhenNotified);
}

void TestNMainWindow::unsupportedBackdropUsesSolidBackground_data() {
    QTest::addColumn<int>("effect");
    QTest::newRow("invalid") << 999;
    QTest::newRow("invalid-negative") << -1;
#ifdef Q_OS_WIN
    QTest::newRow("glass-regular") << int(NMainWindow::GlassRegular);
    QTest::newRow("glass-clear") << int(NMainWindow::GlassClear);
#elif defined(Q_OS_MAC)
    QTest::newRow("mica") << int(NMainWindow::Mica);
    QTest::newRow("acrylic") << int(NMainWindow::Acrylic);
#else
    QTest::newRow("blur") << int(NMainWindow::Blur);
    QTest::newRow("mica") << int(NMainWindow::Mica);
#endif
}

void TestNMainWindow::unsupportedBackdropUsesSolidBackground() {
    QFETCH(int, effect);
    NMainWindow window;
    QSignalSpy changed(&window, &NMainWindow::windowEffectChanged);
    window.setWindowEffect(static_cast<NMainWindow::WindowEffectType>(effect));
    QCOMPARE(window.windowEffect(), NMainWindow::None);
    QCOMPARE(changed.size(), 0);
    window.resize(160, 120);
    QImage background(window.size(), QImage::Format_ARGB32_Premultiplied);
    background.fill(Qt::transparent);
    window.render(&background);
    QCOMPARE(background.pixelColor(80, 100).alpha(), 255);
    NDialog dialog;
    dialog.setWindowEffect(static_cast<NDialog::WindowEffectType>(effect));
    QCOMPARE(dialog.windowEffect(), NDialog::None);
}

void TestNMainWindow::backdropFallbackPolicy_data() {
    QTest::addColumn<int>("requested");
    QTest::addColumn<int>("supported");
    QTest::addColumn<int>("expected");
    using E = NFramelessHelper;
#ifdef Q_OS_WIN
    QTest::newRow("mica-alt-native") << int(E::MicaAlt) << int(E::MicaAlt) << int(E::MicaAlt);
    QTest::newRow("mica-alt-to-mica") << int(E::MicaAlt) << int(E::Mica) << int(E::Mica);
    QTest::newRow("mica-alt-to-blur") << int(E::MicaAlt) << int(E::Blur) << int(E::Blur);
    QTest::newRow("mica-to-blur") << int(E::Mica) << int(E::Blur) << int(E::Blur);
    QTest::newRow("acrylic-to-blur") << int(E::Acrylic) << int(E::Blur) << int(E::Blur);
    QTest::newRow("mica-does-not-select-acrylic") << int(E::Mica) << int(E::Acrylic) << int(E::None);
    QTest::newRow("glass-not-on-windows") << int(E::GlassRegular) << int(E::GlassRegular) << int(E::None);
#elif defined(Q_OS_MAC)
    QTest::newRow("glass-native") << int(E::GlassRegular) << int(E::GlassRegular) << int(E::GlassRegular);
    QTest::newRow("glass-to-blur") << int(E::GlassRegular) << int(E::Blur) << int(E::Blur);
    QTest::newRow("clear-to-blur") << int(E::GlassClear) << int(E::Blur) << int(E::Blur);
    QTest::newRow("mica-not-on-macos") << int(E::Mica) << int(E::Mica) << int(E::None);
#else
    QTest::newRow("blur-not-on-linux") << int(E::Blur) << int(E::Blur) << int(E::None);
    QTest::newRow("mica-not-on-linux") << int(E::Mica) << int(E::Mica) << int(E::None);
#endif
    for (const auto effect : {E::Blur, E::Acrylic, E::Mica, E::MicaAlt, E::GlassRegular, E::GlassClear})
        QTest::newRow(qPrintable(QStringLiteral("all-failed-%1").arg(int(effect)))) << int(effect) << -1 << int(E::None);
    QTest::newRow("invalid-low") << -1 << -1 << int(E::None);
    QTest::newRow("invalid-high") << 999 << 999 << int(E::None);
}

void TestNMainWindow::backdropFallbackPolicy() {
    QFETCH(int, requested);
    QFETCH(int, supported);
    QFETCH(int, expected);
    const auto resolved = NFramelessHelper::resolveWindowEffect(
        static_cast<NFramelessHelper::WindowEffectType>(requested),
        [supported](NFramelessHelper::WindowEffectType candidate) { return int(candidate) == supported; });
    QCOMPARE(int(resolved), expected);
}

void TestNMainWindow::nativeBackdropRejectsInvalidWindow_data() {
    QTest::addColumn<int>("effect");
    QTest::newRow("mica") << int(NFramelessHelper::Mica);
    QTest::newRow("mica-alt") << int(NFramelessHelper::MicaAlt);
    QTest::newRow("acrylic") << int(NFramelessHelper::Acrylic);
    QTest::newRow("blur") << int(NFramelessHelper::Blur);
}

void TestNMainWindow::nativeBackdropRejectsInvalidWindow() {
#ifdef Q_OS_WIN
    QFETCH(int, effect);
    QVERIFY(!NFramelessHelper::applyWindowsBackdrop(
        1, static_cast<NFramelessHelper::WindowEffectType>(effect), {}));
#else
    QSKIP("Checks the Windows native backdrop backend.");
#endif
}

void TestNMainWindow::nativeBackdropMatchesDwmState_data() {
    QTest::addColumn<int>("effect");
    QTest::addColumn<int>("backdrop");
    QTest::newRow("mica") << int(NMainWindow::Mica) << 2;
    QTest::newRow("mica-alt") << int(NMainWindow::MicaAlt) << 4;
    QTest::newRow("acrylic") << int(NMainWindow::Acrylic) << 3;
}

void TestNMainWindow::nativeBackdropMatchesDwmState() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires native Windows backdrop attributes.");
    QFETCH(int, effect);
    QFETCH(int, backdrop);
    NMainWindow window;
    TopLevelShowRecorder recorder;
    qApp->installEventFilter(&recorder);
    window.setWindowEffect(static_cast<NMainWindow::WindowEffectType>(effect));
    qApp->removeEventFilter(&recorder);
    QVERIFY(window.isHidden());
    QVERIFY(recorder.shownWindows.isEmpty());
    const auto applied = window.windowEffect();
    if (applied == NMainWindow::None || applied == NMainWindow::Blur) {
        return;
    }
    DWORD actual = 0;
    const auto result = DwmGetWindowAttribute(reinterpret_cast<HWND>(window.winId()),
                                             38, &actual, sizeof(actual));
    if (FAILED(result))
        QSKIP("System backdrop queries require Windows 11 22H2 or later.");
    QCOMPARE(int(applied), effect);
    QCOMPARE(actual, DWORD(backdrop));
    window.setWindowEffect(NMainWindow::None);
    QVERIFY(SUCCEEDED(DwmGetWindowAttribute(reinterpret_cast<HWND>(window.winId()), 38, &actual, sizeof(actual))));
    QCOMPARE(actual, DWORD(1));
#else
    QSKIP("Requires Windows.");
#endif
}

void TestNMainWindow::nativeBackdropSurvivesReopenAndPin() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires native Windows backdrop attributes.");
    NMainWindow window;
    window.setWindowEffect(NMainWindow::Mica);
    if (window.windowEffect() != NMainWindow::Mica)
        QSKIP("Mica is unavailable on this system.");
    window.resize(700, 440);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    DWORD actual = 0;
    if (FAILED(DwmGetWindowAttribute(reinterpret_cast<HWND>(window.winId()), 38, &actual, sizeof(actual))))
        QSKIP("Requires Windows 11 22H2 backdrop queries.");
    const auto checkBackdrop = [&] {
        QVERIFY(SUCCEEDED(DwmGetWindowAttribute(reinterpret_cast<HWND>(window.winId()), 38, &actual, sizeof(actual))));
        QCOMPARE(actual, DWORD(2));
    };
    checkBackdrop();
    QSignalSpy changed(&window, &NMainWindow::windowEffectChanged);
    QVERIFY(window.close());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    checkBackdrop();
    window.setAlwaysOnTop(true);
    QCoreApplication::processEvents();
    checkBackdrop();
    QCOMPARE(changed.size(), 0);
#else
    QSKIP("Requires Windows.");
#endif
}

void TestNMainWindow::nativeMaterialPinKeepsVisibleBackground_data() {
    QTest::addColumn<int>("effect");
    QTest::addColumn<bool>("button");
    QTest::newRow("mica-code") << int(NMainWindow::Mica) << false;
    QTest::newRow("mica-button") << int(NMainWindow::Mica) << true;
    QTest::newRow("mica-alt-code") << int(NMainWindow::MicaAlt) << false;
    QTest::newRow("mica-alt-button") << int(NMainWindow::MicaAlt) << true;
    QTest::newRow("acrylic-code") << int(NMainWindow::Acrylic) << false;
    QTest::newRow("acrylic-button") << int(NMainWindow::Acrylic) << true;
}

void TestNMainWindow::nativeMaterialPinKeepsVisibleBackground() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires a native Windows compositor and visible desktop.");
    QFETCH(int, effect);
    QFETCH(bool, button);
    const auto previous = nTheme->themeMode();
    const auto restoreTheme = qScopeGuard([previous] { nTheme->setThemeMode(previous); });
    nTheme->setThemeMode(NThemeType::Light);
    NMainWindow window;
    window.resize(700, 440);
    window.move(80, 80);
    window.setWindowEffect(static_cast<NMainWindow::WindowEffectType>(effect));
    if (int(window.windowEffect()) != effect)
        QSKIP("Requested native material is unavailable.");
    window.show();
    window.raise();
    window.activateWindow();
    if (!QTest::qWaitForWindowActive(&window))
        QSKIP("Needs an unlocked desktop with the test window active.");
    const auto capture = [&](const QString& stage) {
        DwmFlush();
        QTest::qWait(350);
        const QPoint origin = window.mapToGlobal(QPoint()) - window.screen()->geometry().topLeft();
        const auto frame = window.screen()->grabWindow(0, origin.x(), origin.y(),
                                                       window.width(), window.height()).toImage();
        const QString evidence = qEnvironmentVariable("QTNATIVEUI_TEST_EVIDENCE_DIR");
        if (!evidence.isEmpty()) {
            QDir().mkpath(evidence);
            frame.save(QDir(evidence).filePath(QStringLiteral("%1-%2.png")
                                                 .arg(QString::fromLatin1(QTest::currentDataTag()), stage)));
        }
        return frame;
    };
    const auto blackFraction = [](const QImage& image) {
        int black = 0;
        int count = 0;
        for (int y = image.height() / 4; y < image.height() * 3 / 4; y += 8) {
            for (int x = image.width() / 4; x < image.width() * 3 / 4; x += 8) {
                const QColor color = image.pixelColor(x, y);
                black += qMax(color.red(), qMax(color.green(), color.blue())) < 16;
                ++count;
            }
        }
        return count ? qreal(black) / count : 1.0;
    };
    const QImage before = capture(QStringLiteral("normal"));
    QVERIFY(!before.isNull());
    QVERIFY2(blackFraction(before) < 0.1, "Initial light backdrop is black.");
    const auto togglePin = [&] {
        if (button)
            window.systemButton(NMainWindow::Pin)->click();
        else
            window.setAlwaysOnTop(!window.isAlwaysOnTop());
    };
    togglePin();
    QVERIFY(window.isAlwaysOnTop());
    const QImage pinned = capture(QStringLiteral("pinned"));
    QVERIFY2(blackFraction(pinned) < 0.1, "Pinning turned the light backdrop black.");
    togglePin();
    QVERIFY(!window.isAlwaysOnTop());
    QVERIFY2(blackFraction(capture(QStringLiteral("unpinned"))) < 0.1,
             "Unpinning turned the light backdrop black.");
#else
    QSKIP("Requires Windows.");
#endif
}

void TestNMainWindow::topmostPreservesVisibilityAndState_data() {
    QTest::addColumn<int>("mode");
    QTest::newRow("hidden") << 0;
    QTest::newRow("normal") << 1;
    QTest::newRow("maximized") << 2;
    QTest::newRow("minimized") << 3;
    QTest::newRow("full-screen") << 4;
}

void TestNMainWindow::topmostPreservesVisibilityAndState() {
    QFETCH(int, mode);
    NMainWindow window;
    window.resize(700, 440);
    if (mode == 1) window.show();
    if (mode == 2) window.showMaximized();
    if (mode == 3) window.showMinimized();
    if (mode == 4) window.showFullScreen();
    const auto state = window.windowState() & ~Qt::WindowActive;
    const bool visible = window.isVisible();
    QSignalSpy changed(&window, &NMainWindow::alwaysOnTopChanged);
    window.setAlwaysOnTop(true);
    QVERIFY(window.isAlwaysOnTop());
    QCOMPARE(window.isVisible(), visible);
    QCOMPARE(window.windowState() & ~Qt::WindowActive, state);
    QCOMPARE(changed.size(), 1);
    window.setAlwaysOnTop(true);
    QCOMPARE(changed.size(), 1);
    window.setAlwaysOnTop(false);
    QVERIFY(!window.isAlwaysOnTop());
    QCOMPARE(changed.size(), 2);
    QCOMPARE(window.isVisible(), visible);
    QCOMPARE(window.windowState() & ~Qt::WindowActive, state);
}

void TestNMainWindow::windowStatePropertyNotifies() {
    NMainWindow window;
    QSignalSpy changed(&window, &NMainWindow::windowStateChanged);
    QVERIFY(window.setProperty("windowState", QVariant::fromValue(Qt::WindowStates(Qt::WindowMaximized))));
    QVERIFY(window.isMaximized());
    QCOMPARE(changed.size(), 1);
    QCOMPARE(changed.at(0).at(0).value<Qt::WindowStates>(), window.windowState());
    QVERIFY(window.setProperty("alwaysOnTop", true));
    QVERIFY(window.isAlwaysOnTop());
    QVERIFY(window.isMaximized());
}

void TestNMainWindow::hideAndMinimizeDoNotNotifyClose() {
    NMainWindow window;
    QSignalSpy closed(&window, &NMainWindow::windowClosed);
    window.show();
    window.hide();
    window.showMinimized();
    QCOMPARE(closed.size(), 0);
}

void TestNMainWindow::hiddenAcceptedCloseNotifies() {
    NMainWindow window;
    QSignalSpy closed(&window, &NMainWindow::windowClosed);
    QVERIFY(window.close());
    QCOMPARE(closed.size(), 1);
}

void TestNMainWindow::stateCallbackCanRestoreWindow() {
    NMainWindow window;
    int notifications = 0;
    bool matching = true;
    connect(&window, &NMainWindow::windowStateChanged, this, [&](Qt::WindowStates state) {
        ++notifications;
        matching = matching && state == window.windowState();
        if (state.testFlag(Qt::WindowMaximized))
            window.showNormal();
    });
    window.showMaximized();
    QVERIFY(matching);
    QVERIFY(!window.isMaximized());
    QCOMPARE(notifications, 2);
}

void TestNMainWindow::nonNativePlatformCannotClaimMaterial() {
    if (QGuiApplication::platformName() == QStringLiteral("windows")
        || QGuiApplication::platformName() == QStringLiteral("cocoa"))
        QSKIP("Checks platforms without native backdrop support.");
    NMainWindow window;
    QSignalSpy changed(&window, &NMainWindow::windowEffectChanged);
    for (const auto effect : {NMainWindow::Blur, NMainWindow::Acrylic, NMainWindow::Mica, NMainWindow::MicaAlt}) {
        window.setWindowEffect(effect);
        QCOMPARE(window.windowEffect(), NMainWindow::None);
    }
    QCOMPARE(changed.size(), 0);
}

void TestNMainWindow::backdropCallbackMayReplaceEffect() {
    NMainWindow window;
    QPalette initial = window.palette();
    initial.setColor(QPalette::Window, Qt::magenta);
    window.setPalette(initial);
    PaletteBackdropResetter resetter(&window);
    bool matching = true;
    connect(&window, &NMainWindow::windowEffectChanged, this, [&](NMainWindow::WindowEffectType effect) {
        matching = matching && effect == window.windowEffect();
    });
    window.setWindowEffect(NMainWindow::Mica);
    QCOMPARE(window.windowEffect(), NMainWindow::None);
    QVERIFY(matching);
    if (!resetter.reset)
        QSKIP("No native material was accepted, so no active effect could be replaced.");
}

void TestNMainWindow::backdropCallbackMayDeleteWindow() {
    QPointer<NMainWindow> window = new NMainWindow;
    connect(window, &NMainWindow::windowEffectChanged, this, [window] { delete window.data(); });
    window->setWindowEffect(NMainWindow::Mica);
    if (window) {
        const auto effect = window->windowEffect();
        delete window.data();
        if (effect == NMainWindow::None)
            QSKIP("No native material was accepted on this platform.");
        QFAIL("An applied material did not notify its owner.");
    }
    QVERIFY(window.isNull());
}

void TestNMainWindow::closeCallbackMayRequestCloseAgain() {
    NMainWindow window;
    window.show();
    int notifications = 0;
    connect(&window, &NMainWindow::windowClosed, this, [&] {
        ++notifications;
        window.close();
    });
    QVERIFY(window.close());
    QCOMPARE(notifications, 1);
    QVERIFY(window.isHidden());
}

void TestNMainWindow::nativeSystemCommandsNotifyState() {
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires native Windows system commands.");
    NMainWindow window;
    window.resize(700, 440);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QSignalSpy changed(&window, &NMainWindow::windowStateChanged);
    const auto hwnd = reinterpret_cast<HWND>(window.winId());
    SendMessageW(hwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    QTRY_VERIFY(window.isMaximized());
    QVERIFY(!changed.isEmpty());
    QCOMPARE(changed.last().at(0).value<Qt::WindowStates>(), window.windowState());
    changed.clear();
    SendMessageW(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
    QTRY_VERIFY(!window.isMaximized());
    QVERIFY(!changed.isEmpty());
    QCOMPARE(changed.last().at(0).value<Qt::WindowStates>(), window.windowState());
    changed.clear();
    SendMessageW(hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
    QTRY_VERIFY(window.isMinimized());
    QVERIFY(!changed.isEmpty());
    QCOMPARE(changed.last().at(0).value<Qt::WindowStates>(), window.windowState());
#else
    QSKIP("Requires Windows.");
#endif
}

void TestNMainWindow::themeButtonReportsResultAfterCallbacks() {
    const auto previous = nTheme->themeMode();
    const auto restore = qScopeGuard([previous] { nTheme->setThemeMode(previous); });
    nTheme->setThemeMode(NThemeType::Light);
    NMainWindow window;
    QObject listener;
    connect(nTheme, &NTheme::themeModeChanged, &listener, [](NThemeType::ThemeMode mode) {
        if (mode == NThemeType::Dark)
            nTheme->setThemeMode(NThemeType::Light);
    });
    auto* button = new QPushButton("Theme");
    window.setSystemButton(NMainWindow::Theme, button);
    QSignalSpy themed(&window, &NMainWindow::themeToggled);
    button->click();
    QCOMPARE(themed.size(), 1);
    QCOMPARE(themed.at(0).at(0).toBool(), nTheme->isDarkMode());
}

QTEST_MAIN(TestNMainWindow)
#include "tst_nmainwindow.moc"
