#include "QtNativeUI/NWindowBar.h"
#include <QEvent>
#include <QSignalBlocker>
#include <QWidgetItem>
#include "../private/nwindowbar_p.h"
#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NWindowButton.h"

namespace {
class TitleBarMenuItem final : public QWidgetItem {
  public:
    explicit TitleBarMenuItem(QMenuBar* menu) : QWidgetItem(menu) {}

    QSize sizeHint() const override {
        QSize hint = QWidgetItem::sizeHint();
        auto* menu = static_cast<QMenuBar*>(widget());
        if (isEmpty() || !menu->isRightToLeft() || menu->isNativeMenuBar())
            return hint;
        QRect actions;
        for (auto* action : menu->actions())
            actions |= menu->actionGeometry(action);
        if (actions.isValid()) {
            // RTL action rectangles are mirrored within the menu's current width.
            const int leadingMargin = menu->width() - actions.right() - 1;
            hint.rwidth() += leadingMargin - actions.left();
        }
        return hint.boundedTo(menu->maximumSize()).expandedTo(menu->minimumSize());
    }

    QSize minimumSize() const override {
        return QWidgetItem::minimumSize().boundedTo(sizeHint());
    }
};

class TitleBarLeftLayout final : public QHBoxLayout {
  public:
    void insertMenuBar(QMenuBar* menu) {
        addChildWidget(menu);
        auto* item = new TitleBarMenuItem(menu);
        item->setAlignment(Qt::AlignLeading);
        insertItem(count() - 1, item);
    }
};
}

NWindowBarPrivate::NWindowBarPrivate()  = default;
NWindowBarPrivate::~NWindowBarPrivate() = default;

NWindowBar::NWindowBar(QWidget* parent) : QFrame(parent), d_ptr(new NWindowBarPrivate()) {
    d_ptr->q_ptr = this;
    setupUI();
}

NWindowBar::~NWindowBar() {
    Q_D(NWindowBar);
    if (d->hostWidget)
        d->hostWidget->removeEventFilter(this);
    for (const auto& connection : d->buttonConnections)
        disconnect(connection);
}

void NWindowBar::setupUI() {
    Q_D(NWindowBar);

    setFixedHeight(32);
    setObjectName(QStringLiteral("NWindowBar"));

    d->mainLayout = new QHBoxLayout(this);
    d->mainLayout->setContentsMargins(0, 0, 0, 0);
    d->mainLayout->setSpacing(0);

    d->leftLayout = new TitleBarLeftLayout();
    d->leftLayout->setContentsMargins(8, 0, 0, 0);
    d->leftLayout->setSpacing(8);

    d->centerLayout = new QHBoxLayout();
    d->centerLayout->setContentsMargins(0, 0, 0, 0);
    d->centerLayout->setSpacing(0);

    d->rightLayout = new QHBoxLayout();
    d->rightLayout->setContentsMargins(0, 0, 0, 0);
    d->rightLayout->setSpacing(0);

    // Setters may show widgets, so their layouts must already belong to this bar.
    d->mainLayout->addLayout(d->leftLayout, 0);
    d->mainLayout->addLayout(d->centerLayout, 1);
    d->mainLayout->addLayout(d->rightLayout, 0);

#ifndef Q_OS_MAC
    auto* iconButton = new NWindowButton(NWindowButton::WindowIcon);
    iconButton->setFixedSize(16, 32);
    setSystemButton(NWindowButton::WindowIcon, iconButton);
#endif

    d->titleLabel = new QLabel(this);
    d->titleLabel->setObjectName(QStringLiteral("NWindowBarTitle"));
    d->titleLabel->setAlignment(Qt::AlignCenter);

#ifdef Q_OS_MAC
    d->centerLayout->addStretch();
    d->centerLayout->addWidget(d->titleLabel);
    d->centerLayout->addStretch();
    d->leftLayout->addStretch();
#else
    d->leftLayout->addWidget(d->titleLabel);
    d->leftLayout->addStretch();
#endif

#ifndef Q_OS_MAC
    for (const auto type : {NWindowButton::Theme, NWindowButton::Pin, NWindowButton::Minimize,
                            NWindowButton::Maximize, NWindowButton::Close}) {
        setSystemButton(type, new NWindowButton(type));
    }
#endif

}

