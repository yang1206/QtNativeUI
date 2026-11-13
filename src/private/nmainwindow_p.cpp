#include "nmainwindow_p.h"
#include "nframelesshelper_p.h"

#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NWindowBar.h"
#include "QtNativeUI/NWindowButton.h"
#include <QAbstractButton>
#include <QSignalBlocker>
#include <QWindow>

namespace {
constexpr NWindowButton::SystemButtonType barRoles[] = {
    NWindowButton::WindowIcon, NWindowButton::Theme, NWindowButton::Pin,
    NWindowButton::Minimize, NWindowButton::Maximize, NWindowButton::Close
};
}

NMainWindowPrivate::NMainWindowPrivate() = default;

NMainWindowPrivate::~NMainWindowPrivate() {
    QObject::disconnect(windowFlagsConnection);
    disconnectTitleBar();
}

void NMainWindowPrivate::syncWindowHandle() {
    Q_Q(NMainWindow);
    auto* current = q->windowHandle();
    if (observedWindow != current) {
        QObject::disconnect(windowFlagsConnection);
        observedWindow = current;
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        if (current) {
            windowFlagsConnection = QObject::connect(current, &QWindow::flagsChanged, q,
                                                     [this] { syncWindowState(); });
        }
#endif
    }
    syncWindowState();
}

void NMainWindowPrivate::syncWindowState() {
    Q_Q(NMainWindow);
    if (changingWindowFlags)
        return;
    QPointer<NMainWindow> guard(q);
    if (auto* button = systemButtons[NMainWindow::Maximize].data()) {
        const QSignalBlocker blocker(button);
        if (auto* windowButton = qobject_cast<NWindowButton*>(button))
            windowButton->setMaximized(q->isMaximized());
        if (button->isCheckable())
            button->setChecked(q->isMaximized());
    }
    if (auto* button = systemButtons[NMainWindow::Pin].data()) {
        const QSignalBlocker blocker(button);
        button->setChecked(q->isAlwaysOnTop());
    }
    const auto state = q->windowState();
    if (lastWindowState != state) {
        lastWindowState = state;
        emit q->windowStateChanged(state);
        if (!guard)
            return;
    }
    const bool onTop = q->isAlwaysOnTop();
    if (lastAlwaysOnTop != onTop) {
        lastAlwaysOnTop = onTop;
        emit q->alwaysOnTopChanged(onTop);
    }
}

void NMainWindowPrivate::setupFrameless() {
    Q_Q(NMainWindow);
    frameless = new NFramelessHelper(q, q);
    frameless->setup();
    QObject::connect(frameless, &NFramelessHelper::windowEffectChanged, q,
                     [q](NFramelessHelper::WindowEffectType type) {
        emit q->windowEffectChanged(static_cast<NMainWindow::WindowEffectType>(type));
    });
}

void NMainWindowPrivate::disconnectTitleBar() {
    for (const auto& connection : titleBarConnections)
        QObject::disconnect(connection);
    titleBarConnections.clear();
    for (const auto& connection : buttonConnections)
        QObject::disconnect(connection);
    buttonConnections = {};
    systemButtons = {};
    menuBar.clear();
    if (auto* bar = qobject_cast<NWindowBar*>(titleBar.data()))
        bar->setHostWidget(nullptr);
}

void NMainWindowPrivate::setTitleBar(QWidget* widget) {
    Q_Q(NMainWindow);
    if (widget && (widget == q || widget->isAncestorOf(q)))
        return;
    if (widget == titleBar && widget)
        return;
    if (widget) {
        auto* owner = qobject_cast<NMainWindow*>(widget->window());
        if (owner && owner != q && owner->titleBarWidget() == widget)
            return;
    }
    if (auto* bar = qobject_cast<NWindowBar*>(widget)) {
        if (bar->hostWidget() && bar->hostWidget() != q)
            return;
    }
    if (!widget)
        widget = new NWindowBar(q);

    QPointer<NMainWindow> guard(q);
    QPointer<QWidget> current(widget);
    disconnectTitleBar();
    titleBar = widget;
    widget->setParent(q);
    if (!guard || !current || titleBar != current)
        return;
    q->setMenuWidget(widget);
    if (!guard || !current || titleBar != current)
        return;
    frameless->setTitleBar(widget);
    if (!guard || !current || titleBar != current)
        return;

    auto* bar = qobject_cast<NWindowBar*>(widget);
    if (!bar)
        return;
    if constexpr (NFramelessHelper::useNativeSystemButtons())
        frameless->setWindowAttribute(QStringLiteral("no-system-buttons"), false);
    bar->setHostWidget(q);
    titleBarConnections = {
        QObject::connect(bar, &NWindowBar::minimizeRequested, q, [this] { triggerSystemButton(NMainWindow::Minimize); }),
        QObject::connect(bar, &NWindowBar::maximizeRequested, q, [this] { triggerSystemButton(NMainWindow::Maximize); }),
        QObject::connect(bar, &NWindowBar::closeRequested, q, [this] { triggerSystemButton(NMainWindow::Close); }),
        QObject::connect(bar, &NWindowBar::themeRequested, q, [this] { triggerSystemButton(NMainWindow::Theme); }),
        QObject::connect(bar, &NWindowBar::pinRequested, q, [this](bool pin) { triggerSystemButton(NMainWindow::Pin, pin); }),
        QObject::connect(bar, &NWindowBar::menuBarChanged, q, [this](QMenuBar* menu) { syncMenuBar(menu); }),
        QObject::connect(bar, &NWindowBar::interactiveWidgetAdded, q, [q](QWidget* child) { q->setHitTestVisible(child); }),
        QObject::connect(bar, &NWindowBar::systemButtonChanged, q,
                         [this](NWindowButton::SystemButtonType type, QAbstractButton* button) {
            for (int i = 0; i < int(std::size(barRoles)); ++i) {
                if (barRoles[i] == type) {
                    bindSystemButton(static_cast<NMainWindow::SystemButtonType>(i), button, false);
                    return;
                }
            }
        })
    };
    for (int i = 0; i < int(std::size(barRoles)); ++i) {
        bindSystemButton(static_cast<NMainWindow::SystemButtonType>(i), bar->systemButton(barRoles[i]), false);
        if (!guard || !current || titleBar != current)
            return;
    }
    syncMenuBar(bar->menuBar());
    for (auto* child : bar->interactiveWidgets())
        q->setHitTestVisible(child);
}

