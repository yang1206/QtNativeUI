#include "nprogressring_p.h"

#include <QEvent>

#include "QtNativeUI/NProgressRing.h"
#include "QtNativeUI/NTheme.h"

NProgressRingPrivate::NProgressRingPrivate(QObject* parent) : QObject(parent) {
    _progressAnimation = new QPropertyAnimation(this, "progressPosition");
    _progressAnimation->setEasingCurve(QEasingCurve::OutQuad);
    _progressAnimation->setDuration(200);

    _indeterminateAnimation = new QVariantAnimation(this);
    _indeterminateAnimation->setDuration(2000);
    _indeterminateAnimation->setStartValue(0.0);
    _indeterminateAnimation->setEndValue(2.0);
    _indeterminateAnimation->setLoopCount(-1);
    connect(_indeterminateAnimation, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        const qreal phase = value.toReal();
        const bool first = phase < 1;
        const qreal part = first ? phase : phase - 1;
        const qreal span = QEasingCurve(QEasingCurve::InOutQuad).valueForProgress(part) * 180;
        _startAngle = first ? part * 450 : 450 + part * 630;
        _spanAngle = first ? span : 180 - span;
        if (q_ptr)
            q_ptr->update();
    });
}

NProgressRingPrivate::~NProgressRingPrivate() { delete _progressAnimation; }

QColor NProgressRingPrivate::getTrackColor() const {
    QColor color;
    if (!q_ptr->isEnabled()) {
        color = _isDark ? _pDarkDisabledTrackColor : _pLightDisabledTrackColor;
    } else {
        color = _isDark ? _pDarkTrackColor : _pLightTrackColor;
    }

    return color;
}

QColor NProgressRingPrivate::getProgressColor() const {
    if (!q_ptr->isEnabled()) {
        return _isDark ? _pDarkDisabledProgressColor : _pLightDisabledProgressColor;
    }
    return _isDark ? _pDarkProgressColor : _pLightProgressColor;
}

QColor NProgressRingPrivate::getTextColor() const {
    if (!q_ptr->isEnabled()) {
        return NThemeColor(NFluentColorKey::TextFillColorDisabled, _themeMode);
    }
    return _isDark ? _pDarkTextColor : _pLightTextColor;
}

int NProgressRingPrivate::calculateAngle() const {
    return qRound(360 * _progressPosition);
}

void NProgressRingPrivate::setProgressPosition(qreal position) {
    _progressPosition = qBound(0.0, position, 1.0);
    if (q_ptr)
        q_ptr->update();
}

void NProgressRingPrivate::startProgressAnimation(qreal endValue) {
    if (!_pAnimationEnabled || !q_ptr)
        return;

    _progressAnimation->stop();
    _progressAnimation->setDuration(_pAnimationDuration);
    _progressAnimation->setStartValue(_progressPosition);
    _progressAnimation->setEndValue(endValue);
    _progressAnimation->start();
}

bool NProgressRingPrivate::eventFilter(QObject* watched, QEvent* event) {
    // A spontaneous hide (e.g. minimizing a window) can leave isVisible() true.
    if (event->type() == QEvent::Show || event->type() == QEvent::Hide) {
        _shown = event->type() == QEvent::Show;
        syncIndeterminateAnimation();
    }
    return QObject::eventFilter(watched, event);
}

void NProgressRingPrivate::syncIndeterminateAnimation() {
    const auto state = _indeterminateAnimation->state();
    if (_isError) {
        _indeterminateAnimation->stop();
    } else if (_maximum > _minimum || !_shown || !_pAnimationEnabled || _isPaused) {
        // A temporary range change must not restart the arc at zero on return.
        if (state == QAbstractAnimation::Running)
            _indeterminateAnimation->pause();
    } else if (state == QAbstractAnimation::Paused) {
        _indeterminateAnimation->resume();
    } else if (state == QAbstractAnimation::Stopped) {
        _indeterminateAnimation->start();
    }
}

void NProgressRingPrivate::updateAnimations() {
    if (!q_ptr)
        return;

    syncIndeterminateAnimation();
    if (_maximum > _minimum) {
        qreal endValue = static_cast<qreal>(_value - _minimum) / static_cast<qreal>(_maximum - _minimum);
        startProgressAnimation(endValue);
    }
}

QColor NProgressRingPrivate::getBarColorForState() const {
    if (_isError) {
        return _isDark ? _pDarkErrorColor : _pLightErrorColor;
    }

    if (_isPaused) {
        return _isDark ? _pDarkPausedColor : _pLightPausedColor;
    }

    return getProgressColor();
}

void NProgressRingPrivate::setPaused(bool paused) {
    if (_isPaused == paused)
        return;

    _isPaused = paused;
    syncIndeterminateAnimation();
    if (paused && _progressAnimation->state() == QPropertyAnimation::Running)
        _progressAnimation->pause();
    else if (!paused && !_isError && _progressAnimation->state() == QPropertyAnimation::Paused)
        _progressAnimation->resume();

    if (q_ptr)
        q_ptr->update();
}

void NProgressRingPrivate::setError(bool error) {
    if (_isError == error)
        return;

    _isError = error;

    if (error) {
        _progressAnimation->stop();
        syncIndeterminateAnimation();
    } else {
        if (!_isPaused && q_ptr) {
            updateAnimations();
        }
    }

    if (q_ptr)
        q_ptr->update();
}