QWidget* NWindowBar::hostWidget() const {
    Q_D(const NWindowBar);
    return d->hostWidget;
}

void NWindowBar::setHostWidget(QWidget* widget) {
    Q_D(NWindowBar);

    if (d->hostWidget == widget)
        return;

    if (d->hostWidget) {
        d->hostWidget->removeEventFilter(this);
    }

    d->hostWidget = widget;

    if (widget) {
        widget->installEventFilter(this);
        setTitle(widget->windowTitle());
        setIcon(widget->windowIcon());
        updateButtonStates();
    }
}

QString NWindowBar::title() const {
    Q_D(const NWindowBar);
    return d->titleLabel->text();
}

void NWindowBar::setTitle(const QString& title) {
    Q_D(NWindowBar);
    d->titleLabel->setText(title);
}

QIcon NWindowBar::icon() const {
    auto* button = systemButton(NWindowButton::WindowIcon);
    return button ? button->icon() : QIcon();
}

void NWindowBar::setIcon(const QIcon& icon) {
    if (auto* button = systemButton(NWindowButton::WindowIcon))
        button->setIcon(icon);
}

bool NWindowBar::titleVisible() const {
    Q_D(const NWindowBar);
    return d->titleVisible;
}

void NWindowBar::setTitleVisible(bool visible) {
    Q_D(NWindowBar);
    d->titleVisible = visible;
    d->titleLabel->setVisible(visible);
}

bool NWindowBar::iconVisible() const {
    Q_D(const NWindowBar);
    return systemButton(NWindowButton::WindowIcon) && d->iconVisible;
}

void NWindowBar::setIconVisible(bool visible) {
    Q_D(NWindowBar);
    d->iconVisible = visible;
    if (auto* button = systemButton(NWindowButton::WindowIcon))
        button->setVisible(visible);
}

QAbstractButton* NWindowBar::systemButton(NWindowButton::SystemButtonType type) const {
    Q_D(const NWindowBar);
    const int index = static_cast<int>(type);
    return index >= 0 && index < int(d->buttons.size()) && type != NWindowButton::Custom
               ? d->buttons[index].data() : nullptr;
}

void NWindowBar::setSystemButton(NWindowButton::SystemButtonType type, QAbstractButton* button) {
    Q_D(NWindowBar);
    const int index = static_cast<int>(type);
    if (index < 0 || index >= int(d->buttons.size()) || type == NWindowButton::Custom)
        return;
    auto* previous = d->buttons[index].data();
    if (previous == button)
        return;
    if (button) {
        if (button->parentWidget() && button->window() != window())
            return;
        if (auto* owner = qobject_cast<NWindowBar*>(button->parentWidget())) {
            if (owner != this) {
                for (int i = 0; i < int(d->buttons.size()); ++i) {
                    if (owner->systemButton(static_cast<NWindowButton::SystemButtonType>(i)) == button)
                        return;
                }
            }
        }
        for (const auto& assigned : d->buttons) {
            if (assigned == button)
                return;
        }
    }

    disconnect(d->buttonConnections[index]);
    d->buttons[index] = button;
    auto* layout = type == NWindowButton::WindowIcon ? d->leftLayout : d->rightLayout;
    if (previous) {
        layout->removeWidget(previous);
        previous->hide();
        previous->deleteLater();
    }
    if (button) {
        int position = 0;
        if (type != NWindowButton::WindowIcon) {
            for (const auto ordered : {NWindowButton::Theme, NWindowButton::Pin, NWindowButton::Minimize,
                                      NWindowButton::Maximize, NWindowButton::Close}) {
                if (ordered == type)
                    break;
                if (d->buttons[ordered])
                    ++position;
            }
        }
        layout->insertWidget(position, button);
        if (type == NWindowButton::Pin)
            button->setCheckable(true);
        if (type == NWindowButton::WindowIcon) {
            if (d->hostWidget)
                button->setIcon(d->hostWidget->windowIcon());
            button->setVisible(d->iconVisible);
        } else {
            button->show();
        }
        d->buttonConnections[index] = connect(button, &QAbstractButton::clicked, this, [this, type](bool checked) {
            switch (type) {
                case NWindowButton::Minimize: emit minimizeRequested(); break;
                case NWindowButton::Maximize: emit maximizeRequested(); break;
                case NWindowButton::Close: emit closeRequested(); break;
                case NWindowButton::Pin: emit pinRequested(checked); break;
                case NWindowButton::Theme: emit themeRequested(); break;
                default: break;
            }
        });
        updateButtonStates();
    }
    emit systemButtonChanged(type, button);
}

