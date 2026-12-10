#include "nprogressbar_p.h"
#include <QParallelAnimationGroup>
#include <QSequentialAnimationGroup>
#include "QtNativeUI/NProgressBar.h"
#include "QtNativeUI/NTheme.h"

NProgressBarPrivate::NProgressBarPrivate(QObject* parent) : QObject(parent) {
    _progressAnimation = new QPropertyAnimation(this, "progressPosition");
    _progressAnimation->setEasingCurve(QEasingCurve::OutQuad);
    _progressAnimation->setDuration(200);

    auto* shortAnimation = new QPropertyAnimation(this, "shortPos");
    shortAnimation->setDuration(833);
    shortAnimation->setStartValue(0.0);
    shortAnimation->setEndValue(1.45);

    auto* longAnimation = new QPropertyAnimation(this, "longPos");
    longAnimation->setDuration(1167);
    longAnimation->setStartValue(0.0);
    longAnimation->setEndValue(1.75);
    longAnimation->setEasingCurve(QEasingCurve::OutQuad);

    auto* longGroup = new QSequentialAnimationGroup;
    longGroup->addPause(785);
    longGroup->addAnimation(longAnimation);

    _indeterminateAnimationGroup = new QParallelAnimationGroup(this);
    _indeterminateAnimationGroup->addAnimation(shortAnimation);
    _indeterminateAnimationGroup->addAnimation(longGroup);
    _indeterminateAnimationGroup->setLoopCount(-1);
}

NProgressBarPrivate::~NProgressBarPrivate() {
    delete _progressAnimation;
    delete _indeterminateAnimationGroup;
}

QColor NProgressBarPrivate::getTrackColor() const {
    QColor color;
    if (!q_ptr->isEnabled()) {
        color = _isDark ? _pDarkDisabledTrackColor : _pLightDisabledTrackColor;
    } else {
        color = _isDark ? _pDarkTrackColor : _pLightTrackColor;
    }

    color.setAlpha(155);
    return color;
}

QColor NProgressBarPrivate::getProgressColor() const {
    if (!q_ptr->isEnabled()) {
        return _isDark ? _pDarkDisabledProgressColor : _pLightDisabledProgressColor;
    }
    return _isDark ? _pDarkProgressColor : _pLightProgressColor;
}

QColor NProgressBarPrivate::getTextColor() const {
    if (!q_ptr->isEnabled()) {
        return NThemeColor(NFluentColorKey::TextFillColorDisabled, _themeMode);
    }
    return _isDark ? _pDarkTextColor : _pLightTextColor;
}

QRect NProgressBarPrivate::getTrackRect() const {
    QRect rect = q_ptr->rect();

    if (q_ptr->orientation() == Qt::Horizontal) {
        int y = rect.y() + (rect.height() - _pProgressThickness) / 2;
        return QRect(rect.x(), y, rect.width(), _pProgressThickness);
    } else {
        int x = rect.x() + (rect.width() - _pProgressThickness) / 2;
        return QRect(x, rect.y(), _pProgressThickness, rect.height());
    }
}

QRect NProgressBarPrivate::getProgressRect() const {
    QRect trackRect = getTrackRect();

    if (q_ptr->orientation() == Qt::Horizontal) {
        int width = calculateProgressWidth();

        int yOffset = (q_ptr->height() - _pProgressThickness) / 2;
        return QRect(trackRect.x(), yOffset, width, _pProgressThickness);
    } else {
        int height  = calculateProgressHeight();
        int y       = trackRect.bottom() - height;
        int xOffset = (q_ptr->width() - _pProgressThickness) / 2;
        return QRect(xOffset, y, _pProgressThickness, height);
    }
}

int NProgressBarPrivate::calculateProgressWidth() const { return qRound(getTrackRect().width() * _progressPosition); }

int NProgressBarPrivate::calculateProgressHeight() const { return qRound(getTrackRect().height() * _progressPosition); }

void NProgressBarPrivate::setProgressPosition(qreal position) {
    position = qBound(0.0, position, 1.0);
    if (_progressPosition == position)
        return;
    _progressPosition = position;
    if (q_ptr)
        q_ptr->update();
}

void NProgressBarPrivate::startProgressAnimation(qreal endValue) {
    if (_progressAnimation->state() == QAbstractAnimation::Running &&
        _progressAnimation->endValue().toReal() == endValue)
        return;

    stopProgressAnimation();
    if (_progressPosition == endValue)
        return;

    _progressAnimation->setDuration(_pAnimationDuration);
    _progressAnimation->setStartValue(_progressPosition);
    _progressAnimation->setEndValue(endValue);
    _progressAnimation->start();
}

bool NProgressBarPrivate::progressStateChanged() const {
    return _minimum != q_ptr->minimum() || _maximum != q_ptr->maximum() || _value != q_ptr->value();
}

void NProgressBarPrivate::stopProgressAnimation() { _progressAnimation->stop(); }

void NProgressBarPrivate::updateAnimations() {
    _minimum           = q_ptr->minimum();
    _maximum           = q_ptr->maximum();
    _value             = q_ptr->value();
    const bool animate = _pAnimationEnabled && q_ptr->isVisible();

    if (q_ptr->isIndeterminate()) {
        stopProgressAnimation();
        const auto state = _indeterminateAnimationGroup->state();
        if (!animate) {
            _indeterminateAnimationGroup->stop();
            setShortPos(0.7);
            setLongPos(0.0);
        } else if (_isError || _isPaused) {
            if (state == QAbstractAnimation::Running)
                _indeterminateAnimationGroup->pause();
        } else if (state == QAbstractAnimation::Paused) {
            _indeterminateAnimationGroup->resume();
        } else if (state == QAbstractAnimation::Stopped) {
            _indeterminateAnimationGroup->start();
        }
        return;
    }

    _indeterminateAnimationGroup->stop();
    const qint64 completed = qint64(_value) - _minimum;
    const qint64 steps     = qint64(_maximum) - _minimum;
    const qreal  target    = completed < 0 ? 0.0 : steps == 0 ? 1.0 : qreal(completed) / steps;
    if (!animate) {
        stopProgressAnimation();
        setProgressPosition(target);
    } else if (_isError || _isPaused) {
        stopProgressAnimation();
    } else {
        startProgressAnimation(target);
    }
}

void NProgressBarPrivate::setPaused(bool paused) {
    if (_isPaused == paused)
        return;

    _isPaused = paused;

    updateAnimations();
    q_ptr->update();
}

void NProgressBarPrivate::setError(bool error) {
    if (_isError == error)
        return;

    _isError = error;

    updateAnimations();
    q_ptr->update();
}

QColor NProgressBarPrivate::getBarColorForState() const {
    if (_isError) {
        return _isDark ? _pDarkErrorColor : _pLightErrorColor;
    }

    if (_isPaused) {
        return _isDark ? _pDarkPausedColor : _pLightPausedColor;
    }

    return getProgressColor();
}

void NProgressBarPrivate::setShortPos(qreal pos) {
    if (_shortPos == pos)
        return;
    _shortPos = pos;
    if (q_ptr)
        q_ptr->update();
}

void NProgressBarPrivate::setLongPos(qreal pos) {
    if (_longPos == pos)
        return;
    _longPos = pos;
    if (q_ptr)
        q_ptr->update();
}
