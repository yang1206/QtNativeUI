#ifndef QTNATIVEUI_NDIALOG_P_H
#define QTNATIVEUI_NDIALOG_P_H

#include "QtNativeUI/NDialog.h"

#include <QPointer>
#include <QVBoxLayout>

class NFramelessHelper;
class NWindowBar;

class NDialogPrivate {
    Q_DECLARE_PUBLIC(NDialog)

public:
    NDialogPrivate();
    ~NDialogPrivate();

    void setupFrameless();
    void setupDefaultWindowBar();
    void setupLayout();
    void registerSystemButtons();

    NDialog*                q_ptr         = nullptr;
    NFramelessHelper*       frameless     = nullptr;
    QPointer<NWindowBar>    windowBar;
    QPointer<QWidget>       titleBar;
    QPointer<QWidget>       contentWidget;
    QMetaObject::Connection titleBarDestroyed;
    bool                    showWindowBar = true;
    QVBoxLayout*            mainLayout    = nullptr;
};

#endif // QTNATIVEUI_NDIALOG_P_H
