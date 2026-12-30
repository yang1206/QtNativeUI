#include "QtNativeUI/NNavigationBar.h"
#include "QtNativeUI/NNavigationView.h"
#include "QtNativeUI/NPageComponent.h"

#include <QPainter>
#include "nnavigationanimation_p.h"
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QVBoxLayout>
#include <typeinfo>
#include "../../include/QtNativeUI/NNavigationRouter.h"
#include "../private/nnavigationbar_p.h"
#include "../private/nnavigationfooterdelegate_p.h"
#include "../private/nnavigationfootermodel_p.h"
#include "../private/nnavigationmodel_p.h"
#include "../private/nnavigationnode_p.h"
#include "../private/nnavigationstyle_p.h"
#include "../private/nnavigationtreeview_p.h"
#include "../private/nnavigationtopbar_p.h"
#include "QtNativeUI/NAutoSuggestBox.h"
#include "QtNativeUI/NTheme.h"
#include "QtNativeUI/NToolButton.h"
#include "nbaselistview.h"
#include "nnavigationaccessible_p.h"

#include "QtNativeUI/NLineEdit.h"
#include "QtNativeUI/NMenu.h"

Q_PROPERTY_CREATE_Q_CPP(NNavigationBar, bool, IsTransparent)

void NNavigationBar::setAnimationEnabled(bool enabled) {
    Q_D(NNavigationBar);
    const bool changed = d->_animationEnabled != enabled;
    d->_animationEnabled = enabled;
    d->_navigationView->setAnimationEnabled(enabled);
    d->_footerDelegate->setAnimationEnabled(enabled);
    d->_topBar->setAnimationEnabled(enabled);
    if (!NNavigationAnimation::isEnabled(this, enabled)) {
        d->_doNavigationBarWidthAnimation(d->_currentDisplayMode, false);
        d->_doNavigationViewWidthAnimation(false);
        if (d->_compactMenu) {
            auto menus = d->_compactMenu->findChildren<QMenu*>();
            menus.prepend(d->_compactMenu);
            for (auto* menu : menus) {
                if (auto* navigationMenu = qobject_cast<NMenu*>(menu))
                    navigationMenu->setDropDownAnimation(false);
            }
        }
    }
    if (changed) emit animationEnabledChanged(enabled);
}

bool NNavigationBar::isAnimationEnabled() const {
    Q_D(const NNavigationBar);
    return d->_animationEnabled;
}

