#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QGraphicsEffect>
#include <QGuiApplication>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QTimer>
#include <QVariantAnimation>
#include <QtNativeUI/NComboBox.h>
#ifdef Q_OS_WIN
#include <QtCore/qt_windows.h>
#endif

#include "../private/ncombobox_p.h"
#include "QtNativeUI/NMenu.h"
#include "QtNativeUI/NScrollBar.h"
#include "QtNativeUI/NTheme.h"

#ifdef Q_OS_WIN
namespace {
class ComboPopupReveal final : public QGraphicsEffect {
  public:
    explicit ComboPopupReveal(QWidget* popup) : QGraphicsEffect(popup), motion(new QVariantAnimation(this)) {
        motion->setDuration(180);
        motion->setStartValue(0.0);
        motion->setEndValue(1.0);
        motion->setEasingCurve(QEasingCurve::OutQuad);
        connect(motion, &QVariantAnimation::valueChanged, this, [this] { update(); });
        connect(motion, &QVariantAnimation::finished, this, &ComboPopupReveal::stop);
    }

    void start(bool upward) {
        opensUp = upward;
        setEnabled(true);
        motion->start();
    }

    void stop() {
        motion->stop();
        frame = QPixmap();
        setEnabled(false);
    }

  protected:
    void draw(QPainter* painter) override {
        if (frame.isNull())
            frame = sourcePixmap(Qt::LogicalCoordinates, &frameOrigin, NoPad);
        if (frame.isNull()) {
            drawSource(painter);
            return;
        }

        const QRectF surface(QPointF(frameOrigin), frame.deviceIndependentSize());
        const qreal  progress = motion->currentValue().toReal();
        const qreal  height   = surface.height() * (0.20 + 0.80 * progress);
        QRectF       visible  = surface;
        if (opensUp)
            visible.setTop(surface.bottom() - height);
        else
            visible.setHeight(height);
        painter->save();
        painter->setClipRect(visible, Qt::IntersectClip);
        painter->setOpacity(painter->opacity() * (0.6 + 0.4 * progress));
        painter->drawPixmap(frameOrigin, frame);
        painter->restore();
    }

    void sourceChanged(ChangeFlags flags) override {
        if (flags.testFlag(SourceBoundingRectChanged))
            frame = QPixmap();
    }

  private:
    QVariantAnimation* motion;
    QPixmap            frame;
    QPoint             frameOrigin;
    bool               opensUp = false;
};
} // namespace
#endif

Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBackgroundColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBackgroundColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBackgroundHoverColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBackgroundHoverColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBackgroundFocusColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBackgroundFocusColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBackgroundDisabledColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBackgroundDisabledColor)

Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightTextColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkTextColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightTextDisabledColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkTextDisabledColor)

Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBorderColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBorderColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBorderDisabledColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBorderDisabledColor)

Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightBottomLineColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkBottomLineColor)

Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightDropdownButtonBgColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkDropdownButtonBgColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightDropdownButtonHoverColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkDropdownButtonHoverColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightDropdownButtonPressColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkDropdownButtonPressColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightDropdownButtonDisabledColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkDropdownButtonDisabledColor)

Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightSelectionBackgroundColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkSelectionBackgroundColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, LightSelectionTextColor)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, QColor, DarkSelectionTextColor)

Q_PROPERTY_CREATE_Q_CPP(NComboBox, int, BorderRadius)
Q_PROPERTY_CREATE_Q_CPP(NComboBox, int, BorderWidth)

NComboBox::NComboBox(QWidget* parent) : QComboBox(parent), d_ptr(new NComboBoxPrivate()) { init(); }

NComboBox::NComboBox(const QStringList& items, QWidget* parent) : QComboBox(parent), d_ptr(new NComboBoxPrivate()) {
    init();
    addItems(items);
}

NComboBox::~NComboBox() {
    Q_D(NComboBox);
    if (d->_popup) {
        d->_popup->removeEventFilter(this);
        // Closing the native popup can re-enter Qt painting and focus handling.
        // Do it before d_ptr and the state used by the popup style are destroyed.
        d->_popup->hide();
    }
}

