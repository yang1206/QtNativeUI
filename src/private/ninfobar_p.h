#ifndef QTNATIVEUI_NINFOBAR_P_H
#define QTNATIVEUI_NINFOBAR_P_H

#include <QMap>
#include <QObject>
#include <QPixmap>
#include <QPointer>
#include "QtNativeUI/NEnums.h"
#include "QtNativeUI/NInfoBar.h"
#include "QtNativeUI/NPushButton.h"

class QBoxLayout;
class QPainter;
class QVariantAnimation;

class NInfoBarManager : public QObject {
    Q_OBJECT

  public:
    static NInfoBarManager* forHost(QWidget* host);
    void                    add(NInfoBar* bar);
    void                    remove(NInfoBar* bar);

  protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    explicit NInfoBarManager(QWidget* host);
    void layout(NInfoBarType::PositionPolicy position, bool animate);

    QMap<NInfoBarType::PositionPolicy, QList<NInfoBar*>> _stacks;
};

class NInfoBarPrivate : public QObject {
    Q_OBJECT
    Q_D_CREATE(NInfoBar)

  public:
    explicit NInfoBarPrivate() = default;

  private:
    friend class NInfoBarManager;

    void setup(NInfoBarType::InfoMode severity, const QString& title, const QString& message, bool showCloseButton);
    void showNotification(int duration);
    void requestDismiss();
    void setAnchor(const QPoint& anchor, bool animate);
    void animateOffset(const QPoint& startOffset, int duration);
    void updateNotificationSize(int availableWidth);

    void calculateTextLayout();
    void paint(QPainter* painter);
    void drawFace(QPainter* painter);
    void drawText(QPainter* painter);
    void invalidateFace();

    NThemeType::ThemeMode        _themeMode;
    NInfoBarType::PositionPolicy _position{NInfoBarType::Top};
    NInfoBarType::InfoMode       _severity;
    QString                      _title;
    QString                      _message;
    QBoxLayout*                  _widgetsLayout{nullptr};
    NPushButton*                 _closeButton{nullptr};
    static constexpr int         _shadowBorderWidth = 6;
    static constexpr int         _borderRadius      = 6;
    static constexpr int         _leftPadding       = 20;
    static constexpr int         _textLeft          = 50;
    static constexpr int         _textSpacing       = 15;
    static constexpr int         _iconSize          = 14;
    static constexpr int         _minHeight         = 60;

    QFont   _titleFont;
    QFont   _messageFont;
    QString _displayTitle;
    int     _titleWidth{0};
    int     _titleHeight{0};
    int     _textWidth{0};
    int     _preferredWidth{300};
    bool    _isLongMessage{false};
    bool    _isFloatingNotification{false};
    bool    _closing{false};
    bool    _hasAnchor{false};

    QPointer<NInfoBarManager> _manager;
    QPoint                    _anchor;
    QVariantAnimation*        _motion{nullptr};

    QPixmap _face;
    QPixmap _closingFrame;
    qreal   _opacity{1};
};

#endif // QTNATIVEUI_NINFOBAR_P_H
