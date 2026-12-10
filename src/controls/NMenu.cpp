#include "QtNativeUI/NMenu.h"

#include <QActionGroup>
#include <QApplication>
#include <QContextMenuEvent>
#include <QPropertyAnimation>
#include <QScreen>
#include <QShowEvent>
#include <QStyle>

#include "../private/nmenu_p.h"
#include "QtNativeUI/NIcon.h"
#include "QtNativeUI/NTheme.h"

Q_PROPERTY_CREATE_Q_CPP(NMenu, int, BorderRadius)
Q_PROPERTY_CREATE_Q_CPP(NMenu, QColor, LightBackgroundColor)
Q_PROPERTY_CREATE_Q_CPP(NMenu, QColor, DarkBackgroundColor)
Q_PROPERTY_CREATE_Q_CPP(NMenu, QColor, LightBorderColor)
Q_PROPERTY_CREATE_Q_CPP(NMenu, QColor, DarkBorderColor)
Q_PROPERTY_CREATE_Q_CPP(NMenu, QColor, LightSeparatorColor)
Q_PROPERTY_CREATE_Q_CPP(NMenu, QColor, DarkSeparatorColor)
NMenu::NMenu(QWidget* parent) : QMenu(parent), d_ptr(new NMenuPrivate()) { init(); }

NMenu::NMenu(const QString& title, QWidget* parent) : NMenu(parent) { setTitle(title); }

NMenu::~NMenu() {}

void NMenu::setDropDownAnimation(bool enabled) {
    Q_D(NMenu);
    d->_enableDropDownAnimation = enabled;
    if (!enabled && d->_openAnimation) {
        d->_openAnimation->stop();
        setWindowOpacity(1.0);
    }
}

bool NMenu::dropDownAnimation() const {
    Q_D(const NMenu);
    return d->_enableDropDownAnimation;
}

void NMenu::popupAt(QWidget* anchor) {
    if (!anchor)
        return;

    const QRect anchorRect(anchor->mapToGlobal(QPoint()), anchor->size());
    const QSize menuSize = sizeHint().expandedTo(minimumSize());
    int x = anchor->isRightToLeft() ? anchorRect.right() + 1 - menuSize.width() : anchorRect.left();
    int y = anchorRect.bottom() + 1;
    const QScreen* screen = QGuiApplication::screenAt(anchorRect.center());
    if (!screen)
        screen = anchor->screen();
    if (screen) {
        const QRect bounds = screen->availableGeometry();
        x = qBound(bounds.left(), x, qMax(bounds.left(), bounds.right() + 1 - menuSize.width()));
        const int above = anchorRect.top() - menuSize.height();
        if (y + menuSize.height() > bounds.bottom() + 1 && above >= bounds.top())
            y = above;
    }
    popup(QPoint(x, y));
}

void NMenu::popupContextMenu(QContextMenuEvent* event) {
    if (!event)
        return;
    const QPoint position = event->globalPos();
    event->accept();
    popup(position);
}

void NMenu::init() {
    Q_D(NMenu);
    d->q_ptr = this;

    d->_themeMode = nTheme->themeMode();
    d->_isDark    = nTheme->isDarkMode();

    d->_pBorderRadius         = NDesignToken(NDesignTokenKey::CornerRadiusMedium).toInt();
    d->_pLightBackgroundColor = NThemeColor(NFluentColorKey::SolidBackgroundFillColorTertiary, NThemeType::Light);
    d->_pDarkBackgroundColor  = NThemeColor(NFluentColorKey::SolidBackgroundFillColorTertiary, NThemeType::Dark);
    d->_pLightBorderColor     = NThemeColor(NFluentColorKey::ControlStrokeColorSecondary, NThemeType::Light);
    d->_pDarkBorderColor      = NThemeColor(NFluentColorKey::ControlStrokeColorSecondary, NThemeType::Dark);
    d->_pLightSeparatorColor  = NThemeColor(NFluentColorKey::DividerStrokeColorDefault, NThemeType::Light);
    d->_pDarkSeparatorColor   = NThemeColor(NFluentColorKey::DividerStrokeColorDefault, NThemeType::Dark);

    d->_menuStyle = new NMenuPrivate::Style(d);
    d->_menuStyle->setParent(this);

    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    setObjectName("NMenu");
    setStyle(d->_menuStyle);

#ifdef Q_OS_MAC
    QMenu::setNoReplayFor(this);
    menuAction()->setIconVisibleInMenu(true);
    menuAction()->setShortcutVisibleInContextMenu(true);

#endif
    connect(nTheme, &NTheme::themeModeChanged, this, [this](NThemeType::ThemeMode themeMode) {
        Q_D(NMenu);
        d->_themeMode = themeMode;
        d->_isDark    = nTheme->isDarkMode();
        update();
    });
}

