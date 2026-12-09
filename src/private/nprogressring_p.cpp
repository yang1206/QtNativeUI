#include "nprogressring_p.h"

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

void NProgressRingPrivate::startIndeterminateAnimations() {
    if (!_pAnimationEnabled || !q_ptr || _indeterminateAnimation->state() == QAbstractAnimation::Running)
        return;
    _startAngle = 0.0;
    _spanAngle  = 0.0;

    _indeterminateAnimation->start();

    _isAnimationRunning = true;
}

void NProgressRingPrivate::stopIndeterminateAnimation() {
    _indeterminateAnimation->stop();
    _startAngle         = 0.0;
    _spanAngle          = 0.0;
    _isAnimationRunning = false;
}

void NProgressRingPrivate::updateAnimations() {
    if (!q_ptr)
        return;

    if (_minimum == _maximum) {
        stopIndeterminateAnimation();
        startIndeterminateAnimations();
    } else {
        stopIndeterminateAnimation();

        if (_maximum > _minimum) {
            qreal endValue = static_cast<qreal>(_value - _minimum) / static_cast<qreal>(_maximum - _minimum);
            startProgressAnimation(endValue);
        }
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

    if (paused) {
        if (_progressAnimation->state() == QPropertyAnimation::Running)
            _progressAnimation->pause();

        if (_indeterminateAnimation->state() == QAbstractAnimation::Running)
            _indeterminateAnimation->pause();
    } else {
        if (!_isError) {
            if (_progressAnimation->state() == QPropertyAnimation::Paused)
                _progressAnimation->resume();

            if (q_ptr && _minimum == _maximum && _indeterminateAnimation->state() == QAbstractAnimation::Paused)
                _indeterminateAnimation->resume();
        }
    }

    if (q_ptr)
        q_ptr->update();
}

void NProgressRingPrivate::setError(bool error) {
    if (_isError == error)
        return;

    _isError = error;

    if (error) {
        _progressAnimation->stop();
        _indeterminateAnimation->stop();
    } else {
        if (!_isPaused && q_ptr) {
            updateAnimations();
        }
    }

    if (q_ptr)
        q_ptr->update();
}