void NComboBox::init() {
    Q_D(NComboBox);
    d->q_ptr      = this;
    d->_themeMode = nTheme->themeMode();
    d->_isDark    = nTheme->isDarkMode();

    d->_pLightBackgroundColor         = NThemeColor(NFluentColorKey::ControlFillColorDefault, NThemeType::Light);
    d->_pDarkBackgroundColor          = NThemeColor(NFluentColorKey::ControlFillColorDefault, NThemeType::Dark);
    d->_pLightBackgroundHoverColor    = NThemeColor(NFluentColorKey::ControlFillColorSecondary, NThemeType::Light);
    d->_pDarkBackgroundHoverColor     = NThemeColor(NFluentColorKey::ControlFillColorSecondary, NThemeType::Dark);
    d->_pLightBackgroundFocusColor    = NThemeColor(NFluentColorKey::ControlFillColorInputActive, NThemeType::Light);
    d->_pDarkBackgroundFocusColor     = NThemeColor(NFluentColorKey::ControlFillColorInputActive, NThemeType::Dark);
    d->_pLightBackgroundDisabledColor = NThemeColor(NFluentColorKey::ControlFillColorDisabled, NThemeType::Light);
    d->_pDarkBackgroundDisabledColor  = NThemeColor(NFluentColorKey::ControlFillColorDisabled, NThemeType::Dark);

    d->_pLightBorderColor         = NThemeColor(NFluentColorKey::ControlStrokeColorDefault, NThemeType::Light);
    d->_pDarkBorderColor          = NThemeColor(NFluentColorKey::ControlStrokeColorDefault, NThemeType::Dark);
    d->_pLightBorderDisabledColor = NThemeColor(NFluentColorKey::ControlStrokeColorDefault, NThemeType::Light);
    d->_pDarkBorderDisabledColor  = NThemeColor(NFluentColorKey::ControlStrokeColorDefault, NThemeType::Dark);

    d->_pLightTextColor         = NThemeColor(NFluentColorKey::TextFillColorPrimary, NThemeType::Light);
    d->_pDarkTextColor          = NThemeColor(NFluentColorKey::TextFillColorPrimary, NThemeType::Dark);
    d->_pLightTextDisabledColor = NThemeColor(NFluentColorKey::TextFillColorDisabled, NThemeType::Light);
    d->_pDarkTextDisabledColor  = NThemeColor(NFluentColorKey::TextFillColorDisabled, NThemeType::Dark);

    d->_pLightDropdownButtonBgColor    = NThemeColor(NFluentColorKey::ControlFillColorTransparent, NThemeType::Light);
    d->_pDarkDropdownButtonBgColor     = NThemeColor(NFluentColorKey::ControlFillColorTransparent, NThemeType::Dark);
    d->_pLightDropdownButtonHoverColor = NThemeColor(NFluentColorKey::SubtleFillColorTertiary, NThemeType::Light);
    d->_pDarkDropdownButtonHoverColor  = NThemeColor(NFluentColorKey::SubtleFillColorTertiary, NThemeType::Dark);
    d->_pLightDropdownButtonPressColor = NThemeColor(NFluentColorKey::SubtleFillColorSecondary, NThemeType::Light);
    d->_pDarkDropdownButtonPressColor  = NThemeColor(NFluentColorKey::SubtleFillColorSecondary, NThemeType::Dark);
    d->_pLightDropdownButtonDisabledColor = NThemeColor(NFluentColorKey::SubtleFillColorDisabled, NThemeType::Light);
    d->_pDarkDropdownButtonDisabledColor  = NThemeColor(NFluentColorKey::SubtleFillColorDisabled, NThemeType::Dark);

    d->_pLightSelectionBackgroundColor = nTheme->accentColor().normal();
    d->_pDarkSelectionBackgroundColor  = nTheme->accentColor().normal();

    d->_pLightBottomLineColor = QColor(0x86, 0x86, 0x86);
    d->_pDarkBottomLineColor  = QColor(0x9A, 0x9A, 0x9A);

    bool useDarkTextOnLight = d->_pLightSelectionBackgroundColor.lightnessF() > 0.5;
    bool useDarkTextOnDark  = d->_pDarkSelectionBackgroundColor.lightnessF() > 0.5;

    d->_pLightSelectionTextColor = useDarkTextOnLight ? QColor(0x00, 0x00, 0x00) : QColor(0xFF, 0xFF, 0xFF);
    d->_pDarkSelectionTextColor  = useDarkTextOnDark ? QColor(0x00, 0x00, 0x00) : QColor(0xFF, 0xFF, 0xFF);

    d->_pBorderRadius = NDesignToken(NDesignTokenKey::CornerRadiusDefault).toInt();
    d->_pBorderWidth  = 1;

    d->_comboBoxStyle = new NComboBoxStyle(d);
    d->_comboBoxStyle->setParent(this);
    setStyle(d->_comboBoxStyle);

    setObjectName("NComboBox");
    setMinimumHeight(35);

    setView(new QListView(this));
    QAbstractItemView* comboBoxView = this->view();
    comboBoxView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    NScrollBar* scrollBar = new NScrollBar(this);
    comboBoxView->setVerticalScrollBar(scrollBar);

    comboBoxView->setAutoScroll(true);
    comboBoxView->setObjectName("NComboBoxView");
    comboBoxView->setStyleSheet("#NComboBoxView{background-color:transparent;}");
    comboBoxView->setStyle(d->_comboBoxStyle);
    observePopup();
    QComboBox::setMaxVisibleItems(5);
    connect(nTheme, &NTheme::themeModeChanged, this, [this](NThemeType::ThemeMode themeMode) {
        Q_D(NComboBox);
        d->_themeMode = themeMode;
        d->_isDark    = nTheme->isDarkMode();
        update();
    });

    connect(nTheme, &NTheme::accentColorChanged, this, [this](const NAccentColor& accentColor) {
        Q_D(NComboBox);

        d->_pLightSelectionBackgroundColor = accentColor.normal();
        d->_pDarkSelectionBackgroundColor  = accentColor.normal();

        bool useDarkTextOnLight = d->_pLightSelectionBackgroundColor.lightnessF() > 0.5;
        bool useDarkTextOnDark  = d->_pDarkSelectionBackgroundColor.lightnessF() > 0.5;

        d->_pLightSelectionTextColor = useDarkTextOnLight ? QColor(0x00, 0x00, 0x00) : QColor(0xFF, 0xFF, 0xFF);
        d->_pDarkSelectionTextColor  = useDarkTextOnDark ? QColor(0x00, 0x00, 0x00) : QColor(0xFF, 0xFF, 0xFF);

        update();
    });
}

