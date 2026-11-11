#include "nnavigationview_p.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QShortcut>
#include <QResizeEvent>
#include "QtNativeUI/NNavigationBar.h"
#include "QtNativeUI/NNavigationRouter.h"
#include "QtNativeUI/NNavigationView.h"
#include "QtNativeUI/NStackedWidget.h"
#include "nnavigationanimation_p.h"

NNavigationViewPrivate::NNavigationViewPrivate(QObject* parent) : QObject(parent) {}
NNavigationViewPrivate::~NNavigationViewPrivate() {
    // Release page bindings before the content stack destroys its pages.
    delete _navigationBar;
}

void NNavigationViewPrivate::setupUI() {
    Q_Q(NNavigationView);
    _pDisplayMode = NNavigationType::Auto;
    _pPageTransitionType = NNavigationType::ScaleTransition;
    _stackedWidget = new NStackedWidget(q);
    _paneSpacer = new QWidget(q);
    _paneSpacer->setObjectName("navigationPaneSpacer");
    _mainLayout = new QHBoxLayout(q);
    _mainLayout->setSpacing(0);
    _mainLayout->setContentsMargins(0, 0, 0, 0);
    _mainLayout->addWidget(_paneSpacer);
    _mainLayout->addWidget(_stackedWidget, 1);
    _paneScrim = new QWidget(q);
    _paneScrim->setObjectName("navigationPaneScrim");
    _paneScrim->setStyleSheet("#navigationPaneScrim { background-color: rgba(0, 0, 0, 40); }");
    _paneScrim->hide();
    _paneScrim->installEventFilter(this);
    _navigationBar = new NNavigationBar(q);
    connect(_navigationBar, &NNavigationBar::animationEnabledChanged, q, [this, q](bool enabled) {
        if (!NNavigationAnimation::isEnabled(_navigationBar, enabled))
            _stackedWidget->doPageSwitch(NNavigationType::NoTransition, _stackedWidget->currentIndex(), false, 0);
        emit q->animationEnabledChanged(enabled);
    });
    _navigationBar->installEventFilter(this);
    connect(_navigationBar, &NNavigationBar::navigationNodeAdded, this, &NNavigationViewPrivate::onNavigationNodeAdded);
    connect(_navigationBar, &NNavigationBar::navigationNodeRemoved, this, &NNavigationViewPrivate::onNavigationNodeRemoved);
    connect(_navigationBar, &NNavigationBar::paneToggleRequested, q, [q] { q->setPaneOpen(!q->isPaneOpen()); });
    auto* escape = new QShortcut(QKeySequence(Qt::Key_Escape), q);
    connect(escape, &QShortcut::activated, q, [this, q] {
        if (_panePosition == NNavigationType::LeftPane && _effectiveDisplayMode != NNavigationType::Maximal) q->setPaneOpen(false);
    });
    auto* back = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Left), q);
    back->setContext(Qt::WidgetWithChildrenShortcut);
    back->setAutoRepeat(false);
    connect(back, &QShortcut::activated, q, [this, q] {
        if (_panePosition == NNavigationType::LeftPane && _isNavigationBarVisible && _isPaneOpen && _effectiveDisplayMode != NNavigationType::Maximal)
            q->setPaneOpen(false);
        else q->navigateBack();
    });
    setupRouterConnections();
    _isInitialized = true;
    handleNavigationDisplayMode();
}

void NNavigationViewPrivate::setupRouterConnections() {
    auto* router = _navigationBar->router();
    connect(router, &NNavigationRouter::routeCommitted, this, &NNavigationViewPrivate::onRouteCommitted);
}

void NNavigationViewPrivate::updateLayout() {
    if (!_isInitialized) return;
    Q_Q(NNavigationView);
    if (_panePosition == NNavigationType::TopPane) {
        _navigationBar->setPanePosition(NNavigationType::TopPane);
        _navigationBar->setDisplayMode(_effectiveDisplayMode, false);
        _paneSpacer->hide();
        _paneSpacer->setFixedWidth(0);
        _mainLayout->setContentsMargins(0, _isNavigationBarVisible ? 48 : 0, 0, 0);
        _mainLayout->activate();
        _paneScrim->hide();
        _navigationBar->setGeometry(0, 0, q->width(), 48);
        _navigationBar->setVisible(_isNavigationBarVisible);
        _navigationBar->setIsTransparent(true);
        _navigationBar->raise();
        return;
    }
    const bool minimal = _effectiveDisplayMode == NNavigationType::Minimal;
    const auto mode = _isPaneOpen ? NNavigationType::Maximal : (minimal ? NNavigationType::Minimal : NNavigationType::Compact);
    _navigationBar->setDisplayMode(mode, q->isVisible());
    _navigationBar->setPanePosition(NNavigationType::LeftPane);
    const int reserved = !_isNavigationBarVisible || minimal ? 0
        : (_effectiveDisplayMode == NNavigationType::Maximal ? _navigationBar->width() : _navigationBar->compactPaneWidth());
    _paneSpacer->setFixedWidth(reserved);
    _paneSpacer->setVisible(reserved > 0);
    _mainLayout->setContentsMargins(0, _isNavigationBarVisible && minimal ? 48 : 0, 0, 0);
    _mainLayout->activate();
    _navigationBar->setFixedHeight(minimal && !_isPaneOpen ? 48 : q->height());
    _navigationBar->move(0, 0);
    _navigationBar->setVisible(_isNavigationBarVisible);
    const bool overlay = _isNavigationBarVisible && _isPaneOpen && _effectiveDisplayMode != NNavigationType::Maximal;
    _paneScrim->setGeometry(q->rect());
    _paneScrim->setVisible(overlay);
    if (overlay) _paneScrim->raise();
    _navigationBar->setIsTransparent(!overlay);
    _navigationBar->raise();
}

