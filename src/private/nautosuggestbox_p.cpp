#include "nautosuggestbox_p.h"

#include <QApplication>
#include <QChildEvent>
#include <QKeyEvent>
#include <QMetaObject>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QScreen>
#include <QTimer>
#include <QUuid>
#include <QVBoxLayout>

#include "QtNativeUI/NAutoSuggestBox.h"
#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NLineEdit.h"
#include "QtNativeUI/NScrollBar.h"
#include "QtNativeUI/NTheme.h"
#include "nautosuggestmodel.h"
#include "nbaselistview.h"

NAutoSuggestion::NAutoSuggestion(QObject* parent) : QObject(parent) {
    _pIcon = NRegularIconType::None;
    _pFilledIcon = NFilledIconType::None;
    _pText = "";
    _pKey  = QUuid::createUuid().toString().remove("{").remove("}").remove("-");
    _pData = QVariantMap();
}

NAutoSuggestion::~NAutoSuggestion() {}

void NAutoSuggestion::setKey(const QString& key) {
    if (_pKey == key)
        return;
    // A property write may introduce duplicate IDs. Preserve first-match
    // order even if the caller has blocked the change notification.
    for (auto* owner = parent(); owner; owner = owner->parent()) {
        if (auto* box = qobject_cast<NAutoSuggestBox*>(owner)) {
            NAutoSuggestBoxPrivate::disableRemovalHint(box);
            break;
        }
    }
    _pKey = key;
    emit pKeyChanged();
}

NAutoSuggestPopup::NAutoSuggestPopup(QWidget* parent) : QWidget(parent) {
    setObjectName("NAutoSuggestPopup");
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);
    setContentsMargins(8, 8, 8, 8);

    _themeMode = nTheme->themeMode();
    connect(nTheme, &NTheme::themeModeChanged, this, [this](NThemeType::ThemeMode mode) { _themeMode = mode; });
}

NAutoSuggestPopup::~NAutoSuggestPopup() {}

void NAutoSuggestPopup::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);

    painter.setPen(NThemeColor(NFluentColorKey::ControlStrokeColorSecondary, _themeMode));
    painter.setBrush(NThemeColor(NFluentColorKey::SolidBackgroundFillColorTertiary, _themeMode));
    QRect foregroundRect(6, 0, rect().width() - 2 * 6, rect().height() - 6);
    painter.drawRoundedRect(foregroundRect, 8, 8);
    painter.restore();
}

NAutoSuggestBoxPrivate::NAutoSuggestBoxPrivate(QObject* parent) : QObject(parent) { _themeMode = nTheme->themeMode(); }

NAutoSuggestBoxPrivate::~NAutoSuggestBoxPrivate() {
    if (_lineEdit) disconnect(_lineEdit, nullptr, this, nullptr);
    if (_popup) {
        _listView->removeEventFilter(this);
        delete _popup.data();
    }
}

void NAutoSuggestBoxPrivate::setupLineEdit() {
    Q_Q(NAutoSuggestBox);
    if (_lineEdit)
        return;
    _lineEdit = new NLineEdit(q);
    _lineEdit->setFixedHeight(35);
    if (!_placeholderText.isEmpty())
        _lineEdit->setPlaceholderText(_placeholderText);
    else
        _lineEdit->setPlaceholderText(QStringLiteral("查找功能"));
    _lineEdit->setClearButtonEnabled(true);
    _lineEdit->addAction(NRegularIconType::Search16Regular, NLineEdit::TrailingPosition);
    _lineEdit->installEventFilter(this);
    if (auto* mainLayout = qobject_cast<QVBoxLayout*>(q->layout()))
        mainLayout->insertWidget(0, _lineEdit);
    connect(_lineEdit, &NLineEdit::textChanged, this, &NAutoSuggestBoxPrivate::onTextChanged);
    connect(_lineEdit, &NLineEdit::focusIn, this, &NAutoSuggestBoxPrivate::onTextChanged);
    connect(_lineEdit, &NLineEdit::focusOut, this, [this]() { _startCloseAnimation(); });
}