QLineEdit* NComboBox::getLineEdit() const { return lineEdit(); }

bool NComboBox::isPopupVisible() const {
    Q_D(const NComboBox);
    return d->_popup && d->_popup->isVisible();
}

void NComboBox::observePopup() {
    Q_D(NComboBox);
    QWidget* popup = view()->window();
    if (d->_popup == popup || popup == window() || popup->windowType() != Qt::Popup)
        return;
    if (d->_popup)
        d->_popup->removeEventFilter(this);

    d->_popup = popup;
#ifdef Q_OS_WIN
    popup->setWindowFlags(popup->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
#endif
    popup->setAttribute(Qt::WA_TranslucentBackground);
    popup->setObjectName(QStringLiteral("NComboBoxContainer"));
    popup->setStyle(d->_comboBoxStyle);
    if (auto* layout = popup->layout())
        layout->setContentsMargins(6, 0, 6, 0);
    popup->installEventFilter(this);
}

void NComboBox::showPopup() {
    if (!isEnabled() || !isVisible() || count() == 0 || isPopupVisible())
        return;
    observePopup();
#ifdef Q_OS_WIN
    Q_D(NComboBox);
    if (QGuiApplication::platformName() == QStringLiteral("windows") && d->_popup) {
        BOOL systemAnimations = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &systemAnimations, 0);
        // Qt otherwise applies a snapshot-based scroll effect before showing the popup.
        const bool                qtComboEffect = QApplication::isEffectEnabled(Qt::UI_AnimateCombo);
        const QPointer<NComboBox> guard(this);
        if (qtComboEffect)
            QApplication::setEffectEnabled(Qt::UI_AnimateCombo, false);
        QComboBox::showPopup();
        if (qtComboEffect)
            QApplication::setEffectEnabled(Qt::UI_AnimateCombo, true);
        if (!guard)
            return;
        if (systemAnimations && isPopupVisible()) {
            auto* effect = dynamic_cast<ComboPopupReveal*>(d->_popup->graphicsEffect());
            if (!d->_popup->graphicsEffect()) {
                effect = new ComboPopupReveal(d->_popup);
                d->_popup->setGraphicsEffect(effect);
            }
            if (effect)
                effect->start(d->_popup->geometry().center().y() < mapToGlobal(rect().center()).y());
        }
        return;
    }
#endif
    QComboBox::showPopup();
}