NNavigationBar::NNavigationBar(QWidget* parent) : QWidget{parent}, d_ptr(new NNavigationBarPrivate()) {
    Q_D(NNavigationBar);
    d->q_ptr      = this;
    installNavigationAccessibility();
    d->_themeMode = nTheme->themeMode();
    connect(nTheme, &NTheme::themeModeChanged, this, [=](NThemeType::ThemeMode themeMode) {
        d->_themeMode = themeMode;
        update();
    });

    d->_router = new NNavigationRouter(this);
    d->_router->m_managed = true;
    connect(d->_router, &NNavigationRouter::routeCommitted, d,
            [d](const QString& key, const QVariantMap&, bool) { d->syncSelection(key); });

    setFixedWidth(300);
    d->_pIsTransparent   = true;
    d->_pIsSearchVisible = true;
    d->_headerLayout     = new QVBoxLayout();
    d->_headerLayout->setContentsMargins(0, 0, 0, 0);
    d->_headerLayout->setSpacing(0);
    d->_headerWidget = nullptr;

    // 导航模型
    d->_navigationModel = new NNavigationModel(this);
    d->_navigationView  = new NNavigationTreeView(this);
    d->_navigationView->setModel(d->_navigationModel);
    connect(d->_navigationView, &NNavigationTreeView::navigationClicked, this, [=](const QModelIndex& index) {
        if (index.isValid()) d->_invokeNode(static_cast<NNavigationNode*>(index.internalPointer())->getNodeKey());
    });
    connect(d->_navigationView, &NNavigationTreeView::expansionRequested, this, [d](const QModelIndex& index, bool expanded) {
        if (!index.isValid()) return;
        auto* node = static_cast<NNavigationNode*>(index.internalPointer());
        if (!node->getIsExpanderNode() || !node->isEffectivelyEnabled() || !node->isEffectivelyVisible()) return;
        d->_expandOrCollpaseExpanderNode(node, expanded);
        d->_resetNodeSelected();
    });
    auto syncExpanded = [d](const QModelIndex& index, bool expanded) {
        auto* node = static_cast<NNavigationNode*>(index.internalPointer());
        if (node) node->setIsExpanded(expanded);
        d->_resetNodeSelected();
    };
    connect(d->_navigationView, &QTreeView::expanded, this, [syncExpanded](const QModelIndex& index) { syncExpanded(index, true); });
    connect(d->_navigationView, &QTreeView::collapsed, this, [syncExpanded](const QModelIndex& index) { syncExpanded(index, false); });

    // 导航按钮组
    d->_navigationButton = new NToolButton(this);
    d->_navigationButton->setFixedSize(40, 38);
    d->_navigationButton->setTransparentBackground(true);
    d->_navigationButton->setLightHoverColor(NThemeColor(NFluentColorKey::SubtleFillColorTertiary, NThemeType::Light));
    d->_navigationButton->setDarkHoverColor(NThemeColor(NFluentColorKey::SubtleFillColorTertiary, NThemeType::Dark));
    d->_navigationButton->setLightPressColor(NThemeColor(NFluentColorKey::SubtleFillColorSecondary, NThemeType::Light));
    d->_navigationButton->setDarkPressColor(NThemeColor(NFluentColorKey::SubtleFillColorSecondary, NThemeType::Dark));
    d->_navigationButton->setLightBorderColor(Qt::transparent);
    d->_navigationButton->setDarkBorderColor(Qt::transparent);
    d->_navigationButton->setIcon(nIcon->fromRegular(NRegularIconType::Navigation16Regular));
    connect(d->_navigationButton, &NToolButton::clicked, d, &NNavigationBarPrivate::onNavigationButtonClicked);

    d->_backButton = new NToolButton(this);
    d->_backButton->setObjectName("navigationBackButton");
    d->_backButton->setFixedSize(40, 38);
    d->_backButton->setTransparentBackground(true);
    d->_backButton->setFluentIcon(NRegularIconType::ArrowLeft16Regular);
    d->_backButton->setAccessibleName(tr("Back"));
    d->_backButton->setToolTip(tr("Back"));
    d->_backButton->hide();
    d->_backButton->setEnabled(false);
    connect(d->_backButton, &NToolButton::clicked, this, [this, d] {
        if (auto* view = qobject_cast<NNavigationView*>(parentWidget())) {
            if (view->isNavigationBarVisible() && view->isPaneOpen()
                && view->effectiveDisplayMode() != NNavigationType::Maximal) {
                view->setPaneOpen(false);
                return;
            }
        }
        d->_router->navigateBack();
    });
    connect(d->_router, &NNavigationRouter::navigationStateChanged, d, &NNavigationBarPrivate::_updateBackButton);
    if (auto* view = qobject_cast<NNavigationView*>(parent)) {
        connect(view, &NNavigationView::paneOpenChanged, d, &NNavigationBarPrivate::_updateBackButton);
        connect(view, &NNavigationView::displayModeChanged, d, &NNavigationBarPrivate::_updateBackButton);
    }

    d->_searchButton = new NToolButton(this);
    d->_searchButton->setFixedSize(40, 38);
    d->_searchButton->setTransparentBackground(true);
    d->_searchButton->setLightHoverColor(NThemeColor(NFluentColorKey::SubtleFillColorTertiary, NThemeType::Light));
    d->_searchButton->setDarkHoverColor(NThemeColor(NFluentColorKey::SubtleFillColorTertiary, NThemeType::Dark));
    d->_searchButton->setLightPressColor(NThemeColor(NFluentColorKey::SubtleFillColorSecondary, NThemeType::Light));
    d->_searchButton->setDarkPressColor(NThemeColor(NFluentColorKey::SubtleFillColorSecondary, NThemeType::Dark));
    d->_searchButton->setLightBorderColor(Qt::transparent);
    d->_searchButton->setDarkBorderColor(Qt::transparent);
    d->_searchButton->setIcon(nIcon->fromRegular(NRegularIconType::Search16Regular));
    d->_searchButton->setVisible(false);

    d->_navigationSuggestBox = new NAutoSuggestBox(this);
    d->_navigationSuggestBox->setMinimumWidth(0);
    d->_navigationSuggestBox->setPlaceholderText(tr("search"));
    d->_navigationSuggestBox->setVisible(d->_pIsSearchVisible);

    d->_navigationButtonLayout = new QBoxLayout(QBoxLayout::LeftToRight);
    d->_navigationButtonLayout->setContentsMargins(0, 0, 0, 0);
    d->_navigationButtonLayout->setSpacing(0);
    d->_navigationButtonLayout->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    d->_navigationButtonLayout->addWidget(d->_backButton);
    d->_navigationButtonLayout->addWidget(d->_navigationButton);
    d->_navigationButtonLayout->addWidget(d->_searchButton);

    d->_navigationSuggestLayout = new QVBoxLayout();
    d->_navigationSuggestLayout->setContentsMargins(10, 0, 0, 0);
    d->_navigationSuggestLayout->addWidget(d->_navigationSuggestBox);

    connect(d->_navigationSuggestBox,
            &NAutoSuggestBox::suggestionClicked,
            this,
            [=](QString suggestText, QVariantMap suggestData) {
                NNavigationNode* node = nullptr;
                if (suggestData.value("NNodeType").toString() == "Stacked") {
                    node = d->_navigationModel->getNavigationNode(suggestData.value("NPageKey").toString());
                    if (node) {
                        d->_invokeNode(node->getNodeKey());
                    }
                } else {
                    node = d->_footerModel->getNavigationNode(suggestData.value("NPageKey").toString());
                    if (node) {
                        d->_invokeNode(node->getNodeKey());
                    }
                }
            });

    d->_navigationLayout = new QVBoxLayout();
    d->_navigationLayout->setContentsMargins(0, 0, 0, 0);
    d->_navigationLayout->setSpacing(4);
    d->_navigationLayout->addLayout(d->_navigationButtonLayout);
    d->_navigationLayout->addLayout(d->_navigationSuggestLayout);

    // 页脚视图

    d->_footerView = new NNavigationFooterView(this);
    d->_footerView->setObjectName("navigationFooterView");
    d->_footerView->setFocusPolicy(Qt::StrongFocus);
    d->_footerView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    d->_footerView->installEventFilter(d);
    d->_footerView->setFixedHeight(0);
    d->_footerModel = new NNavigationFooterModel(this);
    d->_footerView->setModel(d->_footerModel);
    d->_footerDelegate = new NNavigationFooterDelegate(this);
    d->_footerView->setItemDelegate(d->_footerDelegate);
    d->_footerDelegate->setListView(d->_footerView);
    connect(d->_footerView, &NBaseListView::mousePress, this, [=](const QModelIndex& index) {
        d->_footerDelegate->setPressIndex(index);
        d->_footerView->viewport()->update();
    });
    connect(d->_footerView, &NBaseListView::mouseDoubleClick, this, [=](const QModelIndex& index) {
        d->_footerDelegate->setPressIndex(index);
        d->_footerView->viewport()->update();
    });
    connect(d->_footerView, &NBaseListView::mouseRelease, this, [=](const QModelIndex& index) {
        d->_footerDelegate->setPressIndex(QModelIndex());
        d->_footerView->viewport()->update();
    });
    connect(d->_footerView, &NBaseListView::clicked, this, [=](const QModelIndex& index) {
        if (auto* node = index.data(Qt::UserRole).value<NNavigationNode*>()) d->_invokeNode(node->getNodeKey());
    });
    connect(d->_searchButton, &NToolButton::clicked, this, [d] { d->_showSearchAndFocus(); });
    connect(d->_navigationModel, &NNavigationModel::nodeChanged, d, &NNavigationBarPrivate::_refreshNode);
    connect(d->_footerModel, &NNavigationFooterModel::nodeChanged, d, &NNavigationBarPrivate::_refreshNode);
    auto nodeMoved = [this, d](const QString& key) {
        auto* node = d->_findNode(key);
        if (!node) return;
        if (d->_currentDisplayMode != NNavigationType::Maximal && node->getIsExpanderNode()
            && node->getParentNode()->getIsRootNode() && d->_navigationView->isExpanded(node->getModelIndex())) {
            if (!d->_lastExpandedNodeKeys.contains(key)) d->_lastExpandedNodeKeys.append(key);
            node->setIsExpanded(false);
            d->_navigationView->collapse(node->getModelIndex());
        }
        if (d->_compactMenu) d->_compactMenu->close();
        d->_refreshNode(key);
        node = d->_findNode(key);
        if (!node) return;
        const auto type = node->getNodeType();
        emit navigationNodeMoved(type, key, getNodeParentKey(key), getNodeIndex(key));
    };
    connect(d->_navigationModel, &NNavigationModel::nodeMoved, this, nodeMoved);
    connect(d->_footerModel, &NNavigationFooterModel::nodeMoved, this, nodeMoved);
    for (auto* model : QList<QAbstractItemModel*>{d->_navigationModel, d->_footerModel}) {
        auto closeTopMenu = [d] {
            if (d->_panePosition == NNavigationType::TopPane && d->_compactMenu) d->_compactMenu->close();
        };
        connect(model, &QAbstractItemModel::rowsInserted, this, closeTopMenu);
        connect(model, &QAbstractItemModel::rowsRemoved, this, closeTopMenu);
        connect(model, &QAbstractItemModel::rowsMoved, this, closeTopMenu);
    }

    // 布局设置
    d->_leftPane = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(d->_leftPane);
    mainLayout->setAlignment(Qt::AlignLeft);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 10, 5, 0);
    mainLayout->addLayout(d->_headerLayout);
    mainLayout->addLayout(d->_navigationLayout);
    mainLayout->addSpacing(4);
    mainLayout->addWidget(d->_navigationView);
    mainLayout->addWidget(d->_footerView);
    d->_topPane = new QWidget(this);
    d->_topPane->setObjectName("navigationTopPane");
    d->_topLayout = new QHBoxLayout(d->_topPane);
    d->_topLayout->setContentsMargins(4, 4, 4, 4);
    d->_topLayout->setSpacing(4);
    d->_topLayout->setSizeConstraint(QLayout::SetNoConstraint);
    d->_topBar = new NNavigationTopBar(d->_navigationModel, d->_footerModel, d->_topPane);
    d->_topLayout->addWidget(d->_topBar, 1);
    connect(d->_topBar, &NNavigationTopBar::itemTriggered, this, [d](const QString& key, bool openChildren) {
        d->_invokeNode(key, openChildren);
    });
    connect(d->_topBar, &NNavigationTopBar::overflowRequested, d, &NNavigationBarPrivate::_showOverflowMenu);
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->setSizeConstraint(QLayout::SetNoConstraint);
    rootLayout->addWidget(d->_leftPane);
    rootLayout->addWidget(d->_topPane);
    d->_topPane->hide();
}