void NAutoSuggestBoxPrivate::setupUI() {
    Q_Q(NAutoSuggestBox);

    QVBoxLayout* mainLayout = new QVBoxLayout(q);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    _popup = new NAutoSuggestPopup(q->window());

    _popupLayout = new QVBoxLayout(_popup);
    _popupLayout->setContentsMargins(0, 0, 0, 0);

    _listView                   = new NBaseListView(_popup);
    NScrollBar* floatVScrollBar = new NScrollBar(_listView->verticalScrollBar(), _listView);
    // _listView->setVerticalScrollBar(floatVScrollBar);
    _popup->resize(292, 300);
    _popupLayout->addWidget(_listView);
    _model    = new NAutoSuggestModel(q);
    _delegate = new NAutoSuggestDelegate(q);
    _listView->setModel(_model);
    _listView->setItemDelegate(_delegate);
    // The delegate paints text and icons itself. All rows share the same 40 px size hint.
    _listView->setUniformItemSizes(true);
    _listView->installEventFilter(this);
    _popup->hide();

    connect(_listView, &NBaseListView::pressed, this, &NAutoSuggestBoxPrivate::onSuggestionSelected);
    setupLineEdit();
}

QString NAutoSuggestBoxPrivate::appendSuggestion(NAutoSuggestion* suggestion) {
    // A synchronous modelReset handler may clear or replace the suggestions.
    const QString key = suggestion->getKey();
    _suggestions.append(suggestion);
    refreshSuggestions(suggestion);
    return key;
}

void NAutoSuggestBoxPrivate::refreshSuggestions(NAutoSuggestion* appended) {
    if (_lineEdit && (_lineEdit->hasFocus() || _listView->hasFocus()))
        updateSuggestions(_lineEdit->text(), appended);
    else {
        _currentIndex = -1;
        _model->clearSuggestions();
    }
}

void NAutoSuggestBoxPrivate::onTextChanged(const QString& text) {
    updateSuggestions(text, nullptr);
}

void NAutoSuggestBoxPrivate::updateSuggestions(const QString& text, NAutoSuggestion* appended) {
    Q_Q(NAutoSuggestBox);
    // 数据改变或新查询替换正在关闭的结果，旧动画不能再清空新结果。
    if (_sizeAnimation)
        _sizeAnimation->stop();
    if (_positionAnimation)
        _positionAnimation->stop();
    _isExpandAnimationFinished = true;
    _isCloseAnimationFinished = true;
    _lastSize = {};
    _currentIndex = -1;
    QPointer<NAutoSuggestBox> self(q);
    if (text.isEmpty()) {
        _model->clearSuggestions();
        if (self && _model->rowCount() == 0)
            _startCloseAnimation();
        return;
    }

    _model->filterSuggestions(_suggestions, text, _filterMode, _pCaseSensitivity, appended);
    if (!self)
        return;
    int rowCount = _model->rowCount();
    if (rowCount > 0) {
        if (rowCount > 4) {
            rowCount = 4;
        }
        if (!_popup->isVisible()) {
            q->raise();
            _popup->show();
            _popup->raise();
            QPoint cyclePoint = _popup->mapFromGlobal(q->mapToGlobal(QPoint(-5, q->height())));
            if (cyclePoint != QPoint(0, 0)) {
                _popup->move(cyclePoint);
            }
            _startSizeAnimation(QSize(q->width() + 10, 0), QSize(q->width() + 10, 40 * rowCount + 16));
            _listView->move(_popup->x(), -(40 * rowCount + 16));
        } else {
            _startSizeAnimation(_popup->size(), QSize(q->width() + 12, 40 * rowCount + 16));
        }
        _startExpandAnimation();
    } else {
        _startCloseAnimation();
    }
}