bool NComboBox::eventFilter(QObject* watched, QEvent* event) {
    Q_D(NComboBox);
    if (watched == d->_popup && (event->type() == QEvent::Show || event->type() == QEvent::Hide)) {
#ifdef Q_OS_WIN
        if (event->type() == QEvent::Hide) {
            if (auto* effect = dynamic_cast<ComboPopupReveal*>(d->_popup->graphicsEffect()))
                effect->stop();
        }
#endif
        update();
        if (!d->_popupNotificationPending) {
            d->_popupNotificationPending = true;
            QTimer::singleShot(0, d, [this, d] {
                d->_popupNotificationPending = false;
                const bool visible           = isPopupVisible();
                if (d->_reportedPopupVisible == visible)
                    return;
                d->_reportedPopupVisible = visible;
                emit popupVisibleChanged(visible);
            });
        }
    }
    return QComboBox::eventFilter(watched, event);
}

void NComboBox::contextMenuEvent(QContextMenuEvent* event) {
    auto* editor = lineEdit();
    if (!editor) {
        QComboBox::contextMenuEvent(event);
        return;
    }

    auto* menu = new NMenu(editor);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    QAction*   action       = nullptr;
    const bool readOnly     = editor->isReadOnly();
    const bool hasSelection = editor->hasSelectedText();

    if (!readOnly) {
        action = menu->addItem(tr("Undo"), NRegularIconType::ArrowUndo16Regular, QKeySequence::Undo);
        action->setEnabled(editor->isUndoAvailable());
        connect(action, &QAction::triggered, editor, &QLineEdit::undo);

        action = menu->addItem(tr("Redo"), NRegularIconType::ArrowRedo16Regular, QKeySequence::Redo);
        action->setEnabled(editor->isRedoAvailable());
        connect(action, &QAction::triggered, editor, &QLineEdit::redo);
        menu->addSeparator();
    }

#ifndef QT_NO_CLIPBOARD
    const bool canCopy = hasSelection && editor->echoMode() == QLineEdit::Normal;
    if (!readOnly) {
        action = menu->addItem(tr("Cut"), NRegularIconType::Cut16Regular, QKeySequence::Cut);
        action->setEnabled(canCopy);
        connect(action, &QAction::triggered, editor, &QLineEdit::cut);
    }

    action = menu->addItem(tr("Copy"), NRegularIconType::Copy16Regular, QKeySequence::Copy);
    action->setEnabled(canCopy);
    connect(action, &QAction::triggered, editor, &QLineEdit::copy);

    if (!readOnly) {
        action = menu->addItem(tr("Paste"), NRegularIconType::ClipboardPaste16Regular, QKeySequence::Paste);
        action->setEnabled(!QGuiApplication::clipboard()->text().isEmpty());
        connect(action, &QAction::triggered, editor, &QLineEdit::paste);
    }
#endif

    if (!readOnly) {
        action = menu->addItem(tr("Delete"), NRegularIconType::Delete16Regular);
        action->setEnabled(hasSelection);
        connect(action, &QAction::triggered, editor, [editor] {
            if (!editor->isReadOnly() && editor->hasSelectedText())
                editor->del();
        });
    }

    if (!menu->isEmpty())
        menu->addSeparator();
    action                    = menu->addItem(tr("Select All"), QKeySequence::SelectAll);
    const QString text        = editor->text();
    const bool    allSelected = editor->inputMask().isEmpty()
                                    ? editor->selectionStart() == 0 && editor->selectionEnd() == text.size()
                                    : editor->selectedText() == text;
    action->setEnabled(!text.isEmpty() && !allSelected);
    connect(action, &QAction::triggered, editor, &QLineEdit::selectAll);

    menu->popupContextMenu(event);
}