void NWindowBar::setMenuBar(QMenuBar* menuBar) {
    Q_D(NWindowBar);

    if (d->menuBar == menuBar)
        return;

    if (d->menuBar) {
        d->leftLayout->removeWidget(d->menuBar);
        d->menuBar->hide();
        d->menuBar->deleteLater();
    }

    d->menuBar = menuBar;

    if (menuBar) {
        static_cast<TitleBarLeftLayout*>(d->leftLayout)->insertMenuBar(menuBar);
        menuBar->show();
    }
    emit menuBarChanged(menuBar);
}

QMenuBar* NWindowBar::menuBar() const {
    Q_D(const NWindowBar);
    return d->menuBar;
}

void NWindowBar::addWidget(QWidget* widget, int stretch) {
    Q_D(NWindowBar);
    if (!widget)
        return;
    d->centerLayout->addWidget(widget, stretch);
    emit interactiveWidgetAdded(widget);
}

void NWindowBar::insertWidget(int index, QWidget* widget, int stretch) {
    Q_D(NWindowBar);
    if (!widget)
        return;
    d->centerLayout->insertWidget(index, widget, stretch);
    emit interactiveWidgetAdded(widget);
}

QList<QWidget*> NWindowBar::interactiveWidgets() const {
    Q_D(const NWindowBar);
    QList<QWidget*> widgets;
    if (d->menuBar)
        widgets.append(d->menuBar);
    for (int i = 0; i < d->centerLayout->count(); ++i) {
        if (auto* widget = d->centerLayout->itemAt(i)->widget())
            widgets.append(widget);
    }
    return widgets;
}

bool NWindowBar::eventFilter(QObject* obj, QEvent* event) {
    Q_D(NWindowBar);

    if (obj == d->hostWidget) {
        switch (event->type()) {
            case QEvent::WindowTitleChange:
                setTitle(d->hostWidget->windowTitle());
                break;
            case QEvent::WindowIconChange:
                setIcon(d->hostWidget->windowIcon());
                break;
            case QEvent::WindowStateChange:
                updateButtonStates();
                break;
            default:
                break;
        }
    }

    return QFrame::eventFilter(obj, event);
}

void NWindowBar::updateButtonStates() {
    Q_D(NWindowBar);

    if (!d->hostWidget)
        return;
    if (auto* button = systemButton(NWindowButton::Maximize)) {
        const QSignalBlocker blocker(button);
        const bool maximized = d->hostWidget->isMaximized();
        if (auto* windowButton = qobject_cast<NWindowButton*>(button))
            windowButton->setMaximized(maximized);
        if (button->isCheckable())
            button->setChecked(maximized);
    }
    if (auto* button = systemButton(NWindowButton::Pin)) {
        const QSignalBlocker blocker(button);
        button->setChecked(d->hostWidget->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
    }
}
