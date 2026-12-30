#include "ntoggleswitch_p.h"
#include "QtNativeUI/NToggleSwitch.h"

NToggleSwitchPrivate::NToggleSwitchPrivate(QObject* parent) : QObject(parent) {
    _thumbPosAnimation = new QPropertyAnimation(this, "thumbCenterX");
    _thumbPosAnimation->setEasingCurve(QEasingCurve::OutQuad);
    _thumbPosAnimation->setDuration(150);

    _thumbRadiusAnimation = new QPropertyAnimation(this, "thumbRadius");
    _thumbRadiusAnimation->setEasingCurve(QEasingCurve::OutQuad);
    _thumbRadiusAnimation->setDuration(150);

    _thumbStretchAnimation = new QPropertyAnimation(this, "thumbStretchFactor");
    _thumbStretchAnimation->setEasingCurve(QEasingCurve::OutQuad);
    _thumbStretchAnimation->setDuration(150);
}

NToggleSwitchPrivate::~NToggleSwitchPrivate() {
    delete _thumbPosAnimation;
    delete _thumbRadiusAnimation;
    delete _thumbStretchAnimation;
}

void NToggleSwitchPrivate::startThumbPosAnimation(qreal startX, qreal endX, bool isChecked) {
    _thumbPosAnimation->stop();
    _thumbPosAnimation->setStartValue(startX);
    _thumbPosAnimation->setEndValue(endX);

    // stop() does not emit finished(). Keep the first completion target across restarts,
    // just as the first handler previously disconnected all later handlers.
    if (!_thumbPosConnected) {
        _thumbPosConnected = true;
        QObject::connect(_thumbPosAnimation, &QPropertyAnimation::valueChanged, q_ptr, [this](const QVariant& value) {
            _thumbCenterX = value.toReal();
            q_ptr->update();
        });

        QObject::connect(_thumbPosAnimation, &QPropertyAnimation::finished, q_ptr, [this, isChecked]() {
            if (q_ptr->isChecked() != isChecked) {
                q_ptr->setChecked(isChecked);
            }
            // setChecked() can synchronously start another animation.
            QObject::disconnect(_thumbPosAnimation, nullptr, q_ptr, nullptr);
            _thumbPosConnected = false;
        });
    }

    _thumbPosAnimation->start();
}

void NToggleSwitchPrivate::startThumbRadiusAnimation(qreal startRadius, qreal endRadius) {
    _thumbRadiusAnimation->stop();
    _thumbRadiusAnimation->setStartValue(startRadius);
    _thumbRadiusAnimation->setEndValue(endRadius);

    if (!_thumbRadiusConnected) {
        _thumbRadiusConnected = true;
        QObject::connect(_thumbRadiusAnimation, &QPropertyAnimation::valueChanged, q_ptr, [this](const QVariant& value) {
            _thumbRadius = value.toReal();
            q_ptr->update();
        });

        QObject::connect(_thumbRadiusAnimation, &QPropertyAnimation::finished, q_ptr, [this]() {
            QObject::disconnect(_thumbRadiusAnimation, nullptr, q_ptr, nullptr);
            _thumbRadiusConnected = false;
        });
    }

    _thumbRadiusAnimation->start();
}

void NToggleSwitchPrivate::adjustThumbCenterX() {
    qreal stretchOffset = 0;

    if (_isPressed && _thumbStretchFactor > 1.0) {
        stretchOffset = _thumbRadius * (_thumbStretchFactor - 1.0);
    }

    qreal minX = _trackHeight / 2.0;
    qreal maxX = _trackWidth - _trackHeight / 2.0;

    if (q_ptr->isChecked()) {
        minX += stretchOffset;
    } else {
        maxX -= stretchOffset;
    }

    _thumbCenterX = qBound(minX, _thumbCenterX, maxX);
}

void NToggleSwitchPrivate::startThumbStretchAnimation(bool pressed) {
    _thumbStretchAnimation->stop();
    _thumbStretchAnimation->setStartValue(_thumbStretchFactor);

    qreal targetFactor = pressed ? 1.8 : 1.0;

    _thumbStretchAnimation->setEndValue(targetFactor);

    if (!_thumbStretchConnected) {
        _thumbStretchConnected = true;
        QObject::connect(_thumbStretchAnimation, &QPropertyAnimation::valueChanged, q_ptr, [this](const QVariant& value) {
            _thumbStretchFactor = value.toReal();
            q_ptr->update();
        });

        QObject::connect(_thumbStretchAnimation, &QPropertyAnimation::finished, q_ptr, [this]() {
            QObject::disconnect(_thumbStretchAnimation, nullptr, q_ptr, nullptr);
            _thumbStretchConnected = false;
        });
    }

    _thumbStretchAnimation->start();
}
