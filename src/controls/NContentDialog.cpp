#include <QtNativeUI/NContentDialog.h>
#include "../private/ncontentdialog_p.h"

#include <QHideEvent>
#include <QPainterPath>
#include <QResizeEvent>
#include <QShowEvent>

#include "QtNativeUI/NOverlay.h"
#include "QtNativeUI/NTheme.h"
#include "nframelesshelper_p.h"

Q_PROPERTY_CREATE_Q_CPP(NContentDialog, int, BorderRadius)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, QString, Title)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, QString, Content)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, QString, PrimaryButtonText)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, QString, SecondaryButtonText)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, QString, CloseButtonText)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, bool, IsPrimaryButtonEnabled)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, bool, IsSecondaryButtonEnabled)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, bool, IsCloseButtonEnabled)
Q_PROPERTY_CREATE_Q_CPP(NContentDialog, bool, DefaultButton)

NContentDialog::NContentDialog(QWidget* parent) : QDialog(parent), d_ptr(new NContentDialogPrivate()) {
    Q_D(NContentDialog);
    d->q_ptr = this;
    resize(400, height());
    setWindowModality(Qt::ApplicationModal);
    setObjectName("NContentDialog");

    d->initialize();
}

NContentDialog::~NContentDialog() {}

void NContentDialog::setContentWidget(QWidget* widget) {
    Q_D(NContentDialog);
    if (!widget || widget == d->_contentWidget || widget == this || widget->isAncestorOf(this)
        || widget == d->_titleBarWidget || widget == d->_buttonWidget)
        return;

    QPointer<NContentDialog> guard(this);
    auto* previous = d->_contentWidget.data();
    d->_contentWidget = widget;
    if (previous && previous->parentWidget() == this) {
        d->_mainLayout->removeWidget(previous);
        previous->hide();
    }
    if (!guard || d->_contentWidget != widget)
        return;
    d->_mainLayout->insertWidget(1, widget, 1);
    if (guard && d->_contentWidget == widget)
        widget->show();
}

NContentDialog::DialogResult NContentDialog::showDialog() {
    // exec() may delete the dialog before it returns (WA_DeleteOnClose).
    DialogResult result = ResultNone;
    const auto connection = connect(this, &NContentDialog::dialogClosed, this,
                                    [&result](DialogResult value) { result = value; });
    QDialog::exec();
    QObject::disconnect(connection);
    return result;
}

void NContentDialog::closeDialog() { close(); }

NContentDialog::DialogResult NContentDialog::result() const {
    Q_D(const NContentDialog);
    return d->_dialogResult;
}

void NContentDialog::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    if (event->spontaneous())
        return;
    Q_D(NContentDialog);

    d->_open = true;
    d->_dialogResult = ResultNone;
    d->setupContentLayout();
    d->updateButtonsLayout();

#ifdef Q_OS_MAC
    d->_frameless->setNativeSystemButtonsVisible(false);
#endif

    if (auto* parent = parentWidget()) {
        if (!d->_overlay) {
            d->_overlay = new NOverlay(parent->window());
            d->_overlay->setOpacity(90);
        }
        d->_overlay->showOverlay(parent->window());
    }

    emit dialogOpened();
}

void NContentDialog::hideEvent(QHideEvent* event) {
    QDialog::hideEvent(event);
    Q_D(NContentDialog);
    if (!event->spontaneous() && d->_overlay)
        d->_overlay->hideOverlay();
}

void NContentDialog::paintEvent(QPaintEvent* event) {
    Q_D(NContentDialog);
    QPainter painter(this);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

    nTheme->drawEffectShadow(
        &painter, rect(), d->_shadowBorderWidth, d->_pBorderRadius, NDesignTokenKey::ElevationRest);

    QColor bgColor;
    if (d->_isDark) {
        bgColor = NThemeColor(NFluentColorKey::SolidBackgroundFillColorQuarternary, NThemeType::Dark);
    } else {
        bgColor = NThemeColor(NFluentColorKey::SolidBackgroundFillColorQuarternary, NThemeType::Light);
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(bgColor);
#ifdef Q_OS_WIN
    painter.drawRect(rect());
#endif

#ifdef Q_OS_MACOS
    QPainterPath path;
    path.addRoundedRect(rect(), d->_pBorderRadius, d->_pBorderRadius);
    painter.drawPath(path);
#endif

    painter.setPen(NThemeColor(NFluentColorKey::DividerStrokeColorDefault, d->_themeMode));
    painter.drawLine(rect().x(), height() - 60, rect().right(), height() - 60);

    painter.setBrush(NThemeColor(NFluentColorKey::SolidBackgroundFillColorBase, nTheme->themeMode()));
    painter.setPen(NThemeColor(NFluentColorKey::DividerStrokeColorDefault, d->_themeMode));
    painter.drawRoundedRect(QRectF(0, height() - 60, width(), 60), 8, 8);
    QDialog::paintEvent(event);
}

void NContentDialog::keyPressEvent(QKeyEvent* event) { event->accept(); }

void NContentDialog::resizeEvent(QResizeEvent* event) { QDialog::resizeEvent(event); }
