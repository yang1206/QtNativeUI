#ifndef QTNATIVEUI_NMAINWINDOW_P_H
#define QTNATIVEUI_NMAINWINDOW_P_H

#include "QtNativeUI/NMainWindow.h"
#include <QPointer>
#include <array>

class NFramelessHelper;
class NWindowBar;

class NMainWindowPrivate {
    Q_DECLARE_PUBLIC(NMainWindow)

public:
    NMainWindowPrivate();
    ~NMainWindowPrivate();

    void setupFrameless();
    void setTitleBar(QWidget* widget);
    void setSystemButton(NMainWindow::SystemButtonType type, QAbstractButton* button);
    void bindSystemButton(NMainWindow::SystemButtonType type, QAbstractButton* button, bool connectClick);
    void triggerSystemButton(NMainWindow::SystemButtonType type, bool checked = false);
    void syncMenuBar(QMenuBar* menu);
    void disconnectTitleBar();

    NMainWindow*      q_ptr         = nullptr;
    NFramelessHelper* frameless     = nullptr;
    QPointer<QWidget> titleBar;
    QPointer<QMenuBar> menuBar;
    std::array<QPointer<QAbstractButton>, 6> systemButtons;
    std::array<QMetaObject::Connection, 6> buttonConnections;
    QList<QMetaObject::Connection> titleBarConnections;
};

#endif // QTNATIVEUI_NMAINWINDOW_P_H
