#include "QtNativeUI/NMainWindow.h"

#include <QPainter>
#include <qevent.h>

#include "../private/nframelesshelper_p.h"
#include "../private/nmainwindow_p.h"
#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NWindowBar.h"
#include "QtNativeUI/NWindowButton.h"

NMainWindow::NMainWindow(QWidget* parent) : QMainWindow(parent), d_ptr(new NMainWindowPrivate()) {
    d_ptr->q_ptr = this;

    Q_D(NMainWindow);
    d->setupFrameless();
    setTitleBarWidget(nullptr);
    d->syncWindowHandle();
}

NMainWindow::~NMainWindow() { delete d_ptr; }

void NMainWindow::setAlwaysOnTop(bool enabled) {
    Q_D(NMainWindow);
    if (isAlwaysOnTop() == enabled)
        return;
    const bool visible = isVisible();
    const auto state = windowState();
    QPointer<NMainWindow> guard(this);
    ++d->changingWindowFlags;
    setWindowFlag(Qt::WindowStaysOnTopHint, enabled);
    if (!guard)
        return;
    if (visible) {
        setWindowState(state);
        if (!guard)
            return;
        show();
        if (!guard)
            return;
    }
    --d->changingWindowFlags;
    d->syncWindowState();
}

bool NMainWindow::isAlwaysOnTop() const {
    return windowFlags().testFlag(Qt::WindowStaysOnTopHint);
}

bool NMainWindow::event(QEvent* event) {
    Q_D(NMainWindow);
    const auto type = event->type();
    if (type == QEvent::Close)
        d->closeAccepted = false;
    QPointer<NMainWindow> guard(this);
    const bool handled = QMainWindow::event(event);
    if (!guard)
        return handled;

    if (type == QEvent::Close) {
        d->closeAccepted = event->isAccepted();
        if (d->closeAccepted && isHidden()) {
            d->closeAccepted = false;
            emit windowClosed();
        }
    } else if (type == QEvent::HideToParent && d->closeAccepted && isHidden()) {
        d->closeAccepted = false;
        emit windowClosed();
    } else if (type == QEvent::WindowStateChange || type == QEvent::WinIdChange
               || type == QEvent::ParentChange || type == QEvent::Show) {
        if (type == QEvent::Show)
            d->closeAccepted = false;
        d->syncWindowHandle();
    }
    return handled;
}

void NMainWindow::paintEvent(QPaintEvent* event) {
    Q_D(NMainWindow);

    if (d->frameless->windowEffect() == NFramelessHelper::None) {
        QPainter painter(this);
        painter.fillRect(event->rect(), d->frameless->backgroundColor());
    }

    QMainWindow::paintEvent(event);
}

void NMainWindow::setWindowEffect(WindowEffectType type) {
    Q_D(NMainWindow);
    d->frameless->setWindowEffect(static_cast<NFramelessHelper::WindowEffectType>(type));
}

NMainWindow::WindowEffectType NMainWindow::windowEffect() const {
    Q_D(const NMainWindow);
    return static_cast<WindowEffectType>(d->frameless->windowEffect());
}

void NMainWindow::setGlassCornerRadius(qreal radius) {
    Q_D(NMainWindow);
    d->frameless->setGlassCornerRadius(radius);
}

qreal NMainWindow::glassCornerRadius() const {
    Q_D(const NMainWindow);
    return d->frameless->glassCornerRadius();
}

void NMainWindow::setGlassTintColor(const QColor& color) {
    Q_D(NMainWindow);
    d->frameless->setGlassTintColor(color);
}

QColor NMainWindow::glassTintColor() const {
    Q_D(const NMainWindow);
    return d->frameless->glassTintColor();
}

bool NMainWindow::isGlassEffectSupported() {
    return NFramelessHelper::isGlassEffectSupported();
}

int NMainWindow::borderThickness() const {
    Q_D(const NMainWindow);
    return d->frameless->borderThickness();
}

int NMainWindow::titleBarHeight() const {
    Q_D(const NMainWindow);
    return d->frameless->titleBarHeight();
}

#ifdef Q_OS_MAC
void NMainWindow::setSystemButtonAreaCallback(const std::function<QRect(const QSize&)>& callback) {
    Q_D(NMainWindow);
    d->frameless->setSystemButtonAreaCallback(callback);
}

void NMainWindow::setNativeSystemButtonsVisible(bool visible) {
    Q_D(NMainWindow);
    d->frameless->setNativeSystemButtonsVisible(visible);
}
#endif

bool NMainWindow::setWindowAttribute(const QString& key, const QVariant& value) {
    Q_D(NMainWindow);
    return d->frameless->setWindowAttribute(key, value);
}

QVariant NMainWindow::windowAttribute(const QString& key) const {
    Q_D(const NMainWindow);
    return d->frameless->windowAttribute(key);
}

NWindowBar* NMainWindow::windowBar() const {
    Q_D(const NMainWindow);
    return qobject_cast<NWindowBar*>(d->titleBar.data());
}

void NMainWindow::setSystemButton(SystemButtonType type, QAbstractButton* button) {
    Q_D(NMainWindow);
    d->setSystemButton(type, button);
}

QAbstractButton* NMainWindow::systemButton(SystemButtonType type) const {
    Q_D(const NMainWindow);
    const int index = static_cast<int>(type);
    return d->titleBar && index >= 0 && index < int(d->systemButtons.size())
               ? d->systemButtons[index].data() : nullptr;
}

void NMainWindow::setHitTestVisible(QWidget* widget, bool visible) {
    Q_D(NMainWindow);
    if (widget && (!visible || (d->titleBar && d->titleBar->isAncestorOf(widget))))
        d->frameless->setHitTestVisible(widget, visible);
}

void NMainWindow::setTitleBarWidget(QWidget* widget) {
    Q_D(NMainWindow);
    d->setTitleBar(widget);
}

QWidget* NMainWindow::titleBarWidget() const {
    Q_D(const NMainWindow);
    return d->titleBar;
}

QWK::WidgetWindowAgent* NMainWindow::windowAgent() const {
    Q_D(const NMainWindow);
    return d->frameless->windowAgent();
}

void NMainWindow::setMenuBar(QMenuBar* menuBar) {
    if (auto* bar = windowBar())
        bar->setMenuBar(menuBar);
}

QMenuBar* NMainWindow::menuBar() const {
    auto* bar = windowBar();
    return bar ? bar->menuBar() : nullptr;
}
