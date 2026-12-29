//
// Created by Yang1206 on 2025/4/1.
//

#include "nradiobutton_p.h"
#include "QtNativeUI/NRadioButton.h"
#include "QtNativeUI/NTheme.h"

NRadioButtonPrivate::NRadioButtonPrivate(QObject* parent) : QObject(parent) {
    _innerCircleAnimation = new QPropertyAnimation(this, "innerCircleScale", this);
    _innerCircleAnimation->setEasingCurve(QEasingCurve::OutQuad);
    _innerCircleAnimation->setDuration(nTheme->getToken(NDesignTokenKey::AnimationNormal).toInt());
}

NRadioButtonPrivate::~NRadioButtonPrivate() {}

void NRadioButtonPrivate::startInnerCircleAnimation(qreal startScale, qreal endScale) {
    _innerCircleAnimation->stop();
    _innerCircleAnimation->setStartValue(startScale);
    _innerCircleAnimation->setEndValue(endScale);

    QObject::disconnect(_innerCircleAnimation, nullptr, q_ptr, nullptr);

    QObject::connect(_innerCircleAnimation, &QPropertyAnimation::valueChanged, q_ptr, [this](const QVariant& value) {
        qreal newScale = value.toReal();
        if (qAbs(_innerCircleScale - newScale) > 0.01) {
            _innerCircleScale = newScale;
            q_ptr->update();
        }
    });

    QObject::connect(_innerCircleAnimation, &QPropertyAnimation::finished, q_ptr, [this]() {
        QObject::disconnect(_innerCircleAnimation, nullptr, q_ptr, nullptr);
        q_ptr->update();
    });

    _innerCircleAnimation->start();
}
