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
}

NMainWindow::~NMainWindow() { delete d_ptr; }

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
    const WindowEffectType previous = windowEffect();
    d->frameless->setWindowEffect(static_cast<NFramelessHelper::WindowEffectType>(type));
    const WindowEffectType current = windowEffect();
    if (current != previous) {
        emit windowEffectChanged(current);
    }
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
