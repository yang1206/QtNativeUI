#include "QtNativeUI/NDialog.h"

#include <QPainter>
#include <QVBoxLayout>
#include <qevent.h>

#include "../private/ndialog_p.h"
#include "../private/nframelesshelper_p.h"
#include "QtNativeUI/NWindowBar.h"

NDialog::NDialog(QWidget* parent) : QDialog(parent), d_ptr(new NDialogPrivate()) {
    d_ptr->q_ptr = this;

    Q_D(NDialog);
    d->setupFrameless();
    d->setupLayout();
    d->setupDefaultWindowBar();

    connect(d->windowBar, &NWindowBar::closeRequested, this, &QDialog::reject);
}

NDialog::~NDialog() {
    disconnect(d_ptr->titleBarDestroyed);
    delete d_ptr;
}

void NDialog::paintEvent(QPaintEvent* event) {
    Q_D(NDialog);

    if (d->frameless->windowEffect() == NFramelessHelper::None) {
        QPainter painter(this);
        painter.fillRect(event->rect(), d->frameless->backgroundColor());
    }

    QDialog::paintEvent(event);
}

void NDialog::setWindowEffect(WindowEffectType type) {
    Q_D(NDialog);
    d->frameless->setWindowEffect(static_cast<NFramelessHelper::WindowEffectType>(type));
}

NDialog::WindowEffectType NDialog::windowEffect() const {
    Q_D(const NDialog);
    return static_cast<WindowEffectType>(d->frameless->windowEffect());
}

void NDialog::setGlassCornerRadius(qreal radius) {
    Q_D(NDialog);
    d->frameless->setGlassCornerRadius(radius);
}

qreal NDialog::glassCornerRadius() const {
    Q_D(const NDialog);
    return d->frameless->glassCornerRadius();
}

void NDialog::setGlassTintColor(const QColor& color) {
    Q_D(NDialog);
    d->frameless->setGlassTintColor(color);
}

QColor NDialog::glassTintColor() const {
    Q_D(const NDialog);
    return d->frameless->glassTintColor();
}

bool NDialog::isGlassEffectSupported() {
    return NFramelessHelper::isGlassEffectSupported();
}

int NDialog::borderThickness() const {
    Q_D(const NDialog);
    return d->frameless->borderThickness();
}

int NDialog::titleBarHeight() const {
    Q_D(const NDialog);
    return d->frameless->titleBarHeight();
}

#ifdef Q_OS_MAC
void NDialog::setSystemButtonAreaCallback(const std::function<QRect(const QSize&)>& callback) {
    Q_D(NDialog);
    d->frameless->setSystemButtonAreaCallback(callback);
}

void NDialog::setNativeSystemButtonsVisible(bool visible) {
    Q_D(NDialog);
    d->frameless->setNativeSystemButtonsVisible(visible);
}
#endif

bool NDialog::setWindowAttribute(const QString& key, const QVariant& value) {
    Q_D(NDialog);
    return d->frameless->setWindowAttribute(key, value);
}

QVariant NDialog::windowAttribute(const QString& key) const {
    Q_D(const NDialog);
    return d->frameless->windowAttribute(key);
}

void NDialog::setTitleBar(QWidget* widget) {
    Q_D(NDialog);

    if (widget && (widget == this || widget->isAncestorOf(this) || widget == d->contentWidget))
        return;

    QPointer<QWidget> next = widget ? widget : d->windowBar.data();
    if (!next || next == d->titleBar)
        return;

    QPointer<NDialog> guard(this);
    const auto isCurrent = [&] { return guard && next && d->titleBar == next; };
    disconnect(d->titleBarDestroyed);
    auto* previous = d->titleBar.data();
    d->titleBar = next;
    const bool useDefault = next == d->windowBar.data();
    if (!useDefault) {
        d->titleBarDestroyed = connect(next, &QObject::destroyed, this, [this, d] {
            d->titleBar.clear();
            setTitleBar(nullptr);
        });
    }
    if (previous && previous->parentWidget() == this) {
        d->mainLayout->removeWidget(previous);
        previous->hide();
    }
    if (!isCurrent())
        return;
    d->mainLayout->insertWidget(0, next);
    if (!isCurrent())
        return;
    next->setVisible(!useDefault || d->showWindowBar);
    if (!isCurrent())
        return;
    // QWindowKit clears the system button mappings when the title bar changes.
    d->frameless->setTitleBar(next);
    if (useDefault && isCurrent())
        d->registerSystemButtons();
}

QWidget* NDialog::titleBar() const {
    Q_D(const NDialog);
    return d->titleBar;
}

NWindowBar* NDialog::windowBar() const {
    Q_D(const NDialog);
    return d->windowBar;
}

void NDialog::setWindowBarVisible(bool visible) {
    Q_D(NDialog);
    d->showWindowBar = visible;
    if (d->windowBar && d->titleBar == d->windowBar.data())
        d->windowBar->setVisible(visible);
}

bool NDialog::windowBarVisible() const {
    Q_D(const NDialog);
    return d->windowBar ? d->windowBar->isVisible() : false;
}

void NDialog::setContentWidget(QWidget* widget) {
    Q_D(NDialog);

    if (widget == d->contentWidget)
        return;
    if (widget && (widget == this || widget->isAncestorOf(this) || widget == d->windowBar || widget == d->titleBar))
        return;

    QPointer<NDialog> guard(this);
    auto* previous = d->contentWidget.data();
    d->contentWidget = widget;
    if (previous && previous->parentWidget() == this) {
        d->mainLayout->removeWidget(previous);
        previous->hide();
    }
    if (!guard || !widget || d->contentWidget != widget)
        return;
    d->mainLayout->addWidget(widget, 1);
    if (guard && d->contentWidget == widget)
        widget->show();
}

QWidget* NDialog::contentWidget() const {
    Q_D(const NDialog);
    return d->contentWidget;
}

void NDialog::setHitTestVisible(QWidget* widget, bool visible) {
    Q_D(NDialog);
    d->frameless->setHitTestVisible(widget, visible);
}

void NDialog::setSystemButton(SystemButtonType type, QAbstractButton* button) {
    Q_D(NDialog);

    NFramelessHelper::SystemButtonType helperType;
    switch (type) {
        case Minimize:
            helperType = NFramelessHelper::Minimize;
            break;
        case Maximize:
            helperType = NFramelessHelper::Maximize;
            break;
        case Close:
            helperType = NFramelessHelper::Close;
            break;
        default:
            return;
    }

    d->frameless->setSystemButton(helperType, button);
}

QWK::WidgetWindowAgent* NDialog::windowAgent() const {
    Q_D(const NDialog);
    return d->frameless->windowAgent();
}