bool NNavigationViewPrivate::eventFilter(QObject* watched, QEvent* event) {
    if (_isInitialized && watched == _navigationBar && event->type() == QEvent::Resize
        && _panePosition == NNavigationType::LeftPane && _isNavigationBarVisible && _effectiveDisplayMode == NNavigationType::Maximal) {
        _paneSpacer->setFixedWidth(static_cast<QResizeEvent*>(event)->size().width());
        _mainLayout->activate();
    }
    if (watched == _paneScrim && event->type() == QEvent::MouseButtonPress) {
        Q_Q(NNavigationView);
        q->setPaneOpen(false);
        return true;
    }
    return QObject::eventFilter(watched, event);
}

void NNavigationViewPrivate::handleNavigationDisplayMode() {
    if (!_isInitialized) return;
    QPointer<NNavigationViewPrivate> self(this);
    Q_Q(NNavigationView);
    auto mode = _pDisplayMode;
    if (mode == NNavigationType::Auto) {
        mode = q->width() >= _expandedModeThresholdWidth ? NNavigationType::Maximal
            : (q->width() >= _compactModeThresholdWidth ? NNavigationType::Compact : NNavigationType::Minimal);
    }
    if (mode != _effectiveDisplayMode) {
        _effectiveDisplayMode = mode;
        const bool open = mode == NNavigationType::Maximal;
        if (_isPaneOpen != open) {
            _isPaneOpen = open;
            if (_panePosition == NNavigationType::LeftPane) emit q->paneOpenChanged(open);
            if (!self) return;
        }
        emit q->displayModeChanged(mode);
        if (!self) return;
    }
    updateLayout();
}

void NNavigationViewPrivate::setDisplayMode(NNavigationType::NavigationDisplayMode mode) {
    _pDisplayMode = mode;
    handleNavigationDisplayMode();
}

void NNavigationViewPrivate::onRouteCommitted(const QString& key, const QVariantMap&, bool back) {
    if (key.isEmpty()) {
        _stackedWidget->doPageSwitch(NNavigationType::NoTransition, _stackedWidget->currentIndex(), false, 0);
        if (auto* page = _stackedWidget->currentWidget()) page->hide();
        _currentPage.clear();
        if (_currentPageIndex != -1) {
            _currentPageIndex = -1;
            Q_Q(NNavigationView);
            emit q->currentChanged(-1);
        }
        return;
    }
    switchPage(key, back);
}

void NNavigationViewPrivate::switchPage(const QString& key, bool back) {
    QPointer<NNavigationViewPrivate> self(this);
    auto page = _pageMap.value(key);
    if (!page) return;
    const int index = _stackedWidget->indexOf(page);
    if (index < 0) return;
    const bool changed = _currentPage != page || _currentPageIndex != index;
    if (!changed) return;
    _currentPage = page;
    _currentPageIndex = index;
    if (_stackedWidget->currentIndex() != index) {
        const int duration = NNavigationAnimation::isEnabled(_navigationBar, _navigationBar->isAnimationEnabled())
            ? _pageTransitionDuration : 0;
        _stackedWidget->doPageSwitch(_pPageTransitionType, index, back, duration);
    } else {
        page->show();
    }
    if (!self || !page || _currentPage != page || _currentPageIndex != index) return;
    if (_panePosition == NNavigationType::LeftPane && _effectiveDisplayMode != NNavigationType::Maximal) {
        Q_Q(NNavigationView);
        q->setPaneOpen(false);
        if (!self) return;
    }
    if (changed) {
        Q_Q(NNavigationView);
        emit q->currentChanged(index);
    }
}

void NNavigationViewPrivate::onNavigationNodeAdded(NNavigationType::NavigationNodeType type, QString key, QWidget* page) {
    Q_Q(NNavigationView);
    QPointer<NNavigationViewPrivate> self(this);
    const QPointer<QWidget> addedPage(page);
    if (page) {
        _pageMap.insert(key, page);
        _stackedWidget->addWidget(page);
        if (!self || !addedPage) return;
        if (!_currentPage) addedPage->hide();
    }
    emit q->navigationNodeAdded(type, key, page);
}

void NNavigationViewPrivate::onNavigationNodeRemoved(NNavigationType::NavigationNodeType type, QString key) {
    Q_Q(NNavigationView);
    QPointer<NNavigationViewPrivate> self(this);
    auto page = _pageMap.take(key);
    if (page) {
        _stackedWidget->removeWidget(page);
        if (!self) return;
        if (page) page->hide();
    }
    if (_currentPage && _navigationBar->router()->containsPage(_navigationBar->router()->currentRouteKey())) {
        const int index = _stackedWidget->indexOf(_currentPage);
        if (index != _currentPageIndex) {
            _currentPageIndex = index;
            emit q->currentChanged(index);
            if (!self) return;
        }
    }
    emit q->navigationNodeRemoved(type, key);
    if (!self) return;
    if (_navigationBar->router()->currentRouteKey().isEmpty()) {
        // 优先使用栈选出的相邻页面；整棵子树的路由已先行注销。
        auto* current = _stackedWidget->currentWidget();
        for (int pass = 0; pass < 2; ++pass) {
            const auto keys = _pageMap.keys();
            for (const auto& candidateKey : keys) {
                const auto candidate = _pageMap.value(candidateKey);
                if (!candidate || (pass == 0 && candidate != current)) continue;
                if (_navigationBar->router()->containsPage(candidateKey)) {
                    const auto result = _navigationBar->router()->navigateTo(candidateKey);
                    if (!self || result == NNavigationRouterType::Success) return;
                }
            }
        }
        if (auto* remaining = _stackedWidget->currentWidget()) remaining->hide();
    }
}
