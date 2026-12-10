#include "QtNativeUI/NInfoBar.h"

#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QPainter>
#include <QResizeEvent>

#include "../private/ninfobar_p.h"

namespace {

QWidget* resolveInfoBarParent(QWidget* parent) {
    if (parent) {
        return parent;
    }

    if (QWidget* active = QApplication::activeWindow())
        return active;

    const QList<QWidget*> widgetList = QApplication::topLevelWidgets();
    for (QWidget* widget : widgetList) {
        if (widget->isVisible() && widget->windowType() != Qt::Popup && widget->windowType() != Qt::ToolTip) {
            return widget;
        }
    }
    return nullptr;
}

} // namespace

NInfoBar::NInfoBar(NInfoBarType::PositionPolicy position,
                   NInfoBarType::InfoMode       severity,
                   QString&                     title,
                   QString&                     message,
                   int                          displayDuration,
                   QWidget*                     parent,
                   bool                         showCloseButton)
    : QWidget{parent}, d_ptr(new NInfoBarPrivate()) {
    Q_D(NInfoBar);
    d->q_ptr                   = this;
    d->_isFloatingNotification = true;
    d->_position               = position;
    d->setup(severity, title, message, showCloseButton);
    d->showNotification(displayDuration);
}

NInfoBar::~NInfoBar() {
    Q_D(NInfoBar);
    if (d->_manager)
        d->_manager->remove(this);
}

void NInfoBar::dismiss() {
    Q_D(NInfoBar);
    if (d->_isFloatingNotification) {
        d->requestDismiss();
        return;
    }
    close();
}

NInfoBar* NInfoBar::information(NInfoBarType::PositionPolicy position,
                                QString                      title,
                                QString                      message,
                                int                          displayDuration,
                                QWidget*                     parent,
                                bool                         showCloseButton) {
    parent = resolveInfoBarParent(parent);
    if (!parent) {
        return nullptr;
    }

    return new NInfoBar(position, NInfoBarType::Information, title, message, displayDuration, parent, showCloseButton);
}

NInfoBar::NInfoBar(NInfoBarType::InfoMode severity,
                   const QString&         title,
                   const QString&         message,
                   QWidget*               parent,
                   bool                   showCloseButton)
    : QWidget{parent}, d_ptr(new NInfoBarPrivate()) {
    Q_D(NInfoBar);
    d->q_ptr = this;
    d->setup(severity, title, message, showCloseButton);
}

void NInfoBar::addWidget(QWidget* widget) {
    Q_D(NInfoBar);
    if (widget && d->_widgetsLayout) {
        d->_widgetsLayout->addWidget(widget);
        d->calculateTextLayout();
    }
}

NInfoBar* NInfoBar::success(NInfoBarType::PositionPolicy position,
                            QString                      title,
                            QString                      message,
                            int                          displayDuration,
                            QWidget*                     parent,
                            bool                         showCloseButton) {
    parent = resolveInfoBarParent(parent);
    if (!parent) {
        return nullptr;
    }

    return new NInfoBar(position, NInfoBarType::Success, title, message, displayDuration, parent, showCloseButton);
}

NInfoBar* NInfoBar::warning(NInfoBarType::PositionPolicy position,
                            QString                      title,
                            QString                      message,
                            int                          displayDuration,
                            QWidget*                     parent,
                            bool                         showCloseButton) {
    parent = resolveInfoBarParent(parent);
    if (!parent) {
        return nullptr;
    }

    return new NInfoBar(position, NInfoBarType::Warning, title, message, displayDuration, parent, showCloseButton);
}

NInfoBar* NInfoBar::error(NInfoBarType::PositionPolicy position,
                          QString                      title,
                          QString                      message,
                          int                          displayDuration,
                          QWidget*                     parent,
                          bool                         showCloseButton) {
    parent = resolveInfoBarParent(parent);
    if (!parent) {
        return nullptr;
    }

    return new NInfoBar(position, NInfoBarType::Error, title, message, displayDuration, parent, showCloseButton);
}

void NInfoBar::paintEvent(QPaintEvent*) {
    Q_D(NInfoBar);
    QPainter painter(this);
    d->paint(&painter);
}

void NInfoBar::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (event->oldSize().width() != event->size().width()) {
        Q_D(NInfoBar);
        d->calculateTextLayout();
    }
}

void NInfoBar::closeEvent(QCloseEvent* event) {
    Q_D(NInfoBar);
    if (d->_isFloatingNotification) {
        event->ignore();
        d->requestDismiss();
        return;
    }
    QWidget::closeEvent(event);
}

void NInfoBar::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::LayoutDirectionChange) {
        Q_D(NInfoBar);
        d->calculateTextLayout();
    }
}