NNavigationBar::~NNavigationBar() {}

void NNavigationBar::setPanePosition(NNavigationType::NavigationPanePosition position) {
    Q_D(NNavigationBar);
    if ((position != NNavigationType::LeftPane && position != NNavigationType::TopPane) || d->_panePosition == position) return;
    if (position == NNavigationType::TopPane && d->_currentDisplayMode == NNavigationType::Maximal)
        d->_handleNavigationExpandState(true);
    d->_panePosition = position;
    d->_setTopMode(position == NNavigationType::TopPane);
    if (position == NNavigationType::LeftPane) {
        d->_doComponentAnimation(d->_currentDisplayMode, false);
        if (d->_currentDisplayMode == NNavigationType::Maximal) d->_handleNavigationExpandState(false);
    }
    d->_updateBackButton();
    emit panePositionChanged(position);
}
NNavigationType::NavigationPanePosition NNavigationBar::panePosition() const { return d_ptr->_panePosition; }

void NNavigationBar::setExpandedPaneWidth(int width) {
    Q_D(NNavigationBar);
    width = qMax(160, width);
    if (d->_expandedPaneWidth == width) return;
    d->_expandedPaneWidth = width;
    d->_compactPaneWidth = qMin(d->_compactPaneWidth, width);
    d->_doNavigationBarWidthAnimation(d->_currentDisplayMode, false);
    d->_doNavigationViewWidthAnimation(false);
}
int NNavigationBar::expandedPaneWidth() const { return d_ptr->_expandedPaneWidth; }
void NNavigationBar::setCompactPaneWidth(int width) {
    Q_D(NNavigationBar);
    width = qBound(47, width, d->_expandedPaneWidth);
    if (d->_compactPaneWidth == width) return;
    d->_compactPaneWidth = width;
    d->_doNavigationBarWidthAnimation(d->_currentDisplayMode, false);
    d->_doNavigationViewWidthAnimation(false);
}
int NNavigationBar::compactPaneWidth() const { return d_ptr->_compactPaneWidth; }