void NAutoSuggestBoxPrivate::onSuggestionSelected(const QModelIndex& index) {
    Q_Q(NAutoSuggestBox);
    _listView->clearSelection();
    if (!index.isValid()) {
        return;
    }

    NAutoSuggestion* suggestion = _model->getSuggestion(index.row());
    if (!suggestion) {
        return;
    }

    const auto text = suggestion->getText();
    const auto data = suggestion->getData();
    QPointer<NAutoSuggestBox> self(q);
    if (_lineEdit) _lineEdit->setText(text);
    if (!self) return;
    Q_EMIT q->suggestionClicked(text, data);
    if (self) _startCloseAnimation();
}

void NAutoSuggestBoxPrivate::_startSizeAnimation(QSize oldSize, QSize newSize) {
    if (_lastSize.isValid() && _lastSize == newSize) {
        return;
    }
    _popupLayout->removeWidget(_listView);
    QPropertyAnimation* expandAnimation = new QPropertyAnimation(_popup, "size", this);
    _sizeAnimation = expandAnimation;
    connect(expandAnimation, &QPropertyAnimation::valueChanged, this, [=]() { _listView->resize(_popup->size()); });
    connect(expandAnimation, &QPropertyAnimation::finished, this, [=]() { _popupLayout->addWidget(_listView); });
    expandAnimation->setDuration(300);
    expandAnimation->setEasingCurve(QEasingCurve::InOutSine);
    expandAnimation->setStartValue(oldSize);
    expandAnimation->setEndValue(newSize);
    expandAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    _lastSize = newSize;
}

void NAutoSuggestBoxPrivate::_startExpandAnimation() {
    if (!_isExpandAnimationFinished) {
        return;
    }
    _isCloseAnimationFinished           = true;
    _isExpandAnimationFinished          = false;
    QPropertyAnimation* expandAnimation = new QPropertyAnimation(_listView, "pos", this);
    _positionAnimation = expandAnimation;
    connect(expandAnimation, &QPropertyAnimation::finished, this, [=]() {
        _isExpandAnimationFinished = true;
        _listView->clearSelection();
    });
    expandAnimation->setDuration(300);
    expandAnimation->setEasingCurve(QEasingCurve::InOutSine);
    expandAnimation->setStartValue(_listView->pos());
    expandAnimation->setEndValue(QPoint(8, 8));
    expandAnimation->start(QAbstractAnimation::DeleteWhenStopped);
}

void NAutoSuggestBoxPrivate::_startCloseAnimation() {
    if (!_isCloseAnimationFinished) {
        return;
    }
    _isExpandAnimationFinished               = true;
    _isCloseAnimationFinished                = false;
    QPropertyAnimation* baseWidgetsAnimation = new QPropertyAnimation(_popup, "size", this);
    _sizeAnimation = baseWidgetsAnimation;
    baseWidgetsAnimation->setDuration(300);
    baseWidgetsAnimation->setEasingCurve(QEasingCurve::InOutSine);
    baseWidgetsAnimation->setStartValue(_popup->size());
    baseWidgetsAnimation->setEndValue(QSize(_popup->width(), 0));
    baseWidgetsAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    QPropertyAnimation* closeAnimation = new QPropertyAnimation(_listView, "pos", this);
    _positionAnimation = closeAnimation;
    connect(closeAnimation, &QPropertyAnimation::finished, this, [=]() {
        _isCloseAnimationFinished = true;
        QPointer<NAutoSuggestBoxPrivate> self(this);
        _model->clearSuggestions();
        if (self && _positionAnimation == closeAnimation && _popup)
            _popup->hide();
    });
    closeAnimation->setDuration(300);
    closeAnimation->setEasingCurve(QEasingCurve::InOutSine);
    closeAnimation->setStartValue(_listView->pos());
    closeAnimation->setEndValue(QPoint(_listView->pos().x(), -_listView->height()));
    closeAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    _lastSize = baseWidgetsAnimation->endValue().toSize();
}