QAction* NMenu::addItem(const QString& text) { return createAction(text); }

QAction* NMenu::addItem(const QString& text, NRegularIconType::Icon icon) {
    return createAction(text, nIcon->fromRegular(icon));
}

QAction* NMenu::addItem(const QString& text, NFilledIconType::Icon icon) {
    return createAction(text, nIcon->fromFilled(icon));
}

QAction* NMenu::addItem(const QString& text, const QKeySequence& shortcut) {
    QAction* action = createAction(text);
    action->setShortcut(shortcut);
    return action;
}

QAction* NMenu::addItem(const QString& text, NRegularIconType::Icon icon, const QKeySequence& shortcut) {
    QAction* action = createAction(text, nIcon->fromRegular(icon));
    action->setShortcut(shortcut);
    return action;
}

QAction* NMenu::addItem(const QString& text, NFilledIconType::Icon icon, const QKeySequence& shortcut) {
    QAction* action = createAction(text, nIcon->fromFilled(icon));
    action->setShortcut(shortcut);
    return action;
}

NMenu* NMenu::addSubMenu(const QString& text) {
    NMenu* subMenu = new NMenu(text, this);
    QMenu::addMenu(subMenu);
    return subMenu;
}

QAction* NMenu::addCheckableItem(const QString& text, bool checked) {
    QAction* action = createAction(text);
    action->setCheckable(true);
    action->setChecked(checked);
    return action;
}

QAction* NMenu::addCheckableItem(const QString& text, NRegularIconType::Icon icon, bool checked) {
    QAction* action = createAction(text, nIcon->fromRegular(icon));
    action->setCheckable(true);
    action->setChecked(checked);
    return action;
}

QAction* NMenu::addCheckableItem(const QString& text, NFilledIconType::Icon icon, bool checked) {
    QAction* action = createAction(text, nIcon->fromFilled(icon));
    action->setCheckable(true);
    action->setChecked(checked);
    return action;
}

QAction* NMenu::addRadioItem(const QString& text, QActionGroup& group, bool checked) {
    group.setExclusionPolicy(QActionGroup::ExclusionPolicy::Exclusive);
    QAction* action = addCheckableItem(text);
    group.addAction(action);
    action->setChecked(checked);
    return action;
}

void NMenu::setItemEnabled(QAction* action, bool enabled) {
    if (action) {
        action->setEnabled(enabled);
    }
}

void NMenu::setItemVisible(QAction* action, bool visible) {
    if (action) {
        action->setVisible(visible);
    }
}

void NMenu::setItemToolTip(QAction* action, const QString& toolTip) {
    if (action) {
        action->setToolTip(toolTip);
        if (!toolTip.isEmpty())
            setToolTipsVisible(true);
    }
}

NMenu* NMenu::addSubMenu(const QString& text, NRegularIconType::Icon icon) {
    NMenu* subMenu = addSubMenu(text);
    subMenu->setIcon(nIcon->fromRegular(icon));
    return subMenu;
}

NMenu* NMenu::addSubMenu(const QString& text, NFilledIconType::Icon icon) {
    NMenu* subMenu = addSubMenu(text);
    subMenu->setIcon(nIcon->fromFilled(icon));
    return subMenu;
}

void NMenu::addSeparator() { QMenu::addSeparator(); }

QAction* NMenu::createAction(const QString& text, const QIcon& icon) {
    QAction* action = new QAction(text, this);
#ifdef Q_OS_MAC
    action->setIconVisibleInMenu(true);
#endif
    action->setShortcutVisibleInContextMenu(true);
    if (!icon.isNull())
        action->setIcon(icon);
    addAction(action);
    return action;
}

void NMenu::paintEvent(QPaintEvent* event) { QMenu::paintEvent(event); }

void NMenu::showEvent(QShowEvent* event) {
    Q_D(NMenu);
    const int duration = style()->styleHint(QStyle::SH_Widget_Animation_Duration, nullptr, this);
    if (!event->spontaneous() && d->_enableDropDownAnimation && duration > 0
        && !QApplication::isEffectEnabled(Qt::UI_AnimateMenu)) {
        if (!d->_openAnimation) {
            d->_openAnimation = new QPropertyAnimation(this, "windowOpacity", this);
            d->_openAnimation->setStartValue(0.0);
            d->_openAnimation->setEndValue(1.0);
            d->_openAnimation->setEasingCurve(QEasingCurve::OutCubic);
        }
        d->_openAnimation->setDuration(qMin(duration, 150));
        d->_openAnimation->start();
    }
    QMenu::showEvent(event);
}

bool NMenu::event(QEvent* event) {
    Q_D(NMenu);
    if (event->type() == QEvent::Hide && d->_openAnimation) {
        d->_openAnimation->stop();
        setWindowOpacity(1.0);
    }
    return QMenu::event(event);
}