void NMainWindowPrivate::setSystemButton(NMainWindow::SystemButtonType type, QAbstractButton* button) {
    const int index = static_cast<int>(type);
    if (index < 0 || index >= int(systemButtons.size()) || !titleBar)
        return;
    if (button) {
        for (int i = 0; i < int(systemButtons.size()); ++i) {
            if (i != index && systemButtons[i] == button)
                return;
        }
    }
    if (auto* bar = qobject_cast<NWindowBar*>(titleBar.data()))
        bar->setSystemButton(barRoles[index], button);
    else if (!button || titleBar->isAncestorOf(button))
        bindSystemButton(type, button, true);
}

void NMainWindowPrivate::bindSystemButton(NMainWindow::SystemButtonType type, QAbstractButton* button, bool connectClick) {
    Q_Q(NMainWindow);
    const int index = static_cast<int>(type);
    if (systemButtons[index] == button)
        return;
    QObject::disconnect(buttonConnections[index]);
    buttonConnections[index] = {};
    auto* previous = systemButtons[index].data();
    if (previous && (type == NMainWindow::Theme || type == NMainWindow::Pin || NFramelessHelper::useNativeSystemButtons()))
        frameless->setHitTestVisible(previous, false);
    systemButtons[index] = button;

    QPointer<NMainWindow> guard(q);
    QPointer<QWidget> current(titleBar);
    QPointer<QAbstractButton> registered(button);
    if (type == NMainWindow::Theme || type == NMainWindow::Pin || NFramelessHelper::useNativeSystemButtons()) {
        if (button)
            frameless->setHitTestVisible(button, true);
    } else {
        switch (type) {
            case NMainWindow::WindowIcon: frameless->setSystemButton(NFramelessHelper::WindowIcon, button); break;
            case NMainWindow::Minimize: frameless->setSystemButton(NFramelessHelper::Minimize, button); break;
            case NMainWindow::Maximize: frameless->setSystemButton(NFramelessHelper::Maximize, button); break;
            case NMainWindow::Close: frameless->setSystemButton(NFramelessHelper::Close, button); break;
            default: break;
        }
    }
    if (!guard || !registered || titleBar != current || systemButtons[index] != registered)
        return;
    if (type == NMainWindow::Pin) {
        const QSignalBlocker blocker(button);
        button->setCheckable(true);
        button->setChecked(q->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
    }
    if (connectClick) {
        buttonConnections[index] = QObject::connect(button, &QAbstractButton::clicked, q,
            [this, type](bool checked) { triggerSystemButton(type, checked); });
    }
}

void NMainWindowPrivate::syncMenuBar(QMenuBar* menu) {
    if (menuBar && menuBar != menu)
        frameless->setHitTestVisible(menuBar, false);
    menuBar = menu;
    if (menu)
        frameless->setHitTestVisible(menu, true);
}

void NMainWindowPrivate::triggerSystemButton(NMainWindow::SystemButtonType type, bool checked) {
    Q_Q(NMainWindow);
    QPointer<NMainWindow> guard(q);
    switch (type) {
        case NMainWindow::Minimize:
            q->showMinimized();
            break;
        case NMainWindow::Maximize: {
            const bool maximize = !q->isMaximized();
            if (maximize)
                q->showMaximized();
            else
                q->showNormal();
            break;
        }
        case NMainWindow::Close:
            q->close();
            break;
        case NMainWindow::Pin:
            q->setAlwaysOnTop(checked);
            break;
        case NMainWindow::Theme: {
            const bool dark = !nTheme->isDarkMode();
            nTheme->setThemeMode(dark ? NThemeType::Dark : NThemeType::Light);
            if (guard)
                emit q->themeToggled(nTheme->isDarkMode());
            break;
        }
        default: break;
    }
}
