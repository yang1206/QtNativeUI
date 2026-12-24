#include "ncontentdialog_p.h"
#include "nframelesshelper_p.h"

#include <QLabel>

#include "QtNativeUI/NOverlay.h"
#include "QtNativeUI/NPushButton.h"
#include "QtNativeUI/NTheme.h"

NContentDialogPrivate::NContentDialogPrivate(QObject* parent) : QObject(parent) {
    _pBorderRadius             = NDesignToken(NDesignTokenKey::CornerRadiusMedium).toInt();
    _pTitle                    = QString();
    _pContent                  = QString();
    _pPrimaryButtonText        = QObject::tr("OK");
    _pSecondaryButtonText      = QString();
    _pCloseButtonText          = QObject::tr("Cancel");
    _pIsPrimaryButtonEnabled   = true;
    _pIsSecondaryButtonEnabled = true;
    _pIsCloseButtonEnabled     = true;
    _pDefaultButton            = true;

    _themeMode = nTheme->themeMode();
    _isDark    = nTheme->isDarkMode();
}

NContentDialogPrivate::~NContentDialogPrivate() {
    if (_overlay) {
        delete _overlay;
    }
}

void NContentDialogPrivate::initialize() {
    Q_Q(NContentDialog);

    _frameless = new NFramelessHelper(q, q);
    _frameless->setup();

    // Both the buttons and the inherited QDialog close paths finish here.
    connect(q, &QDialog::finished, q, [this, q] {
        if (!_open)
            return;
        _open = false;
        emit q->dialogClosed(_dialogResult);
    });

    q->resize(400, 250);
    q->setWindowModality(Qt::ApplicationModal);

    _mainLayout = new QVBoxLayout(q);
    _mainLayout->setContentsMargins(0, 0, 0, 0);
    _mainLayout->setSpacing(0);

    _titleBarWidget          = new QWidget(q);
    QVBoxLayout* titleLayout = new QVBoxLayout(_titleBarWidget);
    titleLayout->setContentsMargins(24, 24, 24, 12);

    _titleLabel     = new QLabel(q);
    QFont titleFont = _titleLabel->font();
    titleFont.setPixelSize(NFontSizeToken(NDesignTokenKey::FontSizeTitle).toInt());
    titleFont.setWeight(static_cast<QFont::Weight>(NFontWeightToken(NDesignTokenKey::FontWeightBold).toInt()));
    titleFont.setBold(true);
    _titleLabel->setFont(titleFont);

    _contentLabel     = new QLabel(q);
    QFont contentFont = _contentLabel->font();
    contentFont.setPixelSize(NFontSizeToken(NDesignTokenKey::FontSizeBody).toInt());
    _contentLabel->setFont(contentFont);
    _contentLabel->setWordWrap(true);

    titleLayout->addWidget(_titleLabel);
    titleLayout->addWidget(_contentLabel);
    titleLayout->addStretch();

    _buttonWidget = new QWidget(q);
    _buttonWidget->setFixedHeight(60);
    auto* buttonLayout = new QHBoxLayout(_buttonWidget);
    buttonLayout->setSpacing(NSpacingToken(NDesignTokenKey::SpacingM).toInt());

    const auto createButton = [this, q](NContentDialog::DialogResult result, auto clicked, auto handler) {
        auto* button = new NPushButton(q);
        button->setMinimumSize(0, 0);
        button->setMaximumSize(QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX));
        button->setFixedHeight(38);
        connect(button, &NPushButton::clicked, q, [this, q, result, clicked, handler] {
            QPointer<NContentDialog> guard(q);
            _dialogResult = result;
            (q->*clicked)();
            if (!guard)
                return;
            (q->*handler)();
            // A callback may close, destroy or even reopen the dialog.
            if (guard && _dialogResult == result && q->isVisible() && result != NContentDialog::ResultSecondary)
                q->closeDialog();
        });
        return button;
    };
    _leftButton = createButton(NContentDialog::ResultClose, &NContentDialog::closeButtonClicked,
                               &NContentDialog::onCloseButtonClicked);
    _middleButton = createButton(NContentDialog::ResultSecondary, &NContentDialog::secondaryButtonClicked,
                                 &NContentDialog::onSecondaryButtonClicked);
    _rightButton = createButton(NContentDialog::ResultPrimary, &NContentDialog::primaryButtonClicked,
                                &NContentDialog::onPrimaryButtonClicked);
    _rightButton->setButtonType(NPushButton::Accent);
    buttonLayout->addWidget(_leftButton);
    buttonLayout->addWidget(_middleButton);
    buttonLayout->addWidget(_rightButton);

    _contentWidget              = new QWidget(q);
    QVBoxLayout* centralVLayout = new QVBoxLayout(_contentWidget);
    centralVLayout->setContentsMargins(15, 25, 15, 10);
    centralVLayout->addStretch();

    _mainLayout->addWidget(_titleBarWidget);
    _mainLayout->addWidget(_contentWidget, 1);
    _mainLayout->addWidget(_buttonWidget);

    QObject::connect(nTheme, &NTheme::themeModeChanged, q, [this, q](NThemeType::ThemeMode mode) {
        _themeMode = mode;
        _isDark    = nTheme->isDarkMode();
        q->update();
    });

    updateButtonsLayout();
}

void NContentDialogPrivate::updateButtonsLayout() {
    _leftButton->setText(_pCloseButtonText);
    _middleButton->setText(_pSecondaryButtonText);
    _rightButton->setText(_pPrimaryButtonText);

    _leftButton->setVisible(!_pCloseButtonText.isEmpty());
    _middleButton->setVisible(!_pSecondaryButtonText.isEmpty());
    _rightButton->setVisible(!_pPrimaryButtonText.isEmpty());

    _leftButton->setEnabled(_pIsCloseButtonEnabled);
    _middleButton->setEnabled(_pIsSecondaryButtonEnabled);
    _rightButton->setEnabled(_pIsPrimaryButtonEnabled);
}

void NContentDialogPrivate::setupContentLayout() {
    _titleLabel->setText(_pTitle);
    _titleLabel->setVisible(!_pTitle.isEmpty());

    _contentLabel->setText(_pContent);
    _contentLabel->setVisible(!_pContent.isEmpty());

    _titleBarWidget->setVisible(!_pTitle.isEmpty() || !_pContent.isEmpty());
}