bool NAutoSuggestBoxPrivate::eventFilter(QObject* watched, QEvent* event) {
    Q_Q(NAutoSuggestBox);

    // A live suggestion moved outside the box can be re-keyed without
    // reaching setKey's parent-chain guard. Deferred deletion is not a move.
    if (watched == _suggestionOwner && event->type() == QEvent::ChildRemoved && !_suggestions.isEmpty() &&
        qobject_cast<NAutoSuggestion*>(static_cast<QChildEvent*>(event)->child()))
        _removalHint = -1;

    if (_lineEdit && watched == _lineEdit && event->type() == QEvent::KeyPress) {
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        if (_popup->isVisible()) {
            if (keyEvent->key() == Qt::Key_Down) {
                selectNextSuggestion();
                return true;
            } else if (keyEvent->key() == Qt::Key_Up) {
                selectPreviousSuggestion();
                return true;
            } else if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
                if (_currentIndex >= 0 && _currentIndex < _model->rowCount()) {
                    applySelectedSuggestion();
                } else {
                    Q_EMIT q->querySubmitted(_lineEdit->text());
                    _startCloseAnimation();
                }
                return true;
            } else if (keyEvent->key() == Qt::Key_Escape) {
                _startCloseAnimation();
                return true;
            }
        } else if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            Q_EMIT q->querySubmitted(_lineEdit->text());
            return true;
        }
    }
    if (watched == _listView && event->type() == QEvent::KeyPress) {
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);

        if (keyEvent->key() == Qt::Key_Down) {
            selectNextSuggestion();
            return true;
        } else if (keyEvent->key() == Qt::Key_Up) {
            selectPreviousSuggestion();
            return true;
        } else if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            applySelectedSuggestion();
            return true;
        } else if (keyEvent->key() == Qt::Key_Escape) {
            _startCloseAnimation();
            return true;
        }
    }

    return QObject::eventFilter(watched, event);
}

void NAutoSuggestBoxPrivate::selectNextSuggestion() {
    int count = _model->rowCount();
    if (count == 0)
        return;
    _currentIndex++;
    if (_currentIndex >= count) {
        _currentIndex = 0;
    }
    QModelIndex index = _model->index(_currentIndex, 0);
    _listView->setCurrentIndex(index);
    _listView->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect);
    _listView->scrollTo(index);

    NAutoSuggestion* suggestion = _model->getSuggestion(_currentIndex);
    if (suggestion) {
        disconnect(_lineEdit, &NLineEdit::textChanged, this, &NAutoSuggestBoxPrivate::onTextChanged);
        _lineEdit->setText(suggestion->getText());
        connect(_lineEdit, &NLineEdit::textChanged, this, &NAutoSuggestBoxPrivate::onTextChanged);
    }

    _listView->viewport()->update();
}

void NAutoSuggestBoxPrivate::selectPreviousSuggestion() {
    int count = _model->rowCount();
    if (count == 0)
        return;

    _currentIndex--;
    if (_currentIndex < 0) {
        _currentIndex = count - 1;
    }

    QModelIndex index = _model->index(_currentIndex, 0);
    _listView->setCurrentIndex(index);
    _listView->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect);
    _listView->scrollTo(index);
    NAutoSuggestion* suggestion = _model->getSuggestion(_currentIndex);
    if (suggestion) {
        disconnect(_lineEdit, &NLineEdit::textChanged, this, &NAutoSuggestBoxPrivate::onTextChanged);
        _lineEdit->setText(suggestion->getText());
        connect(_lineEdit, &NLineEdit::textChanged, this, &NAutoSuggestBoxPrivate::onTextChanged);
    }

    _listView->viewport()->update();
}

void NAutoSuggestBoxPrivate::applySelectedSuggestion() {
    if (_currentIndex >= 0 && _currentIndex < _model->rowCount()) {
        QModelIndex index = _model->index(_currentIndex, 0);
        _listView->selectionModel()->select(index, QItemSelectionModel::ClearAndSelect);
        _listView->viewport()->update();
        onSuggestionSelected(index);
    }
}
