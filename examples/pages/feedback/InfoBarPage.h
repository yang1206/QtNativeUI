#ifndef INFOBARPAGE_H
#define INFOBARPAGE_H

#include <QPointer>
#include "../BasePage.h"

class NInfoBar;

class InfoBarPage : public BasePage {
    Q_OBJECT

  public:
    explicit InfoBarPage(QWidget* parent = nullptr);

  private:
    QPointer<NInfoBar> _persistentInfoBar;
};

#endif // INFOBARPAGE_H