void NNavigationBar::setBackButtonVisible(bool visible) {
    Q_D(NNavigationBar);
    if (d->_backButtonVisible == visible) return;
    d->_backButtonVisible = visible;
    d->_backButton->setVisible(visible);
    d->_updateBackButton();
    if (d->_currentDisplayMode == NNavigationType::Minimal)
        d->_doNavigationBarWidthAnimation(d->_currentDisplayMode, false);
}
bool NNavigationBar::isBackButtonVisible() const { return d_ptr->_backButtonVisible; }

NNavigationType::NodeOperateReturnType NNavigationBar::addExpanderNode(QString title, QWidget* page, QString& key, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page))
        return NNavigationType::PageInvalid;
    const auto result = d->_navigationModel->addExpanderNode(title, key, icon);
    if (result == NNavigationType::Success) {
        d->_addStackedPage(page, key);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addExpanderNode(QString title, QWidget* page, QString& key, QString parentKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page))
        return NNavigationType::PageInvalid;
    const auto result = d->_navigationModel->addExpanderNode(title, key, parentKey, icon);
    if (result == NNavigationType::Success) {
        d->_addStackedPage(page, key);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addExpanderNode(QString title, QWidget* page, QString& key, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page))
        return NNavigationType::PageInvalid;
    const auto result = d->_navigationModel->addExpanderNode(title, key, icon);
    if (result == NNavigationType::Success) {
        d->_addStackedPage(page, key);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addExpanderNode(QString title, QWidget* page, QString& key, QString parentKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page))
        return NNavigationType::PageInvalid;
    const auto result = d->_navigationModel->addExpanderNode(title, key, parentKey, icon);
    if (result == NNavigationType::Success) {
        d->_addStackedPage(page, key);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addActionNode(QString title, QString& key, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    const auto result = d->_navigationModel->addActionNode(title, key, QString(),
        icon, NFilledIconType::None);
    if (result == NNavigationType::Success) {
        d->_refreshNode(key);
        emit navigationNodeAdded(NNavigationType::ActionNode, key, nullptr);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addActionNode(QString title, QString& key, QString targetExpanderKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (targetExpanderKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    const auto result = d->_navigationModel->addActionNode(title, key, targetExpanderKey,
        icon, NFilledIconType::None);
    if (result == NNavigationType::Success) {
        d->_refreshNode(key);
        emit navigationNodeAdded(NNavigationType::ActionNode, key, nullptr);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addActionNode(QString title, QString& key, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    const auto result = d->_navigationModel->addActionNode(title, key, QString(),
        NRegularIconType::None, icon);
    if (result == NNavigationType::Success) {
        d->_refreshNode(key);
        emit navigationNodeAdded(NNavigationType::ActionNode, key, nullptr);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addActionNode(QString title, QString& key, QString targetExpanderKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (targetExpanderKey.isEmpty()) return NNavigationType::TargetNodeInvalid;
    const auto result = d->_navigationModel->addActionNode(title, key, targetExpanderKey,
        NRegularIconType::None, icon);
    if (result == NNavigationType::Success) {
        d->_refreshNode(key);
        emit navigationNodeAdded(NNavigationType::ActionNode, key, nullptr);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addSeparatorNode(QString& key, QString parentKey) {
    const auto result = d_ptr->_navigationModel->addSeparatorNode(key, parentKey);
    if (result == NNavigationType::Success) {
        d_ptr->_refreshNode(key);
        emit navigationNodeAdded(NNavigationType::SeparatorNode, key, nullptr);
    }
    return result;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addHeaderNode(QString title, QString& key, QString parentKey) {
    const auto result = d_ptr->_navigationModel->addHeaderNode(title, key, parentKey);
    if (result == NNavigationType::Success) {
        d_ptr->_refreshNode(key);
        emit navigationNodeAdded(NNavigationType::HeaderNode, key, nullptr);
    }
    return result;
}

void NNavigationBar::setHeaderWidget(QWidget* widget) {
    Q_D(NNavigationBar);
    if (d->_headerWidget == widget) return;
    if (d->_headerWidget) {
        if (d->_panePosition == NNavigationType::TopPane) {
            d->_topLayout->removeWidget(d->_headerWidget);
            d->_headerWidget->setMaximumWidth(d->_headerMaximumWidth);
        }
        d->_headerLayout->removeWidget(d->_headerWidget);
        d->_headerWidget->setParent(nullptr);
    }
    d->_headerWidget = widget;

    if (widget) {
        if (d->_panePosition == NNavigationType::TopPane) {
            d->_headerMaximumWidth = widget->maximumWidth();
            d->_topLayout->insertWidget(1, widget);
            d->_updateTopGeometry();
        } else d->_headerLayout->addWidget(widget);
        widget->setVisible(d->_currentDisplayMode == NNavigationType::Maximal || d->_panePosition == NNavigationType::TopPane);
    }
}

QWidget* NNavigationBar::headerWidget() const {
    Q_D(const NNavigationBar);
    return d->_headerWidget;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addExpanderNode(QString expanderTitle, QString& expanderKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addExpanderNode(expanderTitle, expanderKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_resetNodeSelected();
        emit navigationNodeAdded(NNavigationType::ExpanderNode, expanderKey, nullptr);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addExpanderNode(QString                expanderTitle,
                                                                       QString&               expanderKey,
                                                                       QString                targetExpanderKey,
                                                                       NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addExpanderNode(expanderTitle, expanderKey, targetExpanderKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_resetNodeSelected();
        emit navigationNodeAdded(NNavigationType::ExpanderNode, expanderKey, nullptr);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addPageNode(QString pageTitle, QWidget* page, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType = d->_navigationModel->addPageNode(pageTitle, pageKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    if (targetExpanderKey.isEmpty()) {
        return NNavigationType::TargetNodeInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addPageNode(pageTitle, pageKey, targetExpanderKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }

    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addPageNode(QString pageTitle, QWidget* page, int keyPoints, NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addPageNode(pageTitle, pageKey, keyPoints, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }

    return returnType;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addPageNode(QString                pageTitle,
                                                                   QWidget*               page,
                                                                   QString                targetExpanderKey,
                                                                   int                    keyPoints,
                                                                   NRegularIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    if (targetExpanderKey.isEmpty()) {
        return NNavigationType::TargetNodeInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addPageNode(pageTitle, pageKey, targetExpanderKey, keyPoints, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }

    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NRegularIconType::Icon icon) {
    return addFooterNode(footerTitle, nullptr, footerKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationBar::addFooterNode(QString                footerTitle,
                                                                     QWidget*               page,
                                                                     QString&               footerKey,
                                                                     int                    keyPoints,
                                                                     NRegularIconType::Icon icon) {
    if (page && NNavigationRouter::pageRouter(page)) return NNavigationType::PageInvalid;
    NNavigationType::NodeOperateReturnType returnType =
        d_ptr->_footerModel->addFooterNode(footerTitle, footerKey, page ? true : false, keyPoints, icon);
    if (returnType == NNavigationType::Success) {
        d_ptr->_addFooterPage(page, footerKey);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addExpanderNode(QString expanderTitle, QString& expanderKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addExpanderNode(expanderTitle, expanderKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_resetNodeSelected();
        emit navigationNodeAdded(NNavigationType::ExpanderNode, expanderKey, nullptr);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addExpanderNode(QString               expanderTitle,
                                                                       QString&              expanderKey,
                                                                       QString               targetExpanderKey,
                                                                       NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addExpanderNode(expanderTitle, expanderKey, targetExpanderKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_resetNodeSelected();
        emit navigationNodeAdded(NNavigationType::ExpanderNode, expanderKey, nullptr);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addPageNode(QString pageTitle, QWidget* page, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType = d->_navigationModel->addPageNode(pageTitle, pageKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addPageNode(QString pageTitle, QWidget* page, QString targetExpanderKey, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    if (targetExpanderKey.isEmpty()) {
        return NNavigationType::TargetNodeInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addPageNode(pageTitle, pageKey, targetExpanderKey, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }

    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addPageNode(QString pageTitle, QWidget* page, int keyPoints, NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addPageNode(pageTitle, pageKey, keyPoints, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }

    return returnType;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addPageNode(QString               pageTitle,
                                                                   QWidget*              page,
                                                                   QString               targetExpanderKey,
                                                                   int                   keyPoints,
                                                                   NFilledIconType::Icon icon) {
    Q_D(NNavigationBar);
    if (!page || NNavigationRouter::pageRouter(page)) {
        return NNavigationType::PageInvalid;
    }

    if (targetExpanderKey.isEmpty()) {
        return NNavigationType::TargetNodeInvalid;
    }

    QString                                pageKey;
    NNavigationType::NodeOperateReturnType returnType =
        d->_navigationModel->addPageNode(pageTitle, pageKey, targetExpanderKey, keyPoints, icon);
    if (returnType == NNavigationType::Success) {
        d->_addStackedPage(page, pageKey);
    }

    return returnType;
}

NNavigationType::NodeOperateReturnType
NNavigationBar::addFooterNode(QString footerTitle, QString& footerKey, int keyPoints, NFilledIconType::Icon icon) {
    return addFooterNode(footerTitle, nullptr, footerKey, keyPoints, icon);
}

NNavigationType::NodeOperateReturnType NNavigationBar::addFooterNode(QString               footerTitle,
                                                                     QWidget*              page,
                                                                     QString&              footerKey,
                                                                     int                   keyPoints,
                                                                     NFilledIconType::Icon icon) {
    if (page && NNavigationRouter::pageRouter(page)) return NNavigationType::PageInvalid;
    NNavigationType::NodeOperateReturnType returnType =
        d_ptr->_footerModel->addFooterNode(footerTitle, footerKey, page ? true : false, keyPoints, icon);
    if (returnType == NNavigationType::Success) {
        d_ptr->_addFooterPage(page, footerKey);
    }
    return returnType;
}

NNavigationType::NodeOperateReturnType NNavigationBar::addPageComponent(NPageComponent* page, NRegularIconType::Icon icon) {
    if (!page) return NNavigationType::PageInvalid;
    return addPageNode(page->pageTitle(), page, icon);
}

NNavigationType::NodeOperateReturnType NNavigationBar::addPageComponent(NPageComponent* page, const QString& expanderKey, NRegularIconType::Icon icon) {
    if (!page) return NNavigationType::PageInvalid;
    return addPageNode(page->pageTitle(), page, expanderKey, icon);
}

NNavigationType::NodeOperateReturnType NNavigationBar::addPageComponent(NPageComponent* page, NFilledIconType::Icon icon) {
    if (!page) return NNavigationType::PageInvalid;
    return addPageNode(page->pageTitle(), page, icon);
}

NNavigationType::NodeOperateReturnType NNavigationBar::addPageComponent(NPageComponent* page, const QString& expanderKey, NFilledIconType::Icon icon) {
    if (!page) return NNavigationType::PageInvalid;
    return addPageNode(page->pageTitle(), page, expanderKey, icon);
}

bool NNavigationBar::getNavigationNodeIsExpanded(QString expanderKey) const {
    Q_D(const NNavigationBar);
    NNavigationNode* node = d->_navigationModel->getNavigationNode(expanderKey);
    if (!node || !node->getIsExpanderNode()) {
        return false;
    }
    return d->_navigationView->isExpanded(node->getModelIndex());
}

void NNavigationBar::expandNavigationNode(QString expanderKey) {
    Q_D(NNavigationBar);
    NNavigationNode* node = d->_navigationModel->getNavigationNode(expanderKey);
    if (!node || !node->getIsExpanderNode()) {
        return;
    }
    d->_expandOrCollpaseExpanderNode(node, true);
    d->_resetNodeSelected();
}

void NNavigationBar::collapseNavigationNode(QString expanderKey) {
    Q_D(NNavigationBar);
    NNavigationNode* node = d->_navigationModel->getNavigationNode(expanderKey);
    if (!node || !node->getIsExpanderNode()) {
        return;
    }
    d->_expandOrCollpaseExpanderNode(node, false);
    d->_resetNodeSelected();
}

void NNavigationBar::removeNavigationNode(QString nodeKey) {
    Q_D(NNavigationBar);
    QPointer<NNavigationBar> self(this);
    auto* node = d->_navigationModel->getNavigationNode(nodeKey);
    if (!node) node = d->_footerModel->getNavigationNode(nodeKey);
    if (!node) return;
    QList<NNavigationNode*> subtree{node};
    for (int i = 0; i < subtree.size(); ++i) subtree.append(subtree.at(i)->getChildrenNodes());
    QList<QPair<QString, NNavigationType::NavigationNodeType>> removed;
    for (auto* child : subtree) {
        const auto type = child->getNodeType();
        removed.append({child->getNodeKey(), type});
    }
    const bool footer = node->getIsFooterNode();
    if (footer) d->_footerModel->removeNavigationNode(nodeKey);
    else d->_navigationModel->removeNavigationNode(nodeKey);
    if (!self) return;
    // 先注销整棵子树，随后发出的移除信号才允许选择剩余页面。
    QStringList routeKeys;
    for (const auto& entry : removed) routeKeys.append(entry.first);
    d->_router->detachPages(routeKeys);
    if (!self) return;
    for (const auto& entry : removed) {
        d->_lastExpandedNodeKeys.removeAll(entry.first);
        const QString suggestion = d->_suggestKeyMap.take(entry.first);
        if (!suggestion.isEmpty()) d->_navigationSuggestBox->removeSuggestion(suggestion);
    }
    d->_updateFooterLayout();
    d->_updateCompactMenu();
    d->_resetNodeSelected();
    for (const auto& entry : removed) {
        emit navigationNodeRemoved(entry.second, entry.first);
        if (!self) return;
    }
}

void NNavigationBar::setNodeKeyPoints(QString nodeKey, int keyPoints) {
    Q_D(NNavigationBar);
    if (keyPoints < 0) return;
    QPointer<NNavigationNode> node = d->_navigationModel->getNavigationNode(nodeKey);
    if (!node) {
        node = d->_footerModel->getNavigationNode(nodeKey);
    } else if (node->getIsExpanderNode() || node->isDecorative()) {
        return;
    }

    if (!node) {
        return;
    }

    const int previous = node->getKeyPoints();
    QPointer<NNavigationBar> self(this);
    node->setKeyPoints(keyPoints);
    if (!self || !node) return; // 属性通知可能同步移除节点。
    const bool footer = node->getIsFooterNode();
    QAbstractItemView* view = footer ? static_cast<QAbstractItemView*>(d->_footerView) : d->_navigationView;
    if (!view) return;

    // 内置徽章最多显示 99，保留完整计数和属性通知。子节点和自绘项仍刷新整个视口。
    if (qMin(previous, 99) == qMin(node->getKeyPoints(), 99) && typeid(*this) == typeid(NNavigationBar)) {
        const QModelIndex index = node->getModelIndex();
        if (index.isValid() && index.model() == view->model() && (footer || node->getDepth() == 1)
            && !view->itemDelegateForRow(index.row()) && !view->itemDelegateForColumn(index.column())) {
            const auto* delegate = view->itemDelegate();
            if (footer ? delegate == d->_footerDelegate
                       : delegate && typeid(*delegate) == typeid(QStyledItemDelegate)
                           && typeid(*view->style()) == typeid(NNavigationStyle))
                return;
        }
    }
    view->viewport()->update();
}

NNavigationType::NodeOperateReturnType NNavigationBar::moveNavigationNode(QString nodeKey, int index) {
    if (d_ptr->_footerModel->getNavigationNode(nodeKey)) return d_ptr->_footerModel->moveNavigationNode(nodeKey, index);
    return d_ptr->_navigationModel->moveNavigationNode(nodeKey, getNodeParentKey(nodeKey), index);
}

NNavigationType::NodeOperateReturnType NNavigationBar::moveNavigationNode(QString nodeKey, QString targetExpanderKey, int index) {
    if (d_ptr->_footerModel->getNavigationNode(nodeKey)) return NNavigationType::TargetNodeTypeError;
    if (d_ptr->_footerModel->getNavigationNode(targetExpanderKey)) return NNavigationType::TargetNodeTypeError;
    return d_ptr->_navigationModel->moveNavigationNode(nodeKey, targetExpanderKey, index);
}

int NNavigationBar::getNodeIndex(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    return node ? node->getModelIndex().row() : -1;
}

QString NNavigationBar::getNodeParentKey(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    auto* parent = node ? node->getParentNode() : nullptr;
    return parent && !parent->getIsRootNode() ? parent->getNodeKey() : QString();
}

int NNavigationBar::getNodeKeyPoints(QString nodeKey) const {
    Q_D(const NNavigationBar);
    NNavigationNode* node = d->_navigationModel->getNavigationNode(nodeKey);
    if (!node) {
        node = d->_footerModel->getNavigationNode(nodeKey);
    } else if (node->getIsExpanderNode() || node->isDecorative()) {
        return -1;
    }

    if (!node) {
        return -1;
    }

    return node->getKeyPoints();
}

bool NNavigationBar::setNodeTitle(const QString& nodeKey, const QString& title) {
    auto* node = d_ptr->_findNode(nodeKey);
    if (!node || node->getNodeType() == NNavigationType::SeparatorNode) return false;
    if (node->getNodeTitle() != title) node->setNodeTitle(title);
    return true;
}

QString NNavigationBar::getNodeTitle(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    return node ? node->getNodeTitle() : QString();
}

bool NNavigationBar::setNodeIcon(const QString& nodeKey, NRegularIconType::Icon icon) {
    auto* node = d_ptr->_findNode(nodeKey);
    if (!node || node->isDecorative()) return false;
    const bool changed = node->getFilledIcon() != NFilledIconType::None || node->getIcon() != icon;
    if (changed) {
        const QSignalBlocker blocker(node);
        node->setFilledIcon(NFilledIconType::None);
        node->setIcon(icon);
    }
    if (changed) emit node->presentationChanged();
    return true;
}

bool NNavigationBar::setNodeIcon(const QString& nodeKey, NFilledIconType::Icon icon) {
    auto* node = d_ptr->_findNode(nodeKey);
    if (!node || node->isDecorative()) return false;
    const bool changed = node->getIcon() != NRegularIconType::None || node->getFilledIcon() != icon;
    if (changed) {
        const QSignalBlocker blocker(node);
        node->setIcon(NRegularIconType::None);
        node->setFilledIcon(icon);
    }
    if (changed) emit node->presentationChanged();
    return true;
}

NRegularIconType::Icon NNavigationBar::getNodeIcon(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    return node ? node->getIcon() : NRegularIconType::None;
}

NFilledIconType::Icon NNavigationBar::getNodeFilledIcon(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    return node ? node->getFilledIcon() : NFilledIconType::None;
}

bool NNavigationBar::setNodeEnabled(const QString& nodeKey, bool enabled) {
    auto* node = d_ptr->_findNode(nodeKey);
    if (!node) return false;
    if (node->getIsEnabled() != enabled) node->setIsEnabled(enabled);
    return true;
}

bool NNavigationBar::isNodeEnabled(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    return node && node->getIsEnabled();
}

bool NNavigationBar::setNodeVisible(const QString& nodeKey, bool visible) {
    auto* node = d_ptr->_findNode(nodeKey);
    if (!node) return false;
    if (node->getIsHidden() == visible) node->setIsHidden(!visible);
    return true;
}

bool NNavigationBar::isNodeVisible(const QString& nodeKey) const {
    auto* node = d_ptr->_findNode(nodeKey);
    return node && !node->getIsHidden();
}

void NNavigationBar::setSearchVisible(bool visible) {
    Q_D(NNavigationBar);
    if (d->_pIsSearchVisible != visible) {
        d->_pIsSearchVisible = visible;

        d->_navigationSuggestBox->setVisible(visible && (d->_currentDisplayMode == NNavigationType::Maximal || d->_panePosition == NNavigationType::TopPane));
        d->_searchButton->setVisible(visible && d->_currentDisplayMode == NNavigationType::Compact);
    }
}

bool NNavigationBar::isSearchVisible() const {
    Q_D(const NNavigationBar);
    return d->_pIsSearchVisible;
}

NNavigationRouterType::NavigationRouteType NNavigationBar::navigateTo(const QString& pageKey, const QVariantMap& params) {
    return router()->navigateTo(pageKey, params);
}

NNavigationRouterType::NavigationRouteType NNavigationBar::replaceRoute(const QString& pageKey, const QVariantMap& params) {
    return router()->replaceRoute(pageKey, params);
}

NNavigationRouterType::NavigationRouteType NNavigationBar::navigateBack(const QVariantMap& params) {
    return router()->navigateBack(params);
}

NNavigationRouter* NNavigationBar::router() const { return d_ptr->_router; }

NNavigationType::NavigationDisplayMode NNavigationBar::displayMode() const { return d_ptr->_currentDisplayMode; }

void NNavigationBar::setDisplayMode(NNavigationType::NavigationDisplayMode displayMode, bool isAnimation) {
    Q_D(NNavigationBar);
    QPointer<NNavigationBar> self(this);
    if (d->_currentDisplayMode == displayMode || displayMode == NNavigationType::Auto) {
        d->_updateBackButton();
        return;
    }

    if (d->_panePosition == NNavigationType::TopPane) d->_currentDisplayMode = displayMode;
    else d->_doComponentAnimation(displayMode, isAnimation);
    emit displayModeChanged(displayMode);
    if (self) d->_raiseNavigationBar();
}

void NNavigationBar::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange && d_ptr->_topBar)
        setAnimationEnabled(isAnimationEnabled());
}

void NNavigationBar::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (d_ptr->_panePosition == NNavigationType::TopPane && d_ptr->_topLayout) {
        if (d_ptr->_compactMenu) d_ptr->_compactMenu->close();
        d_ptr->_updateTopGeometry();
    }
}

void NNavigationBar::paintEvent(QPaintEvent* event) {
    Q_D(NNavigationBar);
    if (!d->_pIsTransparent) {
        QPainter painter(this);
        painter.save();
        painter.setPen(NThemeColor(NFluentColorKey::SurfaceStrokeColorDefault, d->_themeMode));
        painter.setBrush(NThemeColor(NFluentColorKey::LayerFillColorDefault, d->_themeMode));

        QRect baseRect = this->rect();
        baseRect.adjust(-1, 0, -1, 0);
        QPainterPath path;
        path.moveTo(baseRect.topLeft());
        path.lineTo(QPoint(baseRect.right() - 8, baseRect.y()));
        path.arcTo(QRectF(baseRect.right() - 16, baseRect.y(), 16, 16), 90, -90);
        path.lineTo(QPoint(baseRect.right(), baseRect.bottom() - 8));
        path.arcTo(QRectF(baseRect.right() - 16, baseRect.bottom() - 16, 16, 16), 0, -90);
        path.lineTo(baseRect.bottomLeft());
        path.closeSubpath();
        painter.drawPath(path);
        painter.restore();
    }
    QWidget::paintEvent(event);
}
