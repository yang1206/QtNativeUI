#ifndef QTNATIVEUI_NWINDOWBAR_P_H
#define QTNATIVEUI_NWINDOWBAR_P_H

#include "QtNativeUI/NWindowBar.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPointer>
#include <array>

class NWindowButton;

class NWindowBarPrivate {
    Q_DECLARE_PUBLIC(NWindowBar)

public:
    NWindowBarPrivate();
    ~NWindowBarPrivate();

    NWindowBar* q_ptr = nullptr;
    QPointer<QWidget> hostWidget;

    QHBoxLayout* mainLayout = nullptr;
    QHBoxLayout* leftLayout = nullptr;
    QHBoxLayout* centerLayout = nullptr;
    QHBoxLayout* rightLayout = nullptr;

    QLabel* titleLabel = nullptr;
    QPointer<QMenuBar> menuBar;
    std::array<QPointer<QAbstractButton>, 7> buttons;
    std::array<QMetaObject::Connection, 7> buttonConnections;

    bool titleVisible = true;
    bool iconVisible = true;
};

#endif // QTNATIVEUI_NWINDOWBAR_P_H
