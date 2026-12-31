#include <functional>
#include <QAccessible>
#include <QAction>
#include <QProxyStyle>
#include <QAbstractItemModelTester>
#include <QElapsedTimer>
#include <QLabel>
#include <QListView>
#include <QPointer>
#include <QPainter>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QScopeGuard>
#include <QScopedPointer>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QSignalSpy>
#include <QTest>
#include <QTreeView>
#include <QHBoxLayout>
#include <QtNativeUI/NToolButton.h>
#include <QtNativeUI/NAutoSuggestBox.h>
#include <QtNativeUI/NMenu.h>
#include <QtNativeUI/NNavigationBar.h>
#include <QtNativeUI/NNavigationRouter.h>
#include <QtNativeUI/NNavigationView.h>
#include <QtNativeUI/NPageComponent.h>
#include <QtNativeUI/NStackedWidget.h>
#include <QtNativeUI/NLineEdit.h>
#include <QtNativeUI/NScrollBar.h>
#include <QtNativeUI/NTheme.h>

namespace {
std::function<void(QAccessibleEvent*)> accessibilityObserver;
void captureNavigationAccessibilityEvent(QAccessibleEvent* event) {
    if (accessibilityObserver) accessibilityObserver(event);
}
constexpr auto icon = NRegularIconType::Home16Regular;
QString key(QWidget* page) { return page->property("NPageKey").toString(); }
QRectF indicatorBounds(QWidget* indicator) {
    const auto image = indicator->grab().toImage();
    const auto accent = nTheme->isDarkMode() ? nTheme->accentColor().dark() : nTheme->accentColor().light();
    QRect pixels;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const auto color = image.pixelColor(x, y);
            if (color.alpha() > 200 && qAbs(color.red() - accent.red()) < 4
                && qAbs(color.green() - accent.green()) < 4 && qAbs(color.blue() - accent.blue()) < 4)
                pixels |= QRect(x, y, 1, 1);
        }
    const qreal dpr = image.devicePixelRatio();
    return QRectF(pixels.x() / dpr, pixels.y() / dpr, pixels.width() / dpr, pixels.height() / dpr);
}
void configure(NNavigationView& view) {
    view.setPageTransitionType(NNavigationType::NoTransition);
    view.setDisplayMode(NNavigationType::Maximal);
    view.resize(900, 600);
}
class GuardedPage : public NPageComponent {
  public:
    bool enterAllowed{true}, leaveAllowed{true};
    int enters{0}, leaves{0}, leaveChecks{0};
    bool beforeRouteEnter(const QVariantMap&) override { return enterAllowed; }
    bool beforeRouteLeave(QVariantMap&) override { ++leaveChecks; return leaveAllowed; }
    void onRouteEnter(const QVariantMap&) override { ++enters; }
    void onRouteLeave(QVariantMap&) override { ++leaves; }
};

class ColorPage : public QWidget {
  public:
    QColor color;
    QRect mark;
    int paints{0};
    ColorPage(QColor color, QRect mark) : color(color), mark(mark) {}
    void paintEvent(QPaintEvent*) override {
        ++paints;
        QPainter painter(this);
        painter.fillRect(mark, color);
    }
};

QPropertyAnimation* transitionAnimation(QWidget& widget) {
    for (auto* animation : widget.findChildren<QPropertyAnimation*>())
        if (animation->propertyName() == "progress") return animation;
    return nullptr;
}

int colorPixels(const QImage& image, QColor color) {
    int count = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (color == Qt::red ? pixel.red() > pixel.blue() + 40 && pixel.red() > pixel.green() + 40
                                 : pixel.blue() > pixel.red() + 40 && pixel.blue() > pixel.green() + 40)
                ++count;
        }
    return count;
}

QImage navigationRow(QTreeView* tree, const QModelIndex& index) {
    QImage image(280, 40, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setFont(tree->font());
    QStyleOptionViewItem option;
    option.initFrom(tree);
    option.index = index;
    option.rect = image.rect();
    option.state = QStyle::State_Enabled;
    tree->style()->drawControl(QStyle::CE_ItemViewItem, &option, &painter, tree);
    return image;
}

// The colored witnesses detect overlap in the composited viewport, including
// transparent snapshots whose source coordinates differ at high DPI.
class GroupFrameDelegate : public QStyledItemDelegate {
  public:
    QPersistentModelIndex group, following;
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override {
        QStyledItemDelegate::paint(painter, option, index);
        auto ancestor = index.parent();
        while (ancestor.isValid() && ancestor != group) ancestor = ancestor.parent();
        if (ancestor == group)
            painter->fillRect(QRect(option.rect.right() - 35, option.rect.top() + 12, 8, 16), Qt::red);
        if (index == following)
            painter->fillRect(QRect(option.rect.right() - 20, option.rect.top() + 12, 8, 16), Qt::blue);
    }
};
}

class TestNNavigation : public QObject {
    Q_OBJECT
  private slots:
    void managedRouterCannotBypassNodes();
    void navigationFocusVisuals_data();
    void navigationFocusVisuals();
    void accessibleNavigation_data();
    void accessibleNavigation();
    void accessibleTreeHitTesting();
    void accessibleFooterHitTesting();
    void accessibleTopRolesAndActions();
    void animationPolicyControlsAllTransitions();
    void animationPolicyInterruptions_data();
    void animationPolicyInterruptions();
    void styleDisablesNavigationMotion();
    void accessibleNavigationStructure();
    void accessibleRootPresentationChanges();
    void accessibleCollapseClosesNestedMenu_data();
    void accessibleCollapseClosesNestedMenu();
    void accessibleEventsUseLogicalItems_data();
    void accessibleEventsUseLogicalItems();
    void accessibleSelectionAndLifetime_data();
    void accessibleSelectionAndLifetime();
    void callbacksCanDestroyNavigation();
    void publicCallbacksCanDestroyNavigation_data();
    void publicCallbacksCanDestroyNavigation();
    void pageSnapshotInvalidation_data();
    void pageSnapshotInvalidation();
    void repeatedCreationReleasesAccessibility();
    void embeddedNavigationReleasesPopup();
    void navigationDependenciesReleaseStyles();
    void animationPolicyControlsPopupMenus_data();
    void animationPolicyControlsPopupMenus();
    void targetOnlyTransitionsSkipSourceCapture_data();
    void targetOnlyTransitionsSkipSourceCapture();
    void samePageRequestSkipsOnlyIdleRepaints();
    void detachedPageCannotNavigateOtherInstances();
    void componentRoutingUsesPageOwnership();
    void routerRejectsSharedPageObjects();
    void unregisteredPageCannotRemoveNewRegistration();
    void removingPagesPreservesInterleavedHistory();
    void routeChangedIncludesBack();
    void parameterChangePreservesRunningTransition();
    void routingResultsAreConsistent_data();
    void routingResultsAreConsistent();
    void componentBindingEndsWithRouter();
    void lifecycleInvalidationReturnsObjectInvalid_data();
    void lifecycleInvalidationReturnsObjectInvalid();
    void unregisterRouteClearsIndicators_data();
    void unregisterRouteClearsIndicators();
    void repeatedUserInvocationPreservesParams_data();
    void repeatedUserInvocationPreservesParams();
    void panePositionAndDisplayModeAreIndependent();
    void topIndicatorMovesAndRetargets_data();
    void topIndicatorMovesAndRetargets();
    void topIndicatorFollowsLayoutAndLifetime();
    void navigationIndicatorsShareMotion_data();
    void navigationIndicatorsShareMotion();
    void topModeLayoutAndRouting();
    void topModeGroupsAndActions();
    void topModeOverflowAndMutations();
    void topRefreshKeepsLiveButtons();
    void topModeHeaderSearchAndLifetime();
    void topModeEmptyGroupAndCallback();
    void standaloneTopBarAndKeyboard();
    void topFontAndOverflowFocus();
    void configurablePaneWidths();
    void paneAnimationSeparatesIconsAndText();
    void adaptiveThresholds();
    void wideCompactPaneKeepsCompactBehavior();
    void narrowPanePaintsIndicators_data();
    void narrowPanePaintsIndicators();
    void backButtonHistoryAndGuards();
    void backButtonPaneModes();
    void backShortcutIsScoped();
    void standaloneBarBackButton();
    void actionNodesDoNotNavigate();
    void actionOnlyCompactMenu();
    void actionNodeStateAndLifetime();
    void expanderPageActivation();
    void expanderPageGuardsAndLifetime();
    void expanderPageCompactMenu();
    void instanceIsolationAndPlainPages();
    void guardsAndLifecycle();
    void mouseActivationHonorsGuards();
    void rejectedInitialPage();
    void destructionWhileAnimating();
    void parentRowsTrackSiblingChanges();
    void subtreeRemovalAndPersistentIndexes();
    void footerKeyLookupDuringModelSignals();
    void footerMutationAndActions();
    void cappedKeyPointsPreserveCounts();
    void keyPointsNotifyBeforeNodeRemoval();
    void pageDestructionAndDuplicateRegistration();
    void minimalAndCompactPane();
    void interruptedTransitions_data();
    void interruptedTransitions();
    void compactMenuAndKeyboard();
    void footerPaintsTitleOnce_data();
    void footerPaintsTitleOnce();
    void scaleFramesDoNotOverlap();
    void paneAndContentMoveTogether();
    void transitionFramesAndResize_data();
    void transitionFramesAndResize();
    void rippleKeepsUnrevealedCorners();
    void expandedGroupNavigationKeepsRowsVisible_data();
    void expandedGroupNavigationKeepsRowsVisible();
    void expanderToggleKeepsChildPaint();
    void groupAnimationFramesDoNotOverlap_data();
    void groupAnimationFramesDoNotOverlap();
    void groupAnimationInvalidation_data();
    void groupAnimationInvalidation();
    void moveRowsPreservesPagesAndIndexes();
    void moveNodeValidatesTargets();
    void moveSubtreePreservesStateAndOwnership();
    void moveFooterPreservesSelectionAndVisibility();
    void footerLayoutSyncsRowsBeyondHeightLimit();
    void moveNodeRefreshesCompactMenu();
    void moveExpandedGroupAcrossCompactMode();
    void decorativeNodesDoNotNavigate();
    void accessibleTreeSelectionFollowsLogicalOrder();
    void accessibleFooterSelectionFollowsLogicalOrder();
    void decorativeNodeStateAndStructure();
    void decorativeNodesInCompactMenu();
    void decorativeNodePainting_data();
    void decorativeNodePainting();
    void standaloneStackDestructionWhileAnimating();
    void invocationIsDistinctFromSelection();
    void nodeTitleUpdatesPresentation();
    void disabledGroupBlocksUserNavigation();
    void hiddenNodesKeepRouteAndCollapseState();
    void liveSearchFollowsNodeState();
    void compactMenuFollowsNodeMutations();
    void footerVisibilityAndInvocationLifetime();
    void disabledFooterUsesDisabledText_data();
    void disabledFooterUsesDisabledText();
};

void TestNNavigation::managedRouterCannotBypassNodes() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QWidget external;
    QVERIFY(!view.router()->registerPage("external", &external));
    QCOMPARE(view.navigateTo("external"), NNavigationRouterType::PageNotFound);
    view.router()->unregisterPage(key(home));
    QVERIFY(view.router()->containsPage(key(home)));
    QCOMPARE(view.currentWidget(), home);
    view.removeNavigationNode(key(home));
    QVERIFY(view.currentRouteKey().isEmpty());
    QVERIFY(!view.currentWidget());
    NNavigationRouter standalone;
    QVERIFY(standalone.registerPage("external", &external));
    QCOMPARE(standalone.navigateTo("external"), NNavigationRouterType::Success);
    standalone.unregisterPage("external");
    QVERIFY(!standalone.containsPage("external"));
}

void TestNNavigation::navigationFocusVisuals_data() {
    QTest::addColumn<bool>("footer");
    QTest::addColumn<bool>("dark");
    for (bool footer : {false, true}) for (bool dark : {false, true})
        QTest::newRow(qPrintable(QString("%1-%2").arg(footer ? "footer" : "tree", dark ? "dark" : "light"))) << footer << dark;
}

void TestNNavigation::navigationFocusVisuals() {
    QFETCH(bool, footer); QFETCH(bool, dark);
    const auto original = nTheme->themeMode();
    const auto restore = qScopeGuard([original] { nTheme->setThemeMode(original); });
    nTheme->setThemeMode(dark ? NThemeType::Dark : NThemeType::Light);
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    view.addPageNode("Reports", new QWidget, icon);
    QString action;
    view.addFooterNode("Action", action, 0, icon);
    view.show();
    QTest::qWait(20);
    auto* items = footer
        ? static_cast<QAbstractItemView*>(view.findChild<QListView*>("navigationFooterView"))
        : static_cast<QAbstractItemView*>(view.findChild<QTreeView*>());
    const auto index = items->model()->index(footer ? 0 : 1, 0);
    const auto row = items->visualRect(index);
    auto draw = [&](bool focus) {
        QImage image(row.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image); painter.setFont(items->font()); painter.translate(-row.topLeft());
        QStyleOptionViewItem option;
        option.initFrom(items); option.index = index; option.rect = row;
        option.state = QStyle::State_Enabled | QStyle::State_Active;
        if (focus) option.state |= QStyle::State_HasFocus | QStyle::State_KeyboardFocusChange;
        if (footer) items->itemDelegate()->paint(&painter, option, index);
        else items->style()->drawControl(QStyle::CE_ItemViewItem, &option, &painter, items);
        return image;
    };
    QVERIFY(draw(false) != draw(true));
}

void TestNNavigation::accessibleNavigation_data() {
    QTest::addColumn<bool>("footer");
    QTest::newRow("tree") << false;
    QTest::newRow("footer") << true;
}

void TestNNavigation::accessibleNavigation() {
    QFETCH(bool, footer);
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    auto* guarded = new GuardedPage;
    view.addPageNode("Home", home, icon);
    QString target;
    if (footer) view.addFooterNode("Target", guarded, target, 0, icon);
    else { view.addPageNode("Target", guarded, icon); target = key(guarded); }
    view.show();
    QTest::qWait(20);
    QWidget* surface = footer ? static_cast<QWidget*>(view.findChild<QListView*>("navigationFooterView"))
                              : static_cast<QWidget*>(view.findChild<QTreeView*>());
    auto* root = QAccessible::queryAccessibleInterface(surface);
    QVERIFY(root);
    QAccessibleInterface* item = nullptr;
    for (int i = 0; i < root->childCount(); ++i)
        if (root->child(i) && root->child(i)->text(QAccessible::Name) == "Target") item = root->child(i);
    QVERIFY(item && item->actionInterface());
    QVERIFY(item->actionInterface()->actionNames().contains(QAccessibleActionInterface::pressAction()));
    guarded->enterAllowed = false;
    item->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(view.currentWidget(), home);
    QVERIFY(!item->state().selected);
    guarded->enterAllowed = true;
    item->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(view.currentWidget(), guarded);
    QVERIFY(item->state().selected);
    QVERIFY(view.setNodeEnabled(target, false));
    QVERIFY(item->state().disabled);
    QVERIFY(item->actionInterface()->actionNames().isEmpty());
}

void TestNNavigation::accessibleTreeHitTesting() {
    NNavigationView view;
    configure(view);
    view.setAnimationEnabled(false);
    QString hidden, group, nested;
    view.addActionNode("Hidden", hidden, icon);
    view.setNodeVisible(hidden, false);
    view.addExpanderNode("Group", group, icon);
    view.addActionNode("Nested", nested, group, icon);
    view.setNodeEnabled(nested, false);
    for (int i = 0; i < 40; ++i) {
        QString key;
        view.addActionNode(QString::number(i), key, icon);
    }
    view.show();
    view.expandNavigationNode(group);
    QTest::qWait(20);
    auto* tree = view.findChild<QTreeView*>();
    QVERIFY(tree);
    auto* root = QAccessible::queryAccessibleInterface(tree);
    QVERIFY(root);
    QCOMPARE(root->childCount(), 42);
    auto hit = [root](QPoint p) { return root->childAt(p.x(), p.y()); };
    auto* item = root->child(1);
    QVERIFY(item);
    QCOMPARE(item->text(QAccessible::Name), QStringLiteral("Nested"));
    QVERIFY(item->state().disabled);
    QVERIFY(!item->rect().isEmpty());
    QCOMPARE(hit(item->rect().center()), item);
    QVERIFY(!hit(tree->viewport()->mapToGlobal(QPoint(-1, 0))));

    view.collapseNavigationNode(group);
    tree->scrollToBottom();
    QTRY_COMPARE(root->childCount(), 41);
    auto* last = root->child(40);
    QVERIFY(last);
    QTRY_VERIFY(!last->rect().isEmpty());
    QCOMPARE(hit(last->rect().center()), last);
    const auto point = last->rect().center();
    view.hide();
    QVERIFY(!hit(point));
}

void TestNNavigation::accessibleFooterHitTesting() {
    NNavigationBar bar;
    bar.setAnimationEnabled(false);
    bar.resize(380, 600);
    QStringList keys;
    for (int i = 0; i < 12; ++i) {
        QString key;
        bar.addFooterNode(QString::number(i), key, 0, icon);
        keys.append(key);
    }
    bar.setNodeVisible(keys.first(), false);
    bar.setNodeEnabled(keys.at(1), false);
    bar.show();
    auto* footer = bar.findChild<QListView*>("navigationFooterView");
    QVERIFY(footer);
    auto* root = QAccessible::queryAccessibleInterface(footer);
    QVERIFY(root);
    QCOMPARE(root->childCount(), 11);
    auto hit = [root](QPoint p) { return root->childAt(p.x(), p.y()); };
    auto* first = root->child(0);
    QVERIFY(first);
    QCOMPARE(first->text(QAccessible::Name), QStringLiteral("1"));
    QVERIFY(first->state().disabled);
    QTRY_VERIFY(!first->rect().isEmpty());
    QCOMPARE(hit(first->rect().topLeft()), first);
    QCOMPARE(hit(first->rect().bottomRight()), first);
    QVERIFY(!hit(footer->viewport()->mapToGlobal(QPoint(-5, 0))));

    bar.setLayoutDirection(Qt::RightToLeft);
    footer->scrollToBottom();
    auto* last = root->child(10);
    QVERIFY(last);
    QTRY_VERIFY(!last->rect().isEmpty());
    QCOMPARE(hit(last->rect().center()), last);
    QCOMPARE(bar.moveNavigationNode(keys.last(), 0), NNavigationType::Success);
    footer->scrollToTop();
    first = root->child(0);
    QVERIFY(first);
    QCOMPARE(first->text(QAccessible::Name), QStringLiteral("11"));
    QTRY_VERIFY(!first->rect().isEmpty());
    const auto point = first->rect().center();
    QCOMPARE(hit(point), first);
    bar.hide();
    QVERIFY(!hit(point));
}

void TestNNavigation::accessibleTopRolesAndActions() {
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group, action, header, separator;
    view.addExpanderNode("Group", group, icon);
    auto* child = new QWidget;
    view.addPageNode("Child", child, group, icon);
    view.addActionNode("Refresh", action, icon);
    view.addHeaderNode("Section", header);
    view.addSeparatorNode(separator);
    view.setPanePosition(NNavigationType::TopPane);
    view.show(); QTest::qWait(20);
    auto accessible = [&](const QString& key) {
        return QAccessible::queryAccessibleInterface(view.findChild<QWidget*>("topNavigationItem_" + key));
    };
    QCOMPARE(accessible(header)->role(), QAccessible::Heading);
    QCOMPARE(accessible(separator)->role(), QAccessible::Separator);
    QVERIFY(!accessible(header)->state().disabled);
    QVERIFY(!accessible(header)->state().focusable);
    QCOMPARE(accessible(action)->role(), QAccessible::Button);
    QVERIFY(!accessible(action)->state().checkable);
    auto* groupItem = accessible(group);
    QVERIFY(groupItem->state().hasPopup);
    QVERIFY(groupItem->state().expandable);
    groupItem->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QVERIFY(groupItem->state().expanded);
    menu->close();
    view.navigateTo(key(child));
    QVERIFY(groupItem->state().selected);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    accessible(action)->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(view.currentWidget(), child);
}

void TestNNavigation::animationPolicyControlsAllTransitions() {
    NNavigationView view;
    configure(view);
    view.setPageTransitionType(NNavigationType::ScaleTransition);
    auto* home = new QWidget;
    auto* other = new QWidget;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Other", other, icon);
    QString group;
    view.addExpanderNode("Group", group, icon);
    view.addPageNode("Child", new QWidget, group, icon);
    view.show(); QTest::qWait(20);
    QVERIFY(view.setProperty("animationEnabled", false));
    view.navigateTo(key(other));
    QVERIFY(other->isVisible());
    view.expandNavigationNode(group);
    view.setDisplayMode(NNavigationType::Compact);
    auto* bar = view.findChild<NNavigationBar*>();
    QCOMPARE(bar->width(), view.compactPaneWidth());
    view.setPaneOpen(true);
    QCOMPARE(bar->width(), view.expandedPaneWidth());
    for (auto* animation : view.findChildren<QAbstractAnimation*>()) {
        auto* property = qobject_cast<QPropertyAnimation*>(animation);
        const auto name = property ? property->propertyName() : QByteArray();
        if (animation->objectName() == "selectionIndicatorAnimation" || name == "pRotate"
            || name == "pPaneAnimatedWidth" || name == "pNavigationViewWidth"
            || (name == "progress" && animation->parent()->inherits("NNavigationAnimationManager"))
            || animation->parent()->inherits("NNavigationTreeView"))
            QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    }
    QVERIFY(view.setProperty("animationEnabled", true));
    view.navigateTo(key(home));
    QVERIFY(!home->isVisible());
    QVERIFY(view.setProperty("animationEnabled", false));
    QVERIFY(home->isVisible());
    auto* pageAnimation = transitionAnimation(*view.findChild<NStackedWidget*>());
    QCOMPARE(pageAnimation->state(), QAbstractAnimation::Stopped);
}

void TestNNavigation::animationPolicyInterruptions_data() {
    QTest::addColumn<int>("surface");
    QTest::newRow("left") << 0;
    QTest::newRow("footer") << 1;
    QTest::newRow("top") << 2;
    QTest::newRow("group") << 3;
    QTest::newRow("pane") << 4;
}

void TestNNavigation::animationPolicyInterruptions() {
    QFETCH(int, surface);
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* first = new QWidget;
    auto* second = new QWidget;
    if (surface == 1) {
        QString a, b;
        view.addFooterNode("First", first, a, 0, icon);
        view.addFooterNode("Second", second, b, 0, icon);
    } else {
        view.addPageNode("First", first, icon);
        view.addPageNode("Second", second, icon);
    }
    QString group;
    view.addExpanderNode("Group", group, icon);
    view.addPageNode("Child", new QWidget, group, icon);
    if (surface == 2) view.setPanePosition(NNavigationType::TopPane);
    view.show(); QTest::qWait(20);
    if (surface < 3) view.navigateTo(key(second));
    else if (surface == 3) view.expandNavigationNode(group);
    else view.setDisplayMode(NNavigationType::Compact);
    QAbstractAnimation* running = nullptr;
    for (auto* animation : view.findChildren<QAbstractAnimation*>()) {
        if (animation->state() == QAbstractAnimation::Running &&
            (animation->objectName() == "selectionIndicatorAnimation"
                || animation->parent()->inherits("NNavigationTreeView")
                || animation->parent()->inherits("NNavigationBarPrivate"))) running = animation;
    }
    if (surface == 4) {
        QTest::qWait(60);
        const int width = view.findChild<NNavigationBar*>()->width();
        QVERIFY(width > view.compactPaneWidth() && width < view.expandedPaneWidth());
    } else {
        QVERIFY(running);
        running->setCurrentTime(running->duration() / 3);
    }
    QSignalSpy changed(&view, &NNavigationView::animationEnabledChanged);
    view.setAnimationEnabled(false);
    if (running) QCOMPARE(running->state(), QAbstractAnimation::Stopped);
    QCOMPARE(changed.size(), 1);
    view.setAnimationEnabled(false);
    QCOMPARE(changed.size(), 1);
    if (surface == 4) QCOMPARE(view.findChild<NNavigationBar*>()->width(), view.compactPaneWidth());
    if (surface == 3) QVERIFY(view.getNavigationNodeIsExpanded(group));
}

void TestNNavigation::styleDisablesNavigationMotion() {
    class NoMotionStyle : public QProxyStyle {
      public:
        int styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget, QStyleHintReturn* data) const override {
            return hint == QStyle::SH_Widget_Animation_Duration ? 0 : QProxyStyle::styleHint(hint, option, widget, data);
        }
    };
    NNavigationView view;
    configure(view);
    auto* first = new QWidget;
    auto* second = new QWidget;
    view.addPageNode("First", first, icon);
    view.addPageNode("Second", second, icon);
    QString group;
    view.addExpanderNode("Group", group, icon);
    view.addPageNode("Child", new QWidget, group, icon);
    view.show(); QTest::qWait(20);
    view.setPageTransitionType(NNavigationType::ScaleTransition);
    view.navigateTo(key(second));
    view.expandNavigationNode(group);
    auto* policy = new NoMotionStyle;
    policy->setParent(&view);
    view.setStyle(policy);
    QVERIFY(second->isVisible());
    auto* tree = view.findChild<QTreeView*>();
    for (auto* animation : tree->findChildren<QAbstractAnimation*>())
        if (animation->parent() == tree || animation->objectName() == "selectionIndicatorAnimation")
            QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    view.setDisplayMode(NNavigationType::Compact);
    QCOMPARE(view.findChild<NNavigationBar*>()->width(), view.compactPaneWidth());
    view.navigateTo(key(first));
    QVERIFY(first->isVisible());
    QVERIFY(view.isAnimationEnabled());
}

void TestNNavigation::accessibleNavigationStructure() {
    NNavigationView view;
    configure(view); view.setAnimationEnabled(false);
    view.addPageNode("Home", new QWidget, icon);
    QString group, header;
    view.addHeaderNode("Section", header);
    view.addExpanderNode("Group", group, icon);
    auto* child = new QWidget;
    view.addPageNode("Child", child, group, icon);
    view.show(); QTest::qWait(20);
    auto* tree = view.findChild<QTreeView*>();
    auto* root = QAccessible::queryAccessibleInterface(tree);
    auto find = [&](const QString& name) -> QAccessibleInterface* {
        for (int i = 0; i < root->childCount(); ++i)
            if (root->child(i)->text(QAccessible::Name) == name) return root->child(i);
        return nullptr;
    };
    QCOMPARE(root->childCount(), 3);
    QCOMPARE(find("Section")->role(), QAccessible::Heading);
    auto* item = find("Group");
    QVERIFY(item->state().collapsed);
    item->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    QVERIFY(item->state().expanded);
    QCOMPARE(root->childCount(), 4);
    auto* target = find("Child");
    target->actionInterface()->doAction(QAccessibleActionInterface::setFocusAction());
    QCOMPARE(root->focusChild(), target);
    QVERIFY(target->state().focused);
    QVERIFY(!target->state().selected);
    target->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QCOMPARE(view.currentWidget(), child);
    QVERIFY(target->state().selected);
    view.setNodeTitle(key(child), "Renamed");
    QVERIFY(find("Renamed"));
    view.setNodeVisible(key(child), false);
    QCOMPARE(root->childCount(), 3);
    view.setNodeVisible(key(child), true);
    view.setDisplayMode(NNavigationType::Compact);
    QCOMPARE(root->childCount(), 2);
    item = find("Group");
    QVERIFY(item->state().hasPopup);
    item->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    QVERIFY(QApplication::activePopupWidget());
    QVERIFY(item->state().expanded);
    item->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    QVERIFY(!item->state().expanded);
    view.removeNavigationNode(group);
    QCOMPARE(root->childCount(), 1);
}

void TestNNavigation::accessibleRootPresentationChanges() {
    NNavigationBar bar;
    bar.setAnimationEnabled(false);
    QString first, second, third;
    bar.addActionNode("First", first, icon);
    bar.addActionNode("Second", second, icon);
    bar.addActionNode("Third", third, icon);
    auto* tree = bar.findChild<QTreeView*>();
    QVERIFY(tree);
    auto* root = QAccessible::queryAccessibleInterface(tree);
    QVERIFY(root);
    QCOMPARE(root->childCount(), 3);
    bar.setNodeTitle(second, "Updated");
    bar.setNodeEnabled(second, false);
    QCOMPARE(root->child(1)->text(QAccessible::Name), QStringLiteral("Updated"));
    QVERIFY(root->child(1)->state().disabled);
    // A second change may arrive before a query consumes the first.
    bar.setNodeVisible(first, false);
    bar.setNodeTitle(third, "Last");
    QCOMPARE(root->childCount(), 2);
    QCOMPARE(root->child(0)->text(QAccessible::Name), QStringLiteral("Updated"));
    QCOMPARE(root->child(1)->text(QAccessible::Name), QStringLiteral("Last"));
    bar.setNodeVisible(first, true);
    QCOMPARE(root->childCount(), 3);
    QVERIFY(tree->model()->moveRow({}, 2, {}, 0));
    QCOMPARE(root->child(0)->text(QAccessible::Name), QStringLiteral("Last"));
    QCOMPARE(root->child(1)->text(QAccessible::Name), QStringLiteral("First"));
    QCOMPARE(root->child(2)->text(QAccessible::Name), QStringLiteral("Updated"));
}

void TestNNavigation::accessibleCollapseClosesNestedMenu_data() {
    QTest::addColumn<bool>("top");
    QTest::newRow("compact") << false;
    QTest::newRow("top") << true;
}

void TestNNavigation::accessibleCollapseClosesNestedMenu() {
    QFETCH(bool, top);
    NNavigationView view;
    configure(view); view.setAnimationEnabled(false); view.setSearchVisible(false);
    view.addPageNode("Home", new QWidget, icon);
    QString group, nested;
    view.addExpanderNode("Group", group, icon);
    view.addExpanderNode("Nested", nested, group, icon);
    view.addPageNode("Child", new QWidget, nested, icon);
    if (top) view.setPanePosition(NNavigationType::TopPane);
    else view.setDisplayMode(NNavigationType::Compact);
    view.show(); QTest::qWait(20);
    auto* item = top
        ? QAccessible::queryAccessibleInterface(view.findChild<QWidget*>("topNavigationItem_" + group))
        : QAccessible::queryAccessibleInterface(view.findChild<QTreeView*>())->child(1);
    item->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    auto* submenu = menu->actions().first()->menu();
    QVERIFY(submenu);
    menu->setActiveAction(menu->actions().first());
    QTest::keyClick(menu, Qt::Key_Right);
    QTRY_COMPARE(QApplication::activePopupWidget(), submenu);
    QVERIFY(item->state().expanded);
    item->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    QVERIFY(!menu->isVisible());
    QVERIFY(!submenu->isVisible());
    QVERIFY(!item->state().expanded);
}

void TestNNavigation::accessibleEventsUseLogicalItems_data() {
    QTest::addColumn<bool>("footer");
    QTest::newRow("tree") << false;
    QTest::newRow("footer") << true;
}

void TestNNavigation::accessibleEventsUseLogicalItems() {
    QFETCH(bool, footer);
    const bool wasActive = QAccessible::isActive();
    const auto previous = QAccessible::installUpdateHandler(captureNavigationAccessibilityEvent);
    const auto restore = qScopeGuard([=] {
        accessibilityObserver = {};
        QAccessible::installUpdateHandler(previous);
        QAccessible::setActive(wasActive);
    });
    QAccessible::setActive(true);
    NNavigationView view;
    configure(view); view.setAnimationEnabled(false);
    auto* first = new QWidget;
    auto* target = new QWidget;
    QString firstKey, targetKey;
    if (footer) {
        view.addFooterNode("First", first, firstKey, 0, icon);
        view.addFooterNode("Target", target, targetKey, 0, icon);
    } else {
        view.addPageNode("First", first, icon); firstKey = key(first);
        view.addPageNode("Target", target, icon); targetKey = key(target);
    }
    auto* items = footer ? static_cast<QAbstractItemView*>(view.findChild<QListView*>("navigationFooterView"))
                        : static_cast<QAbstractItemView*>(view.findChild<QTreeView*>());
    auto* root = QAccessible::queryAccessibleInterface(items);
    QVERIFY(root);
    view.show(); QTest::qWait(20);
    int indexedEvents = 0;
    bool selection = false, focus = false;
    accessibilityObserver = [&, items](QAccessibleEvent* event) {
        if (event->object() == items && event->child() >= 0
            && (event->type() == QAccessible::Focus || event->type() == QAccessible::SelectionAdd
                || event->type() == QAccessible::SelectionRemove)) ++indexedEvents;
        if (event->type() == QAccessible::Selection || event->type() == QAccessible::Focus) {
            auto* interface = event->accessibleInterface();
            if (interface && interface->text(QAccessible::Name) == "Target") {
                selection |= event->type() == QAccessible::Selection;
                focus |= event->type() == QAccessible::Focus;
            }
        }
    };
    const auto clearObserver = qScopeGuard([] { accessibilityObserver = {}; });
    view.navigateTo(targetKey);
    items->setFocus(Qt::TabFocusReason);
    items->setCurrentIndex(items->model()->index(0, 0));
    items->setCurrentIndex(items->model()->index(1, 0));
    view.setNodeVisible(firstKey, false);
    view.navigateTo(targetKey, {{"id", 1}});
    QCOMPARE(indexedEvents, 0);
    QVERIFY(selection);
    QVERIFY(focus);
}

void TestNNavigation::accessibleSelectionAndLifetime_data() {
    QTest::addColumn<int>("surface");
    QTest::newRow("tree") << 0;
    QTest::newRow("footer") << 1;
    QTest::newRow("top") << 2;
}

void TestNNavigation::accessibleSelectionAndLifetime() {
    QFETCH(int, surface);
    QPointer<NNavigationView> view = new NNavigationView;
    configure(*view); view->setAnimationEnabled(false); view->setSearchVisible(false);
    view->addPageNode("Home", new QWidget, icon);
    auto* target = new QWidget;
    QString pageKey;
    if (surface == 1) view->addFooterNode("Target", target, pageKey, 0, icon);
    else { view->addPageNode("Target", target, icon); pageKey = key(target); }
    if (surface == 2) view->setPanePosition(NNavigationType::TopPane);
    view->show(); QTest::qWait(20);
    QWidget* owner = surface == 0 ? static_cast<QWidget*>(view->findChild<QTreeView*>())
        : surface == 1 ? static_cast<QWidget*>(view->findChild<QListView*>("navigationFooterView"))
        : view->findChild<QWidget*>("navigationTopItems");
    auto* root = QAccessible::queryAccessibleInterface(owner);
    QAccessibleInterface* item = nullptr;
    for (int i = 0; i < root->childCount(); ++i)
        if (root->child(i)->text(QAccessible::Name) == "Target") item = root->child(i);
    QVERIFY(item);
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    auto* selection = root->selectionInterface();
    QVERIFY(selection);
    QVERIFY(selection->select(item));
    QCOMPARE(view->currentWidget(), target);
    QCOMPARE(selection->selectedItemCount(), 1);
    QObject observer;
    connect(view, &NNavigationView::itemInvoked, &observer, [&] { delete view.data(); });
    QVERIFY(!selection->select(item));
#else
    item->actionInterface()->doAction(QAccessibleActionInterface::pressAction());
    delete view.data();
#endif
    QVERIFY(!view);
}

void TestNNavigation::callbacksCanDestroyNavigation() {
    QPointer<NNavigationView> view = new NNavigationView;
    configure(*view); view->setAnimationEnabled(false);
    view->setDisplayMode(NNavigationType::Compact);
    view->addPageNode("Home", new QWidget, icon);
    auto* target = new QWidget;
    view->addPageNode("Target", target, icon);
    view->show(); view->setPaneOpen(true);
    QObject observer;
    connect(view, &NNavigationView::paneOpenChanged, &observer, [&](bool open) { if (!open) delete view.data(); });
    QCOMPARE(view->navigateTo(key(target)), NNavigationRouterType::ObjectInvalid);
    QVERIFY(!view);

    view = new NNavigationView;
    configure(*view);
    QString group;
    view->addExpanderNode("Group", group, icon);
    view->addPageNode("One", new QWidget, group, icon);
    view->addPageNode("Two", new QWidget, group, icon);
    connect(view, &NNavigationView::navigationNodeRemoved, &observer, [&] { delete view.data(); });
    view->removeNavigationNode(group);
    QVERIFY(!view);
}

void TestNNavigation::publicCallbacksCanDestroyNavigation_data() {
    QTest::addColumn<int>("signal");
    QTest::newRow("invoked") << 0;
    QTest::newRow("selection") << 1;
    QTest::newRow("current") << 2;
    QTest::newRow("route") << 3;
    QTest::newRow("display") << 4;
    QTest::newRow("position") << 5;
    QTest::newRow("added") << 6;
    QTest::newRow("removed") << 7;
    QTest::newRow("search-invoked") << 8;
    QTest::newRow("search-route") << 9;
}

void TestNNavigation::publicCallbacksCanDestroyNavigation() {
    QFETCH(int, signal);
    QPointer<NNavigationView> view = new NNavigationView;
    configure(*view); view->setAnimationEnabled(false);
    view->addPageNode("Home", new QWidget, icon);
    auto* target = new QWidget;
    view->addPageNode("Target", target, icon);
    const auto targetKey = key(target);
    QObject observer;
    auto dispose = [&] { delete view.data(); };
    if (signal == 0 || signal == 8) connect(view, &NNavigationView::itemInvoked, &observer, dispose);
    if (signal == 1) connect(view, &NNavigationView::selectionChanged, &observer, dispose);
    if (signal == 2) connect(view, &NNavigationView::currentChanged, &observer, dispose);
    if (signal == 3 || signal == 9) connect(view, &NNavigationView::routeChanged, &observer, dispose);
    if (signal == 4) connect(view, &NNavigationView::displayModeChanged, &observer, dispose);
    if (signal == 5) connect(view, &NNavigationView::panePositionChanged, &observer, dispose);
    if (signal == 6) connect(view, &NNavigationView::navigationNodeAdded, &observer, dispose);
    if (signal == 7) connect(view, &NNavigationView::navigationNodeRemoved, &observer, dispose);
    if (signal >= 8) {
        view->show(); QTest::qWait(20);
        auto* query = view->findChild<NAutoSuggestBox*>();
        auto* input = query->findChild<NLineEdit*>();
        input->setFocus(); input->setText("Tar");
        auto* popup = view->findChild<QWidget*>("NAutoSuggestPopup");
        auto* results = popup->findChild<QListView*>();
        QTRY_COMPARE(results->model()->rowCount(), 1);
        emit results->pressed(results->model()->index(0, 0));
    } else if (signal == 0) {
        auto* tree = view->findChild<QTreeView*>();
        emit tree->clicked(tree->model()->index(1, 0));
    } else if (signal < 4) QCOMPARE(view->navigateTo(targetKey), NNavigationRouterType::ObjectInvalid);
    else if (signal == 4) view->setDisplayMode(NNavigationType::Compact);
    else if (signal == 5) view->setPanePosition(NNavigationType::TopPane);
    else if (signal == 6) view->addPageNode("Third", new QWidget, icon);
    else view->removeNavigationNode(targetKey);
    QVERIFY(!view);
}

void TestNNavigation::pageSnapshotInvalidation_data() {
    QTest::addColumn<int>("cause");
    QTest::newRow("theme") << 0;
    QTest::newRow("font") << 1;
    QTest::newRow("palette") << 2;
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    QTest::newRow("dpr") << 3;
#endif
}

void TestNNavigation::pageSnapshotInvalidation() {
    QFETCH(int, cause);
    const auto theme = nTheme->themeMode();
    const auto restore = qScopeGuard([theme] { nTheme->setThemeMode(theme); });
    NNavigationView view;
    configure(view);
    view.addPageNode("First", new QWidget, icon);
    auto* target = new QWidget;
    view.addPageNode("Target", target, icon);
    view.setPageTransitionType(NNavigationType::ScaleTransition);
    view.show(); QTest::qWait(20);
    view.navigateTo(key(target));
    QVERIFY(!target->isVisible());
    auto* stack = view.findChild<NStackedWidget*>();
    if (cause == 0) nTheme->setThemeMode(theme == NThemeType::Dark ? NThemeType::Light : NThemeType::Dark);
    else {
        auto type = cause == 1 ? QEvent::FontChange : QEvent::PaletteChange;
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        if (cause == 3) type = QEvent::DevicePixelRatioChange;
#endif
        QEvent change(type);
        QApplication::sendEvent(stack, &change);
    }
    QVERIFY(target->isVisible());
    QCOMPARE(transitionAnimation(*stack)->state(), QAbstractAnimation::Stopped);
    QCOMPARE(view.currentWidget(), target);
}

void TestNNavigation::repeatedCreationReleasesAccessibility() {
    for (int cycle = 0; cycle < 30; ++cycle) {
        auto* view = new NNavigationView;
        configure(*view);
        view->setSearchVisible(false);
        QPointer<NNavigationRouter> router = view->router();
        QPointer<QWidget> page = new QWidget;
        view->addPageNode("First", new QWidget, icon);
        view->addPageNode("Target", page, icon);
        QString footer;
        view->addFooterNode("Settings", new QWidget, footer, 0, icon);
        auto* surface = cycle % 3 == 0 ? static_cast<QWidget*>(view->findChild<QTreeView*>())
            : cycle % 3 == 1 ? static_cast<QWidget*>(view->findChild<QListView*>("navigationFooterView"))
            : view->findChild<QWidget*>("navigationTopItems");
        if (cycle % 3 == 2) view->setPanePosition(NNavigationType::TopPane);
        view->show(); QTest::qWait(1);
        auto* root = QAccessible::queryAccessibleInterface(surface);
        QVERIFY(root && root->childCount() > 0);
        const auto rootId = QAccessible::uniqueId(root);
        const auto childId = QAccessible::uniqueId(root->child(0));
        view->setPageTransitionType(NNavigationType::ScaleTransition);
        view->navigateTo(key(page));
        delete view;
        QVERIFY(!router && !page);
        QVERIFY(!QAccessible::accessibleInterface(rootId));
        QVERIFY(!QAccessible::accessibleInterface(childId));
    }
}

void TestNNavigation::embeddedNavigationReleasesPopup() {
    QWidget host;
    for (int cycle = 0; cycle < 10; ++cycle) {
        auto* view = new NNavigationView(&host);
        configure(*view);
        view->addPageNode("Page", new QWidget, icon);
        QPointer<QWidget> popup = host.findChild<QWidget*>("NAutoSuggestPopup");
        QVERIFY(popup);
        delete view;
        QVERIFY(!popup);
        QVERIFY(host.findChildren<QWidget*>().isEmpty());
    }
    auto* reorderedHost = new QWidget;
    QPointer<NNavigationView> child = new NNavigationView(reorderedHost);
    child->raise(); // The window-owned popup can be destroyed before the input.
    delete reorderedHost;
    QVERIFY(!child);
}

void TestNNavigation::navigationDependenciesReleaseStyles() {
    QPointer<QStyle> applicationStyle = QApplication::style();
    auto* scroll = new NScrollBar;
    QPointer<QStyle> scrollStyle = scroll->style();
    QVERIFY(scrollStyle && scrollStyle != applicationStyle);
    delete scroll;
    QVERIFY2(!scrollStyle, "The scroll bar must release its private style");
    QVERIFY(applicationStyle);
    QCOMPARE(QApplication::style(), applicationStyle.data());

    auto* input = new NLineEdit;
    QPointer<QStyle> inputStyle = input->findChild<QStyle*>();
    QVERIFY2(inputStyle, "The line edit must own its private style");
    delete input;
    QVERIFY(!inputStyle);
    QVERIFY(applicationStyle);

    auto* menu = new NMenu;
    QPointer<QStyle> menuStyle = menu->style();
    delete menu;
    QVERIFY(!menuStyle);
    QVERIFY(applicationStyle);
}

void TestNNavigation::animationPolicyControlsPopupMenus_data() {
    QTest::addColumn<bool>("top");
    QTest::newRow("compact") << false;
    QTest::newRow("top") << true;
}

void TestNNavigation::animationPolicyControlsPopupMenus() {
    QFETCH(bool, top);
    NNavigationView view;
    configure(view); view.setAnimationEnabled(false); view.setSearchVisible(false);
    QString group;
    view.addExpanderNode("Group", group, icon);
    view.addPageNode("Child", new QWidget, group, icon);
    if (top) view.setPanePosition(NNavigationType::TopPane);
    else view.setDisplayMode(NNavigationType::Compact);
    view.show(); QTest::qWait(20);
    auto* item = top
        ? QAccessible::queryAccessibleInterface(view.findChild<QWidget*>("topNavigationItem_" + group))
        : QAccessible::queryAccessibleInterface(view.findChild<QTreeView*>())->child(0);
    item->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QVERIFY(!menu->dropDownAnimation());
    menu->close();
    view.setAnimationEnabled(true);
    item->actionInterface()->doAction(QAccessibleActionInterface::showMenuAction());
    menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu && menu->dropDownAnimation());
    view.setAnimationEnabled(false);
    QVERIFY(menu->isVisible());
    QVERIFY(!menu->dropDownAnimation());
    QCOMPARE(menu->windowOpacity(), 1.0);
    menu->close();
}

void TestNNavigation::samePageRequestSkipsOnlyIdleRepaints() {
    NStackedWidget stack;
    auto* first = new ColorPage(Qt::red, QRect(10, 10, 50, 50));
    stack.addWidget(first);
    stack.addWidget(new QWidget);
    stack.show();
    QTRY_VERIFY(first->paints > 0);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::UpdateRequest);
    const int paints = first->paints;
    stack.doPageSwitch(NNavigationType::RippleTransition, 0, false, 300);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::UpdateRequest);
    QCOMPARE(first->paints, paints);

    auto* animation = transitionAnimation(stack);
    QVERIFY(animation);
    const auto connection = connect(&stack, &QStackedWidget::currentChanged, &stack, [&](int index) {
        stack.doPageSwitch(NNavigationType::NoTransition, index, false, 0);
    });
    stack.doPageSwitch(NNavigationType::ScaleTransition, 1, false, 300);
    QCOMPARE(stack.currentIndex(), 1);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QVERIFY(stack.currentWidget()->isVisible());
    disconnect(connection);

    stack.doPageSwitch(NNavigationType::BlurTransition, 0, true, 300);
    animation->pause();
    QVERIFY(!first->isVisible());
    stack.doPageSwitch(NNavigationType::NoTransition, 0, true, 0);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QVERIFY(first->isVisible());
    QVERIFY(!stack.graphicsEffect());
}

void TestNNavigation::targetOnlyTransitionsSkipSourceCapture_data() {
    QTest::addColumn<int>("type");
    QTest::newRow("no-transition") << int(NNavigationType::NoTransition);
    QTest::newRow("popup") << int(NNavigationType::PopupTransition);
    QTest::newRow("blur") << int(NNavigationType::BlurTransition);
}

void TestNNavigation::targetOnlyTransitionsSkipSourceCapture() {
    QFETCH(int, type);
    class PaintCounter : public NStackedWidget {
      public:
        int paints{0};
        void paintEvent(QPaintEvent* event) override { ++paints; NStackedWidget::paintEvent(event); }
    } stack;
    stack.resize(500, 400);
    for (int i = 0; i < 3; ++i) stack.addWidget(new QWidget);
    stack.show(); QTest::qWait(20);
    stack.doPageSwitch(NNavigationType::ScaleTransition, 1, false, 1000);
    transitionAnimation(stack)->pause();
    transitionAnimation(stack)->setCurrentTime(200);
    const int paints = stack.paints;
    stack.doPageSwitch(static_cast<NNavigationType::PageTransitionType>(type), type ? 2 : 1, false, type ? 1000 : 0);
    QCOMPARE(stack.paints, paints);
    QCOMPARE(stack.currentIndex(), type ? 2 : 1);
}

void TestNNavigation::detachedPageCannotNavigateOtherInstances() {
    NNavigationView view;
    configure(view);
    auto* first = new QWidget;
    auto* second = new QWidget;
    view.addPageNode("First", first, icon);
    view.addPageNode("Second", second, icon);
    NPageComponent detached;
    QCOMPARE(detached.navigateTo(key(second)), NNavigationRouterType::ObjectInvalid);
    QCOMPARE(view.currentWidget(), first);
    view.navigateTo(key(second));
    QCOMPARE(detached.navigateBack(), NNavigationRouterType::ObjectInvalid);
    QCOMPARE(detached.replaceRoute(key(first)), NNavigationRouterType::ObjectInvalid);
    QVERIFY(!detached.router());
    QCOMPARE(view.currentWidget(), second);
    QCOMPARE(view.historyCount(), 1);
}

void TestNNavigation::componentRoutingUsesPageOwnership() {
    NNavigationRouter first, second;
    NPageComponent firstHome, firstNext, secondHome, secondNext;
    first.registerPage("home", &firstHome);
    first.registerPage("next", &firstNext);
    second.registerPage("home", &secondHome);
    second.registerPage("next", &secondNext);
    first.navigateTo("home");
    second.navigateTo("home");
    QCOMPARE(firstHome.router(), &first);
    QCOMPARE(firstHome.routeKey(), QString("home"));
    QCOMPARE(firstHome.navigateTo("next"), NNavigationRouterType::Success);
    QCOMPARE(first.currentRouteKey(), QString("next"));
    QCOMPARE(second.currentRouteKey(), QString("home"));
    QCOMPARE(firstNext.navigateBack(), NNavigationRouterType::Success);
    QCOMPARE(first.currentRouteKey(), QString("home"));
    QCOMPARE(second.historyCount(), 0);
}

void TestNNavigation::routerRejectsSharedPageObjects() {
    NNavigationRouter first, second;
    QWidget page;
    first.registerPage("page", &page);
    QVERIFY(!second.registerPage("other", &page));
    QVERIFY(!second.containsPage("other"));
    QVERIFY(!first.registerPage("duplicate", &page));
    QVERIFY(!first.containsPage("duplicate"));
    first.unregisterPage("page");
    second.registerPage("other", &page);
    QVERIFY(second.containsPage("other"));
}

void TestNNavigation::unregisteredPageCannotRemoveNewRegistration() {
    NNavigationRouter router;
    auto* previous = new QWidget;
    QWidget next;
    router.registerPage("page", previous);
    router.unregisterPage("page");
    router.registerPage("page", &next);
    delete previous;
    QVERIFY(router.containsPage("page"));
    QCOMPARE(router.navigateTo("page"), NNavigationRouterType::Success);
}

void TestNNavigation::removingPagesPreservesInterleavedHistory() {
    QWidget a, b, d, replacement;
    QScopedPointer<QWidget> c(new QWidget);
    QStringList events;
    NNavigationRouter router;
    QVERIFY(router.registerPage("a", &a));
    QVERIFY(router.registerPage("b", &b));
    QVERIFY(router.registerPage("c", c.data()));
    QVERIFY(router.registerPage("d", &d));
    const QStringList keys{"a", "b", "c", "b", "a", "b", "c", "d"};
    for (int i = 0; i < keys.size(); ++i)
        QCOMPARE(router.navigateTo(keys.at(i), {{"id", i}}), NNavigationRouterType::Success);

    connect(&router, &NNavigationRouter::routeChanged, &router, [&](const QString& key) {
        events << (key.isEmpty() ? QStringLiteral("cleared") : key);
    });
    connect(&router, &NNavigationRouter::navigationStateChanged, &router, [&](bool canGoBack) {
        events << (canGoBack ? QStringLiteral("back") : QStringLiteral("empty"));
    });
    router.unregisterPages({"b", "d", "missing", "b"});
    QCOMPARE(events, QStringList({"cleared", "back"}));
    QCOMPARE(router.historyCount(), 4);
    QVERIFY(router.registerPage("b", &replacement));
    QCOMPARE(router.navigateBack(), NNavigationRouterType::Success);
    QCOMPARE(router.currentRouteKey(), QString("c"));
    QCOMPARE(router.currentRouteParams().value("id").toInt(), 6);

    events.clear();
    c.reset();
    QCOMPARE(events, QStringList({"cleared", "back"}));
    QCOMPARE(router.historyCount(), 2);
    for (int id : {4, 0}) {
        QCOMPARE(router.navigateBack(), NNavigationRouterType::Success);
        QCOMPARE(router.currentRouteKey(), QString("a"));
        QCOMPARE(router.currentRouteParams(), QVariantMap({{"id", id}}));
    }
    QCOMPARE(events.last(), QString("empty"));
    QCOMPARE(router.navigateBack(), NNavigationRouterType::NoHistory);
}

void TestNNavigation::routeChangedIncludesBack() {
    NNavigationView view;
    configure(view);
    auto* first = new QWidget;
    auto* second = new QWidget;
    view.addPageNode("First", first, icon);
    view.addPageNode("Second", second, icon);
    QSignalSpy changed(&view, &NNavigationView::routeChanged);
    QSignalSpy back(&view, &NNavigationView::routeBack);
    QObject observer;
    connect(&view, &NNavigationView::routeChanged, &observer, [&view](const QString& pageKey, const QVariantMap& params) {
        QCOMPARE(view.currentRouteKey(), pageKey);
        QCOMPARE(key(view.currentWidget()), pageKey);
        QCOMPARE(view.currentRouteParams(), params);
    });
    view.navigateTo(key(second));
    view.navigateBack({{"returned", true}});
    QCOMPARE(changed.size(), 2);
    QCOMPARE(changed.last().at(0).toString(), key(first));
    QCOMPARE(changed.last().at(1).toMap().value("returned").toBool(), true);
    QCOMPARE(back.size(), 1);
    QCOMPARE(back.first().at(0).toString(), key(second));
    QCOMPARE(back.first().at(1).toString(), key(first));
}

void TestNNavigation::parameterChangePreservesRunningTransition() {
    NNavigationView view;
    configure(view);
    auto* first = new QWidget;
    auto* second = new QWidget;
    view.addPageNode("First", first, icon);
    view.addPageNode("Second", second, icon);
    view.setPageTransitionType(NNavigationType::ScaleTransition);
    view.setPageTransitionDuration(3000);
    view.show();
    QTest::qWait(20);
    view.navigateTo(key(second));
    auto* animation = transitionAnimation(*view.findChild<NStackedWidget*>());
    QVERIFY(animation);
    animation->pause();
    QVERIFY(!second->isVisible());
    view.navigateTo(key(second), {{"id", 42}});
    QVERIFY(!second->isVisible());
    QCOMPARE(view.historyCount(), 1);
    QCOMPARE(view.currentRouteParams().value("id").toInt(), 42);
    animation->setCurrentTime(animation->duration());
    QVERIFY(second->isVisible());
}

void TestNNavigation::routingResultsAreConsistent_data() {
    QTest::addColumn<int>("entry");
    QTest::newRow("view") << 0;
    QTest::newRow("bar") << 1;
    QTest::newRow("component") << 2;
    QTest::newRow("router") << 3;
}

void TestNNavigation::routingResultsAreConsistent() {
    QFETCH(int, entry);
    NNavigationView view;
    configure(view);
    auto* first = new GuardedPage;
    auto* second = new GuardedPage;
    auto* third = new QWidget;
    view.addPageComponent(first, icon);
    view.addPageComponent(second, icon);
    view.addPageNode("Third", third, icon);
    using Result = NNavigationRouterType::NavigationRouteType;
    std::function<Result(const QString&, const QVariantMap&)> navigate, replace;
    std::function<Result(const QVariantMap&)> back;
    auto bind = [&](auto* api) {
        navigate = [api](const auto& key, const auto& params) { return api->navigateTo(key, params); };
        replace = [api](const auto& key, const auto& params) { return api->replaceRoute(key, params); };
        back = [api](const auto& params) { return api->navigateBack(params); };
    };
    if (entry == 0) bind(&view);
    else if (entry == 1) bind(view.findChild<NNavigationBar*>());
    else if (entry == 2) bind(first);
    else bind(view.router());
    QCOMPARE(navigate("missing", {}), NNavigationRouterType::PageNotFound);
    QCOMPARE(back({}), NNavigationRouterType::NoHistory);
    second->enterAllowed = false;
    QCOMPARE(navigate(key(second), {}), NNavigationRouterType::RouteRejected);
    QCOMPARE(view.currentWidget(), first);
    QCOMPARE(view.historyCount(), 0);
    second->enterAllowed = true;
    QCOMPARE(navigate(key(second), {{"id", 1}}), NNavigationRouterType::Success);
    QCOMPARE(view.currentWidget(), second);
    QCOMPARE(view.historyCount(), 1);
    QCOMPARE(replace(key(third), {{"id", 2}}), NNavigationRouterType::Success);
    QCOMPARE(view.currentWidget(), third);
    QCOMPARE(view.historyCount(), 1);
    QCOMPARE(view.currentRouteParams().value("id").toInt(), 2);
    QCOMPARE(back({{"returned", true}}), NNavigationRouterType::Success);
    QCOMPARE(view.currentWidget(), first);
    QCOMPARE(view.historyCount(), 0);
    const int enters = first->enters, leaves = first->leaves;
    QCOMPARE(navigate(key(first), view.currentRouteParams()), NNavigationRouterType::Success);
    QCOMPARE(first->enters, enters);
    QCOMPARE(first->leaves, leaves);
    first->leaveAllowed = false;
    QCOMPARE(replace(key(third), {}), NNavigationRouterType::RouteRejected);
    QCOMPARE(view.currentWidget(), first);
    first->leaveAllowed = true;
    Result reentry = NNavigationRouterType::Success;
    QObject observer;
    connect(&view, &NNavigationView::routeChanged, &observer, [&](const auto&, const auto&) {
        reentry = navigate("missing", {});
    });
    QCOMPARE(navigate(key(second), {}), NNavigationRouterType::Success);
    QCOMPARE(reentry, NNavigationRouterType::RouteRejected);
    QCOMPARE(view.currentWidget(), second);
}

void TestNNavigation::componentBindingEndsWithRouter() {
    NPageComponent page;
    {
        NNavigationRouter router;
        QVERIFY(router.registerPage("first", &page));
        QCOMPARE(page.router(), &router);
        QCOMPARE(page.routeKey(), QString("first"));
    }
    QVERIFY(!page.router());
    QVERIFY(page.routeKey().isEmpty());
    QCOMPARE(page.navigateBack(), NNavigationRouterType::ObjectInvalid);
    NNavigationRouter next;
    QVERIFY(next.registerPage("next", &page));
    QCOMPARE(page.routeKey(), QString("next"));
    QCOMPARE(page.navigateTo("next"), NNavigationRouterType::Success);
    next.unregisterPage("next");
    QVERIFY(!page.router());
    QVERIFY(page.routeKey().isEmpty());
}

void TestNNavigation::lifecycleInvalidationReturnsObjectInvalid_data() {
    QTest::addColumn<bool>("destroyOwner");
    QTest::newRow("destroy-router") << true;
    QTest::newRow("unregister-target") << false;
}

void TestNNavigation::lifecycleInvalidationReturnsObjectInvalid() {
    QFETCH(bool, destroyOwner);
    class EnterCallbackPage : public GuardedPage {
      public:
        std::function<void()> enterCheck;
        bool beforeRouteEnter(const QVariantMap&) override { enterCheck(); return true; }
    } target;
    GuardedPage source;
    QPointer<NNavigationRouter> owner = new NNavigationRouter;
    const auto cleanup = qScopeGuard([&] { delete owner.data(); });
    owner->registerPage("source", &source);
    owner->registerPage("target", &target);
    QCOMPARE(owner->navigateTo("source"), NNavigationRouterType::Success);
    target.enterCheck = [&] {
        if (destroyOwner) delete owner.data();
        else owner->unregisterPage("target");
    };
    QCOMPARE(owner->navigateTo("target"), NNavigationRouterType::ObjectInvalid);
    QCOMPARE(source.leaveChecks, 0);
    QCOMPARE(source.leaves, 0);
    QCOMPARE(target.enters, 0);
}

void TestNNavigation::unregisterRouteClearsIndicators_data() {
    QTest::addColumn<bool>("footer");
    QTest::newRow("tree") << false;
    QTest::newRow("footer") << true;
}

void TestNNavigation::unregisterRouteClearsIndicators() {
    QFETCH(bool, footer);
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* page = new QWidget;
    QString pageKey;
    if (footer) view.addFooterNode("Settings", page, pageKey, 0, icon);
    else { view.addPageNode("Home", page, icon); pageKey = key(page); }
    view.show();
    QTest::qWait(20);
    auto* items = footer
        ? static_cast<QAbstractItemView*>(view.findChild<QListView*>("navigationFooterView"))
        : static_cast<QAbstractItemView*>(view.findChild<QTreeView*>());
    QVERIFY(!indicatorBounds(items->viewport()).isEmpty());
    view.removeNavigationNode(pageKey);
    QVERIFY(view.currentRouteKey().isEmpty());
    QVERIFY(!view.currentWidget());
    QCOMPARE(view.currentIndex(), -1);
    QVERIFY(!items->selectionModel()->hasSelection());
    QVERIFY(indicatorBounds(items->viewport()).isEmpty());
}

void TestNNavigation::repeatedUserInvocationPreservesParams_data() {
    QTest::addColumn<int>("surface");
    QTest::newRow("tree") << 0;
    QTest::newRow("footer") << 1;
    QTest::newRow("top") << 2;
}

void TestNNavigation::repeatedUserInvocationPreservesParams() {
    QFETCH(int, surface);
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* page = new GuardedPage;
    QString pageKey;
    if (surface == 1) view.addFooterNode("Settings", page, pageKey, 0, icon);
    else { view.addPageComponent(page, icon); pageKey = key(page); }
    if (surface == 2) view.setPanePosition(NNavigationType::TopPane);
    const QVariantMap params{{"id", 42}};
    QCOMPARE(view.navigateTo(pageKey, params), NNavigationRouterType::Success);
    view.show();
    QTest::qWait(20);
    const int enters = page->enters, leaves = page->leaves;
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy routed(&view, &NNavigationView::routeChanged);
    if (surface == 2) view.findChild<QAbstractButton*>("topNavigationItem_" + pageKey)->click();
    else {
        auto* items = surface == 1
            ? static_cast<QAbstractItemView*>(view.findChild<QListView*>("navigationFooterView"))
            : static_cast<QAbstractItemView*>(view.findChild<QTreeView*>());
        QTest::mouseClick(items->viewport(), Qt::LeftButton, {}, items->visualRect(items->model()->index(0, 0)).center());
    }
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(view.currentRouteParams(), params);
    QCOMPARE(page->enters, enters);
    QCOMPARE(page->leaves, leaves);
    QCOMPARE(routed.size(), 0);
    QCOMPARE(view.historyCount(), 0);
}

void TestNNavigation::invocationIsDistinctFromSelection() {
    NNavigationView view;
    configure(view);
    auto* a = new GuardedPage;
    auto* b = new GuardedPage;
    view.addPageComponent(a, icon);
    view.addPageComponent(b, icon);
    view.show();
    QTest::qWait(20);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    QVERIFY(invoked.isValid());
    QVERIFY(selected.isValid());
    auto* tree = view.findChild<QTreeView*>();
    const auto target = tree->model()->index(1, 0);
    b->enterAllowed = false;
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(target).center());
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(selected.size(), 0);
    QCOMPARE(view.currentWidget(), a);
    b->enterAllowed = true;
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(target).center());
    QCOMPARE(invoked.size(), 2);
    QCOMPARE(selected.size(), 1);
    QCOMPARE(selected.last().at(0).toString(), key(b));
    QTest::keyClick(tree, Qt::Key_Return);
    QCOMPARE(invoked.size(), 3);
    QCOMPARE(selected.size(), 1);
    view.navigateTo(key(a));
    QCOMPARE(invoked.size(), 3);
    QCOMPARE(selected.size(), 2);
    view.navigateBack();
    QCOMPARE(invoked.size(), 3);
    QCOMPARE(selected.size(), 3);
}

void TestNNavigation::topIndicatorMovesAndRetargets_data() {
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void TestNNavigation::topIndicatorMovesAndRetargets() {
    QFETCH(bool, dark);
    const auto originalTheme = nTheme->themeMode();
    const auto restoreTheme = qScopeGuard([originalTheme] { nTheme->setThemeMode(originalTheme); });
    nTheme->setThemeMode(dark ? NThemeType::Dark : NThemeType::Light);
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* home = new QWidget;
    auto* editor = new GuardedPage;
    auto* report = new QWidget;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Editor", editor, icon);
    view.addPageNode("Report", report, icon);
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    auto* indicator = view.findChild<QWidget*>("topNavigationIndicator");
    auto* animation = view.findChild<QWidget*>("navigationTopItems")->findChild<QVariantAnimation*>("selectionIndicatorAnimation");
    QVERIFY(indicator && animation);
    const QRectF initial = indicatorBounds(indicator);
    QVERIFY(!initial.isEmpty());
    view.navigateTo(key(editor));
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    animation->pause();
    animation->setCurrentTime(100);
    const QRectF middle = indicatorBounds(indicator);
    QVERIFY(middle.center().x() > initial.center().x() + 1);
    QVERIFY(middle.center().x() < view.findChild<QAbstractButton*>("topNavigationItem_" + key(editor))->geometry().center().x() - 1);
    QVERIFY2(middle.width() > initial.width() + 1, "Navigation selection must stretch before transferring to the target");
    QVERIFY(middle.height() <= 4);
    const auto beforeRedirect = indicatorBounds(indicator);
    view.navigateTo(key(report));
    QCOMPARE(indicatorBounds(indicator), beforeRedirect);
    animation->pause();
    animation->setCurrentTime(100);
    const auto beforeReverse = indicatorBounds(indicator);
    view.navigateTo(key(home));
    QCOMPARE(indicatorBounds(indicator), beforeReverse);
    animation->setCurrentTime(animation->duration());
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    const QRectF final = indicatorBounds(indicator);
    QVERIFY(qAbs(final.center().x() - initial.center().x()) < 1.5);
    QVERIFY(final.width() <= 18);
    view.navigateTo(key(editor));
    animation->setCurrentTime(animation->duration());
    const auto editorMarker = indicatorBounds(indicator);
    editor->leaveAllowed = false;
    view.navigateTo(key(home));
    QCOMPARE(view.currentWidget(), editor);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QCOMPARE(indicatorBounds(indicator), editorMarker);
    view.navigateTo(key(editor));
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
}

void TestNNavigation::topIndicatorFollowsLayoutAndLifetime() {
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group;
    view.addExpanderNode("Workspace", new QWidget, group, icon);
    auto* firstChild = new QWidget;
    auto* secondChild = new QWidget;
    view.addPageNode("First", firstChild, group, icon);
    view.addPageNode("Second", secondChild, group, icon);
    QWidget* last = nullptr;
    for (int i = 0; i < 6; ++i) {
        last = new QWidget;
        view.addPageNode(QString("Additional %1").arg(i), last, icon);
    }
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    auto* indicator = view.findChild<QWidget*>("topNavigationIndicator");
    auto* animation = view.findChild<QWidget*>("navigationTopItems")->findChild<QVariantAnimation*>("selectionIndicatorAnimation");
    QVERIFY(indicator && animation);
    view.navigateTo(key(firstChild));
    animation->setCurrentTime(animation->duration());
    const auto groupMarker = indicatorBounds(indicator);
    view.navigateTo(key(secondChild));
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QCOMPARE(indicatorBounds(indicator), groupMarker);
    view.navigateTo(key(last));
    animation->pause();
    animation->setCurrentTime(80);
    view.resize(300, 500);
    QTest::qWait(30);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    auto* more = view.findChild<QAbstractButton*>("topNavigationOverflow");
    QVERIFY(more->isChecked());
    QVERIFY(qAbs(indicatorBounds(indicator).center().x() - more->geometry().center().x()) < 1.5);
    const QString lastKey = key(last);
    view.setNodeVisible(lastKey, false);
    QVERIFY(indicator->isHidden());
    view.removeNavigationNode(lastKey);
    QTest::qWait(30);
    QVERIFY(!indicator->isHidden());
    view.navigateTo(key(home));
    view.setPanePosition(NNavigationType::LeftPane);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QVERIFY(!indicator->isVisible());
    view.setPanePosition(NNavigationType::TopPane);
    QTest::qWait(30);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    QVERIFY(!indicatorBounds(indicator).isEmpty());
    view.setNavigationBarVisible(false);
    QCOMPARE(animation->state(), QAbstractAnimation::Stopped);
    view.setNavigationBarVisible(true);
    QVERIFY(!indicator->isHidden());
    QVERIFY(!indicatorBounds(indicator).isEmpty());
    view.hide();
    view.show();
    QVERIFY(!indicator->isHidden());
    QVERIFY(!indicatorBounds(indicator).isEmpty());
}

void TestNNavigation::navigationIndicatorsShareMotion_data() {
    QTest::addColumn<int>("surface");
    QTest::newRow("left") << 0;
    QTest::newRow("footer") << 1;
    QTest::newRow("top") << 2;
}

void TestNNavigation::navigationIndicatorsShareMotion() {
    QFETCH(int, surface);
    const bool horizontal = surface == 2;
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* first = new QWidget;
    auto* second = new QWidget;
    if (surface == 1) {
        QString firstKey, secondKey;
        view.addFooterNode("First", first, firstKey, 0, icon);
        view.addFooterNode("Second", second, secondKey, 0, icon);
    } else {
        view.addPageNode("First", first, icon);
        view.addPageNode("Second", second, icon);
    }
    if (horizontal) view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    view.navigateTo(key(first));
    QWidget* canvas = nullptr;
    QObject* controller = nullptr;
    QRectF sourceItem, targetItem;
    if (horizontal) {
        controller = view.findChild<QWidget*>("navigationTopItems");
        canvas = view.findChild<QWidget*>("topNavigationIndicator");
        sourceItem = view.findChild<QAbstractButton*>("topNavigationItem_" + key(first))->geometry();
        targetItem = view.findChild<QAbstractButton*>("topNavigationItem_" + key(second))->geometry();
    } else {
        auto* items = surface == 1
            ? static_cast<QAbstractItemView*>(view.findChild<QListView*>("navigationFooterView"))
            : static_cast<QAbstractItemView*>(view.findChild<QTreeView*>());
        QVERIFY(items);
        canvas = items->viewport();
        controller = surface == 1 ? static_cast<QObject*>(items->itemDelegate()) : items;
        sourceItem = items->visualRect(items->model()->index(0, 0));
        targetItem = items->visualRect(items->model()->index(1, 0));
    }
    QVERIFY(canvas && controller);
    auto* animation = controller->findChild<QVariantAnimation*>("selectionIndicatorAnimation");
    QVERIFY(animation);
    animation->setCurrentTime(animation->duration());
    const QRectF rest = indicatorBounds(canvas);
    QVERIFY(!rest.isEmpty());
    view.navigateTo(key(second));
    QCOMPARE(animation->state(), QAbstractAnimation::Running);
    animation->pause();
    animation->setCurrentTime(animation->duration() / 4);
    const QRectF departure = indicatorBounds(canvas);
    const qreal start = horizontal ? rest.left() : rest.top();
    const qreal end = horizontal ? rest.right() : rest.bottom();
    const qreal itemEnd = horizontal ? sourceItem.right() : sourceItem.bottom();
    // Both orientations grow halfway to the departure edge in the first phase.
    QVERIFY(qAbs((horizontal ? departure.left() : departure.top()) - start) < 1.5);
    QVERIFY(qAbs((horizontal ? departure.right() : departure.bottom()) - (end + itemEnd) / 2) < 1.5);
    animation->setCurrentTime(animation->duration() * 3 / 4);
    const QRectF arrival = indicatorBounds(canvas);
    animation->setCurrentTime(animation->duration());
    const QRectF settled = indicatorBounds(canvas);
    const qreal targetStart = horizontal ? settled.left() : settled.top();
    const qreal targetEnd = horizontal ? settled.right() : settled.bottom();
    const qreal itemStart = horizontal ? targetItem.left() : targetItem.top();
    // The same easing retracts the arrival edge during the second phase.
    QVERIFY(qAbs((horizontal ? arrival.left() : arrival.top()) - (itemStart + targetStart) / 2) < 1.5);
    QVERIFY(qAbs((horizontal ? arrival.right() : arrival.bottom()) - targetEnd) < 1.5);
    QVERIFY(qAbs((horizontal ? settled.width() : settled.height())
                 - (horizontal ? rest.width() : rest.height())) < 1.5);
    view.navigateTo(key(first));
    animation->pause();
    animation->setCurrentTime(animation->duration() / 4);
    const auto interruptedDeparture = indicatorBounds(canvas);
    view.navigateTo(key(second));
    QCOMPARE(indicatorBounds(canvas), interruptedDeparture);
    animation->pause();
    animation->setCurrentTime(animation->duration() * 3 / 4);
    const auto interruptedArrival = indicatorBounds(canvas);
    view.navigateTo(key(first));
    QCOMPARE(indicatorBounds(canvas), interruptedArrival);
    animation->setCurrentTime(animation->duration());
    QCOMPARE(indicatorBounds(canvas), rest);
}

void TestNNavigation::panePositionAndDisplayModeAreIndependent() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    auto* page = new QWidget;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Page", page, icon);
    view.navigateTo(key(page));
    view.show();
    view.setPaneOpen(false);
    QTest::qWait(320);
    QSignalSpy positions(&view, &NNavigationView::panePositionChanged);
    QSignalSpy modes(&view, &NNavigationView::displayModeChanged);
    view.setPanePosition(NNavigationType::TopPane);
    QCOMPARE(view.panePosition(), NNavigationType::TopPane);
    QCOMPARE(view.getDisplayMode(), NNavigationType::Maximal);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Maximal);
    QCOMPARE(positions.size(), 1);
    QCOMPARE(modes.size(), 0);
    QVERIFY(!view.isPaneOpen());
    auto* bar = view.findChild<NNavigationBar*>();
    QCOMPARE(bar->panePosition(), NNavigationType::TopPane);
    QCOMPARE(bar->height(), 48);
    view.setPanePosition(NNavigationType::LeftPane);
    QVERIFY(!view.isPaneOpen());
    QCOMPARE(bar->width(), 47);
    view.setPanePosition(NNavigationType::TopPane);
    view.setDisplayMode(NNavigationType::Compact);
    QCOMPARE(view.panePosition(), NNavigationType::TopPane);
    QCOMPARE(view.getDisplayMode(), NNavigationType::Compact);
    QCOMPARE(bar->displayMode(), NNavigationType::Compact);
    view.setDisplayMode(NNavigationType::Auto);
    view.resize(450, 500);
    QCOMPARE(view.panePosition(), NNavigationType::TopPane);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Minimal);
    QCOMPARE(bar->width(), view.width());
    view.setPanePosition(NNavigationType::LeftPane);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Minimal);
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), 1);
    view.setPanePosition(static_cast<NNavigationType::NavigationPanePosition>(99));
    QCOMPARE(view.panePosition(), NNavigationType::LeftPane);
}

void TestNNavigation::topModeLayoutAndRouting() {
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    view.setBackButtonVisible(true);
    auto* home = new QWidget;
    auto* page = new GuardedPage;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Editor", page, icon);
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    auto* bar = view.findChild<NNavigationBar*>();
    auto* stack = view.findChild<NStackedWidget*>();
    QCOMPARE(view.panePosition(), NNavigationType::TopPane);
    QCOMPARE(bar->panePosition(), NNavigationType::TopPane);
    QCOMPARE(bar->geometry(), QRect(0, 0, view.width(), 48));
    QCOMPARE(stack->x(), 0);
    QCOMPARE(stack->y(), 48);
    QVERIFY(!view.isPaneOpen());
    view.setPaneOpen(true);
    QVERIFY(!view.isPaneOpen());
    auto* editor = view.findChild<QAbstractButton*>("topNavigationItem_" + key(page));
    QVERIFY(editor);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QTest::mouseClick(editor, Qt::LeftButton);
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), 1);
    QVERIFY(editor->isChecked());
    page->leaveAllowed = false;
    auto* homeButton = view.findChild<QAbstractButton*>("topNavigationItem_" + key(home));
    QTest::mouseClick(homeButton, Qt::LeftButton);
    QCOMPARE(view.currentWidget(), page);
    QVERIFY(editor->isChecked());
    QVERIFY(!homeButton->isChecked());
    QCOMPARE(invoked.size(), 2);
    page->leaveAllowed = true;
    view.findChild<NToolButton*>("navigationBackButton")->click();
    QCOMPARE(view.currentWidget(), home);
    const int history = view.historyCount();
    view.setPanePosition(NNavigationType::LeftPane);
    for (auto mode : {NNavigationType::Maximal, NNavigationType::Compact}) {
        view.setDisplayMode(mode);
        QTest::qWait(320);
        QCOMPARE(view.currentWidget(), home);
        QCOMPARE(view.historyCount(), history);
    }
    view.setPanePosition(NNavigationType::TopPane);
    view.resize(500, 400);
    QCOMPARE(bar->width(), view.width());
    view.setNavigationBarVisible(false);
    QCOMPARE(stack->y(), 0);
    view.setNavigationBarVisible(true);
    QCOMPARE(stack->y(), 48);
}

void TestNNavigation::topModeGroupsAndActions() {
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    auto* overview = new QWidget;
    QString group, action, footer;
    view.addExpanderNode("Workspace", overview, group, icon);
    auto* document = new GuardedPage;
    view.addPageNode("Document", document, group, icon);
    view.addActionNode("Refresh", action, group, icon);
    view.addFooterNode("Help", footer, 0, icon);
    view.expandNavigationNode(group);
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    auto* button = view.findChild<QAbstractButton*>("topNavigationItem_" + group);
    QVERIFY(button);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    button->click();
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QCOMPARE(menu->actions().first()->data().toString(), group);
    QCOMPARE(view.currentWidget(), home);
    menu->actions().last()->trigger();
    QCOMPARE(invoked.size(), 2);
    QCOMPARE(selected.size(), 0);
    menu->actions().at(2)->trigger();
    QCOMPARE(view.currentWidget(), document);
    QVERIFY(button->isChecked());
    document->leaveAllowed = false;
    menu->actions().first()->trigger();
    QCOMPARE(view.currentWidget(), document);
    QVERIFY(menu->actions().at(2)->isChecked());
    QVERIFY(!menu->actions().first()->isChecked());
    document->leaveAllowed = true;
    menu->close();
    view.navigateTo(group);
    QCOMPARE(view.currentWidget(), overview);
    view.findChild<QAbstractButton*>("topNavigationItem_" + footer)->click();
    QCOMPARE(view.currentWidget(), overview);
    view.setPanePosition(NNavigationType::LeftPane);
    view.setDisplayMode(NNavigationType::Maximal);
    QTest::qWait(320);
    QVERIFY(view.getNavigationNodeIsExpanded(group));
}

void TestNNavigation::topModeOverflowAndMutations() {
    NNavigationView view;
    configure(view);
    view.resize(360, 500);
    view.setSearchVisible(false);
    QList<QWidget*> pages;
    for (int i = 0; i < 8; ++i) {
        pages << new QWidget;
        view.addPageNode(QString("Page number %1").arg(i), pages.last(), icon);
    }
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    auto* more = view.findChild<QAbstractButton*>("topNavigationOverflow");
    QVERIFY(more);
    QVERIFY(more->isVisible());
    more->click();
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QAction* last = menu->actions().last();
    QCOMPARE(last->data().toString(), key(pages.last()));
    last->trigger();
    QCOMPARE(view.currentWidget(), pages.last());
    QVERIFY(more->isChecked());
    QVERIFY(last->isChecked());
    const QString removed = key(pages.last());
    view.setNodeTitle(removed, "Renamed");
    QCOMPARE(last->text(), QString("Renamed"));
    view.setNodeEnabled(removed, false);
    QVERIFY(!last->isEnabled());
    menu->close();
    view.setNodeVisible(removed, false);
    view.moveNavigationNode(key(pages.at(6)), 0);
    view.removeNavigationNode(key(pages.at(5)));
    QTest::qWait(30);
    QVERIFY(view.findChild<QAbstractButton*>("topNavigationItem_" + removed)->isHidden());
    view.resize(1800, 500);
    QTest::qWait(30);
    QVERIFY(more->isHidden());
    auto* first = view.findChild<QAbstractButton*>("topNavigationItem_" + key(pages.at(6)));
    QVERIFY(first->isVisible());
    view.activateWindow();
    first->setFocus();
    QTRY_COMPARE(QApplication::focusWidget(), first);
    QTest::keyClick(first, Qt::Key_Right);
    QVERIFY(QApplication::focusWidget());
    QCOMPARE(QApplication::focusWidget()->objectName(), "topNavigationItem_" + key(pages.at(0)));
}

void TestNNavigation::topRefreshKeepsLiveButtons() {
    NNavigationBar bar;
    QString first, second, footer;
    bar.addActionNode("Same", first, icon);
    bar.addActionNode("Same", second, icon);
    bar.addFooterNode("Same", footer, 0, icon);
    bar.setSearchVisible(false);
    bar.setPanePosition(NNavigationType::TopPane);
    bar.resize(900, 48);
    bar.show();
    const auto button = [&](const QString& key) {
        return bar.findChild<QAbstractButton*>("topNavigationItem_" + key);
    };
    QTRY_VERIFY(button(first) && button(second) && button(footer));
    QPointer<QAbstractButton> kept = button(first);
    QPointer<QAbstractButton> removed = button(second);
    QPointer<QAbstractButton> pinned = button(footer);
    bar.setNodeVisible(first, false);
    bar.setNodeTitle(footer, "Pinned");
    bar.removeNavigationNode(second);
    QTRY_VERIFY(removed.isNull());
    QVERIFY(kept && kept->isHidden());
    QVERIFY(pinned && pinned->isVisible());
    QCOMPARE(pinned->text(), QString("Pinned"));
    bar.setNodeVisible(first, true);
    QTRY_VERIFY(kept && kept->isVisible());
    QCOMPARE(button(first), kept.data());
    QCOMPARE(button(footer), pinned.data());
    QVERIFY(kept->x() < pinned->x());
}

void TestNNavigation::topModeHeaderSearchAndLifetime() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group;
    auto* overview = new QWidget;
    view.addExpanderNode("Workspace", overview, group, icon);
    auto* header = new QLabel("Application");
    header->setMaximumWidth(450);
    view.setHeaderWidget(header);
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    view.activateWindow();
    QTest::qWait(30);
    QVERIFY(header->isVisible());
    auto* search = view.findChild<NAutoSuggestBox*>();
    QVERIFY(search->isVisible());
    search->setFocus();
    search->setText("Workspace");
    auto* popup = view.findChild<QWidget*>("NAutoSuggestPopup");
    QVERIFY(popup);
    auto* results = popup->findChild<QListView*>();
    QTRY_COMPARE(results->model()->rowCount(), 1);
    auto* input = search->findChild<NLineEdit*>();
    QTest::keyClick(input, Qt::Key_Down);
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(view.currentWidget(), overview);
    view.setSearchVisible(false);
    QVERIFY(search->isHidden());
    auto* replacement = new QLabel("Replacement");
    view.setHeaderWidget(replacement);
    QVERIFY(!header->parentWidget());
    QCOMPARE(header->maximumWidth(), 450);
    delete header;
    view.setPanePosition(NNavigationType::LeftPane);
    view.setDisplayMode(NNavigationType::Maximal);
    QTest::qWait(320);
    QCOMPARE(replacement->maximumWidth(), QWIDGETSIZE_MAX);
    QVERIFY(replacement->isVisible());
    view.setPanePosition(NNavigationType::TopPane);
    view.setSearchVisible(true);
    QVERIFY(search->isVisible());
    delete overview;
    QTest::qWait(30);
    QCOMPARE(view.currentWidget(), home);
    QVERIFY(!view.router()->containsPage(group));
}

void TestNNavigation::topModeEmptyGroupAndCallback() {
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group, action;
    view.addExpanderNode("Tools", group, icon);
    view.addActionNode("Refresh", action, group, icon);
    view.setNodeVisible(action, false);
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    QTest::qWait(30);
    auto* button = view.findChild<QAbstractButton*>("topNavigationItem_" + group);
    QVERIFY(button);
    QVERIFY(!button->isEnabled());
    view.setNodeVisible(action, true);
    QVERIFY(button->isEnabled());
    button->setFocus();
    QTest::keyClick(button, Qt::Key_Down);
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QSignalSpy clicked(&view, &NNavigationView::selectionChanged);
    connect(&view, &NNavigationView::itemInvoked, &view, [&](auto, const QString& key) {
        if (key == action) view.removeNavigationNode(group);
    });
    menu->actions().first()->trigger();
    QTest::qWait(30);
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(clicked.size(), 0);
    QVERIFY(!view.isNodeVisible(group));
    QVERIFY(!QApplication::activePopupWidget());
}

void TestNNavigation::standaloneTopBarAndKeyboard() {
    NNavigationBar bar;
    QWidget firstPage, secondPage;
    bar.addPageNode("Home", &firstPage, icon);
    bar.addPageNode("Editor", &secondPage, icon);
    QString action;
    bar.addActionNode("Refresh", action, icon);
    bar.setSearchVisible(false);
    bar.setPanePosition(NNavigationType::TopPane);
    bar.resize(700, 48);
    bar.show();
    bar.activateWindow();
    QTest::qWait(30);
    auto* first = bar.findChild<QAbstractButton*>("topNavigationItem_" + key(&firstPage));
    auto* second = bar.findChild<QAbstractButton*>("topNavigationItem_" + key(&secondPage));
    QVERIFY(first && second);
    first->setFocus();
    QTest::keyClick(first, Qt::Key_Right);
    QTRY_COMPARE(QApplication::focusWidget(), second);
    QTest::keyClick(second, Qt::Key_Return);
    QCOMPARE(bar.router()->currentRouteKey(), key(&secondPage));
    QSignalSpy selected(&bar, &NNavigationBar::selectionChanged);
    auto* refresh = bar.findChild<QAbstractButton*>("topNavigationItem_" + action);
    refresh->setFocus();
    QTest::keyClick(refresh, Qt::Key_Space);
    QCOMPARE(selected.size(), 0);
    QCOMPARE(bar.router()->historyCount(), 1);
    bar.setExpandedPaneWidth(340);
    QCOMPARE(bar.width(), 700);
    bar.setPanePosition(NNavigationType::LeftPane);
    bar.setDisplayMode(NNavigationType::Maximal, false);
    QCOMPARE(bar.width(), 340);
    QVERIFY(bar.height() > 48);
    bar.setPanePosition(NNavigationType::TopPane);
    QCOMPARE(bar.height(), 48);
    QCOMPARE(bar.router()->currentRouteKey(), key(&secondPage));
}

void TestNNavigation::topFontAndOverflowFocus() {
    NNavigationView view;
    configure(view);
    view.setSearchVisible(false);
    QList<QWidget*> pages;
    for (int i = 0; i < 8; ++i) {
        pages.append(new QWidget);
        view.addPageNode(QString("Page %1").arg(i), pages.last(), icon);
    }
    view.setPanePosition(NNavigationType::TopPane);
    view.show();
    view.activateWindow();
    QTest::qWait(30);
    auto* first = view.findChild<QAbstractButton*>("topNavigationItem_" + key(pages.first()));
    const int initialWidth = first->width();
    auto font = view.font();
    font.setPixelSize(24);
    view.setFont(font);
    QTRY_VERIFY(first->width() > initialWidth);
    QAbstractButton* lastVisible = nullptr;
    for (auto* page : pages) {
        auto* item = view.findChild<QAbstractButton*>("topNavigationItem_" + key(page));
        if (item->isVisible()) lastVisible = item;
    }
    QVERIFY(lastVisible && lastVisible != first);
    lastVisible->setFocus();
    view.resize(300, 500);
    QTest::qWait(30);
    auto* more = view.findChild<QAbstractButton*>("topNavigationOverflow");
    QVERIFY(lastVisible->isHidden());
    QCOMPARE(QApplication::focusWidget(), more);
}

void TestNNavigation::configurablePaneWidths() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    view.show();
    auto* bar = view.findChild<NNavigationBar*>();
    auto* stack = view.findChild<NStackedWidget*>();
    QCOMPARE(view.expandedPaneWidth(), 300);
    QCOMPARE(view.compactPaneWidth(), 47);
    view.setExpandedPaneWidth(380);
    view.setCompactPaneWidth(76);
    QCOMPARE(view.expandedPaneWidth(), 380);
    QCOMPARE(bar->expandedPaneWidth(), 380);
    QTRY_COMPARE(bar->width(), 380);
    QCOMPARE(stack->x(), bar->width());
    view.setPaneOpen(false);
    QTest::qWait(70);
    view.setCompactPaneWidth(92);
    QTRY_COMPARE(bar->width(), 92);
    QTest::qWait(320);
    QCOMPARE(bar->width(), 92);
    QCOMPARE(stack->x(), 92);
    view.setExpandedPaneWidth(210);
    view.setPaneOpen(true);
    QTRY_COMPARE(bar->width(), 210);
    QCOMPARE(stack->x(), 210);
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(view.historyCount(), 0);
    view.setDisplayMode(NNavigationType::Compact);
    QTest::qWait(320);
    QCOMPARE(stack->x(), 92);
    view.setPaneOpen(true);
    QTest::qWait(320);
    QCOMPARE(bar->width(), 210);
    QCOMPARE(stack->x(), 92);
    view.setCompactPaneWidth(80);
    QCOMPARE(stack->x(), 80);
    QVERIFY(view.isPaneOpen());
    view.setExpandedPaneWidth(-1);
    QCOMPARE(view.expandedPaneWidth(), 160);
    view.setCompactPaneWidth(500);
    QCOMPARE(view.compactPaneWidth(), 160);
    view.setCompactPaneWidth(0);
    QCOMPARE(view.compactPaneWidth(), 47);
    view.setBackButtonVisible(true);
    view.clearNavigationHistory();
    view.setNavigationBarVisible(false);
    view.setPaneOpen(false);
    view.setPaneOpen(true);
    view.setNavigationBarVisible(true);
    QVERIFY(view.findChild<NToolButton*>("navigationBackButton")->isEnabled());
    NNavigationBar standalone;
    standalone.setExpandedPaneWidth(360);
    QCOMPARE(standalone.width(), 360);
    standalone.setCompactPaneWidth(88);
    standalone.setDisplayMode(NNavigationType::Compact, false);
    QCOMPARE(standalone.width(), 88);
}

void TestNNavigation::paneAnimationSeparatesIconsAndText() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString action, footer;
    view.addActionNode("MMMMMMMMMMMM", action, icon);
    view.addFooterNode("MMMMMMMMMMMM", footer, 0, icon);
    view.setExpandedPaneWidth(380);
    view.setCompactPaneWidth(100);
    view.show();
    QTest::qWait(350);
    view.setPaneOpen(false);
    for (auto* animation : view.findChildren<QPropertyAnimation*>()) {
        if (animation->propertyName() == "pPaneAnimatedWidth" || animation->propertyName() == "pNavigationViewWidth") {
            animation->pause();
            animation->setCurrentTime(80);
        }
    }
    QTest::qWait(30);
    auto differenceBounds = [](const QImage& a, const QImage& b) {
        QRect bounds;
        for (int y = 0; y < a.height(); ++y)
            for (int x = 0; x < a.width(); ++x)
                if (a.pixel(x, y) != b.pixel(x, y)) bounds |= QRect(x, y, 1, 1);
        return bounds;
    };
    auto* tree = view.findChild<QTreeView*>();
    auto* foot = view.findChild<QListView*>("navigationFooterView");
    for (auto* itemView : QList<QAbstractItemView*>{tree, foot}) {
        const bool isTree = itemView == tree;
        const QString nodeKey = isTree ? action : footer;
        const auto index = itemView->model()->index(isTree ? 1 : 0, 0);
        const QRect rect = itemView->visualRect(index);
        const QImage full = itemView->viewport()->grab(rect).toImage();
        view.setNodeTitle(nodeKey, "");
        const QImage iconOnly = itemView->viewport()->grab(rect).toImage();
        view.setNodeIcon(nodeKey, NRegularIconType::None);
        const QImage blank = itemView->viewport()->grab(rect).toImage();
        const QRect text = differenceBounds(full, iconOnly);
        const QRect iconRect = differenceBounds(iconOnly, blank);
        QVERIFY(!text.isEmpty());
        QVERIFY(!iconRect.isEmpty());
        QVERIFY2(text.left() > iconRect.right(), qPrintable(QString("Text begins at %1; icon ends at %2")
            .arg(text.left()).arg(iconRect.right())));
    }
}

void TestNNavigation::adaptiveThresholds() {
    NNavigationView view;
    view.resize(700, 500);
    view.show();
    QTest::qWait(30);
    QCOMPARE(view.compactModeThresholdWidth(), 550);
    QCOMPARE(view.expandedModeThresholdWidth(), 850);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Compact);
    view.setExpandedModeThresholdWidth(950);
    view.setCompactModeThresholdWidth(650);
    QCOMPARE(view.expandedModeThresholdWidth(), 950);
    QCOMPARE(view.compactModeThresholdWidth(), 650);
    for (const auto& entry : QList<QPair<int, NNavigationType::NavigationDisplayMode>>{
             {650, NNavigationType::Compact}, {949, NNavigationType::Compact},
             {950, NNavigationType::Maximal}, {649, NNavigationType::Minimal}}) {
        view.resize(entry.first, 500);
        QCOMPARE(view.effectiveDisplayMode(), entry.second);
    }
    QSignalSpy changed(&view, &NNavigationView::displayModeChanged);
    view.setExpandedModeThresholdWidth(600);
    QCOMPARE(view.compactModeThresholdWidth(), 600);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Maximal);
    QCOMPARE(changed.size(), 1);
    view.setCompactModeThresholdWidth(900);
    QCOMPARE(view.expandedModeThresholdWidth(), 900);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Minimal);
    view.setDisplayMode(NNavigationType::Compact);
    view.setExpandedModeThresholdWidth(0);
    QCOMPARE(view.compactModeThresholdWidth(), 0);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Compact);
    view.setDisplayMode(NNavigationType::Auto);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Maximal);
    view.setCompactModeThresholdWidth(-50);
    QCOMPARE(view.compactModeThresholdWidth(), 0);
}

void TestNNavigation::wideCompactPaneKeepsCompactBehavior() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group, footer;
    view.addExpanderNode("Overview with children", new QWidget, group, icon);
    view.addPageNode("Child", new QWidget, group, icon);
    view.addFooterNode("Footer title", footer, 7, icon);
    view.setCompactPaneWidth(100);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    QTest::qWait(350);
    auto* tree = view.findChild<QTreeView*>();
    const auto groupIndex = tree->model()->index(1, 0);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(groupIndex).center());
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(menu->actions().first()->data().toString(), group);
    menu->close();
    QTest::mouseMove(&view, QPoint(view.width() - 20, 20));
    QTest::qWait(350);
    const QImage treeBefore = tree->viewport()->grab(tree->visualRect(groupIndex)).toImage();
    auto* footerView = view.findChild<QListView*>("navigationFooterView");
    const QImage footerBefore = footerView->viewport()->grab().toImage();
    view.setNodeTitle(group, "A different long overview title");
    view.setNodeTitle(footer, "Different footer");
    QTest::qWait(350);
    QCOMPARE(tree->viewport()->grab(tree->visualRect(groupIndex)).toImage(), treeBefore);
    QCOMPARE(footerView->viewport()->grab().toImage(), footerBefore);
    tree->setCurrentIndex(groupIndex);
    QTest::keyClick(tree, Qt::Key_Return);
    menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QCOMPARE(view.currentWidget(), home);
    menu->close();
}

void TestNNavigation::narrowPanePaintsIndicators_data() {
    QTest::addColumn<int>("paneWidth");
    QTest::newRow("narrow") << 180;
    QTest::newRow("wide") << 380;
}

void TestNNavigation::narrowPanePaintsIndicators() {
    QFETCH(int, paneWidth);
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group, footer;
    view.addExpanderNode("Group", new QWidget, group, icon);
    view.addPageNode("Child", new QWidget, group, 8, icon);
    view.addFooterNode("Notifications", footer, 6, icon);
    view.setExpandedPaneWidth(paneWidth);
    view.show();
    QTest::qWait(350);
    auto* tree = view.findChild<QTreeView*>();
    const auto groupIndex = tree->model()->index(1, 0);
    const QRect row = tree->visualRect(groupIndex);
    const auto arrowImage = tree->viewport()->grab(row.adjusted(row.width() - 40, 6, -5, -6)).toImage();
    // Compare the same row with/without children: the chevron must be visible even below 260 px.
    auto* childPage = view.findChild<NStackedWidget*>()->widget(2);
    view.removeNavigationNode(key(childPage));
    QTest::qWait(350);
    QVERIFY(tree->viewport()->grab(row.adjusted(row.width() - 40, 6, -5, -6)).toImage() != arrowImage);
    auto* footerView = view.findChild<QListView*>("navigationFooterView");
    const QRect badgeRect(footerView->viewport()->width() - 42, 5, 28, 30);
    const QImage withBadge = footerView->viewport()->grab(badgeRect).toImage();
    view.setNodeKeyPoints(footer, 0);
    QTest::qWait(30);
    QVERIFY(footerView->viewport()->grab(badgeRect).toImage() != withBadge);
}

void TestNNavigation::backButtonHistoryAndGuards() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    auto* page = new GuardedPage;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Editor", page, icon);
    QVERIFY(!view.isBackButtonVisible());
    view.setBackButtonVisible(true);
    view.show();
    QTest::qWait(30);
    auto* back = view.findChild<NToolButton*>("navigationBackButton");
    QVERIFY(back);
    QVERIFY(view.isBackButtonVisible());
    QVERIFY(back->isVisible());
    QVERIFY(!back->isEnabled());
    QVERIFY(!back->accessibleName().isEmpty());
    view.navigateTo(key(page));
    QVERIFY(back->isEnabled());
    QSignalSpy returned(&view, &NNavigationView::routeBack);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    page->leaveAllowed = false;
    QTest::mouseClick(back, Qt::LeftButton);
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), 1);
    QCOMPARE(returned.size(), 0);
    QVERIFY(back->isEnabled());
    page->leaveAllowed = true;
    QTest::mouseClick(back, Qt::LeftButton);
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(returned.size(), 1);
    QCOMPARE(invoked.size(), 0);
    QVERIFY(!back->isEnabled());
    view.navigateTo(key(page));
    view.clearNavigationHistory();
    QVERIFY(!back->isEnabled());
    view.navigateTo(key(home));
    QVERIFY(back->isEnabled());
    view.removeNavigationNode(key(page));
    QVERIFY(!back->isEnabled());
    view.setBackButtonVisible(false);
    QVERIFY(back->isHidden());
}

void TestNNavigation::backButtonPaneModes() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    auto* page = new QWidget;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Page", page, icon);
    view.navigateTo(key(page));
    view.setBackButtonVisible(true);
    view.show();
    auto* back = view.findChild<NToolButton*>("navigationBackButton");
    QVERIFY(back);
    for (auto mode : {NNavigationType::Compact, NNavigationType::Minimal}) {
        view.setDisplayMode(mode);
        view.setPaneOpen(true);
        QTest::qWait(320);
        QTest::mouseClick(back, Qt::LeftButton);
        QVERIFY(!view.isPaneOpen());
        QCOMPARE(view.currentWidget(), page);
        QCOMPARE(view.historyCount(), 1);
        QTest::qWait(320);
        QVERIFY(back->isVisible());
        QVERIFY(view.findChild<NNavigationBar*>()->rect().contains(back->geometry()));
    }
    QTest::mouseClick(back, Qt::LeftButton);
    QCOMPARE(view.currentWidget(), home);
    QVERIFY(!back->isEnabled());
    view.setPaneOpen(true);
    QVERIFY(back->isEnabled());
    QTest::mouseClick(back, Qt::LeftButton);
    QVERIFY(!view.isPaneOpen());
    QCOMPARE(view.historyCount(), 0);
}

void TestNNavigation::backShortcutIsScoped() {
    QWidget window;
    auto* layout = new QHBoxLayout(&window);
    auto* first = new NNavigationView(&window);
    auto* second = new NNavigationView(&window);
    auto* outside = new NLineEdit(&window);
    layout->addWidget(first);
    layout->addWidget(second);
    layout->addWidget(outside);
    for (auto* view : {first, second}) {
        configure(*view);
        view->addPageNode("Home", new QWidget, icon);
        auto* input = new NLineEdit;
        view->addPageNode("Editor", input, icon);
        view->navigateTo(key(input));
    }
    window.show();
    window.activateWindow();
    QTest::qWait(50);
    outside->setFocus();
    QTest::keyClick(outside, Qt::Key_Left, Qt::AltModifier);
    QCOMPARE(first->historyCount(), 1);
    QCOMPARE(second->historyCount(), 1);
    auto* input = first->currentWidget();
    input->setFocus();
    QTest::keyClick(input, Qt::Key_Left, Qt::AltModifier);
    QCOMPARE(first->historyCount(), 0);
    QCOMPARE(second->historyCount(), 1);
    second->setDisplayMode(NNavigationType::Compact);
    second->setPaneOpen(true);
    input = second->currentWidget();
    input->setFocus();
    QTest::keyClick(input, Qt::Key_Left, Qt::AltModifier);
    QVERIFY(!second->isPaneOpen());
    QCOMPARE(second->historyCount(), 1);
    QTest::keyClick(input, Qt::Key_Left, Qt::AltModifier);
    QCOMPARE(second->historyCount(), 0);
}

void TestNNavigation::standaloneBarBackButton() {
    NNavigationBar bar;
    QWidget home, page;
    bar.addPageNode("Home", &home, icon);
    bar.addPageNode("Page", &page, icon);
    bar.navigateTo(key(&page));
    bar.setBackButtonVisible(true);
    bar.show();
    QTest::qWait(30);
    auto* back = bar.findChild<NToolButton*>("navigationBackButton");
    QVERIFY(back);
    QTest::mouseClick(back, Qt::LeftButton);
    QCOMPARE(bar.router()->currentRouteKey(), key(&home));
    QVERIFY(!back->isEnabled());
}

void TestNNavigation::actionNodesDoNotNavigate() {
    NNavigationView view;
    configure(view);
    QString action;
    QSignalSpy added(&view, &NNavigationView::navigationNodeAdded);
    QCOMPARE(view.addActionNode("Refresh", action, icon), NNavigationType::Success);
    QCOMPARE(view.count(), 0);
    QVERIFY(!view.router()->containsPage(action));
    QCOMPARE(added.first().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::ActionNode);
    QVERIFY(!added.first().at(2).value<QWidget*>());
    auto* home = new QWidget;
    auto* document = new QWidget;
    view.addPageNode("Home", home, icon);
    view.addPageNode("Document", document, icon);
    view.navigateTo(key(document));
    view.show();
    QTest::qWait(30);
    auto* tree = view.findChild<QTreeView*>();
    const auto actionIndex = tree->model()->index(0, 0);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    view.setNodeKeyPoints(action, 3);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(actionIndex).center());
    tree->setCurrentIndex(actionIndex);
    QTest::keyClick(tree, Qt::Key_Return);
    QTest::keyClick(tree, Qt::Key_Space);
    QCOMPARE(invoked.size(), 3);
    QCOMPARE(selected.size(), 0);
    QCOMPARE(view.currentWidget(), document);
    QCOMPARE(view.historyCount(), 1);
    QCOMPARE(view.count(), 2);
    QCOMPARE(view.getNodeKeyPoints(action), 3);
    QVERIFY(!tree->selectionModel()->isSelected(actionIndex));
    QVERIFY(tree->selectionModel()->isSelected(tree->model()->index(2, 0)));
    view.navigateTo(action);
    view.replaceRoute(action);
    view.navigateTo(action);
    QCOMPARE(invoked.size(), 3);
    QCOMPARE(view.currentWidget(), document);
    QCOMPARE(view.historyCount(), 1);
    view.navigateBack();
    QCOMPARE(view.currentWidget(), home);
}

void TestNNavigation::actionOnlyCompactMenu() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group, nested, action, nestedAction;
    view.addExpanderNode("Actions", group, icon);
    QCOMPARE(view.addActionNode("Refresh", action, group, NFilledIconType::ArrowClockwise16Filled), NNavigationType::Success);
    view.addExpanderNode("More actions", nested, group, icon);
    QCOMPARE(view.addActionNode("Export", nestedAction, nested, icon), NNavigationType::Success);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    QTest::qWait(350);
    auto* tree = view.findChild<QTreeView*>();
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(tree->model()->index(1, 0)).center());
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QCOMPARE(menu->actions().size(), 2);
    auto* item = menu->actions().first();
    auto* submenu = menu->actions().last()->menu();
    QVERIFY(submenu);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    item->trigger();
    submenu->actions().first()->trigger();
    QCOMPARE(invoked.size(), 2);
    QCOMPARE(selected.size(), 0);
    QCOMPARE(view.currentWidget(), home);
    view.setNodeTitle(action, "Reload");
    QCOMPARE(item->text(), QString("Reload"));
    view.setNodeEnabled(action, false);
    QVERIFY(!item->isEnabled());
    item->trigger();
    QCOMPARE(invoked.size(), 2);
    view.setNodeVisible(action, false);
    QVERIFY(!item->isVisible());
    menu->close();
}

void TestNNavigation::actionNodeStateAndLifetime() {
    NNavigationView view;
    configure(view);
    auto* page = new QWidget;
    view.addPageNode("Home", page, icon);
    QString group, action, rootAction;
    view.addExpanderNode("Tools", group, icon);
    QCOMPARE(view.addActionNode("Refresh", action, group, icon), NNavigationType::Success);
    QCOMPARE(view.addActionNode("Root action", rootAction, NFilledIconType::Folder16Filled), NNavigationType::Success);
    auto* tree = view.findChild<QTreeView*>();
    QAbstractItemModelTester tester(tree->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
    QSignalSpy moved(&view, &NNavigationView::navigationNodeMoved);
    QCOMPARE(view.moveNavigationNode(action, QString(), 1), NNavigationType::Success);
    QCOMPARE(moved.first().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::ActionNode);
    QCOMPARE(view.moveNavigationNode(action, group), NNavigationType::Success);
    QString invalid = "unchanged";
    QCOMPARE(view.addActionNode("Bad parent", invalid, action, icon), NNavigationType::TargetNodeTypeError);
    QCOMPARE(invalid, QString("unchanged"));
    view.setNodeKeyPoints(action, 3);
    QCOMPARE(view.getNodeKeyPoints(action), 3);
    view.show();
    QTest::qWait(30);
    auto* search = view.findChild<NAutoSuggestBox*>();
    auto* popup = view.findChild<QWidget*>("NAutoSuggestPopup");
    QVERIFY(popup);
    auto* results = popup->findChild<QListView*>();
    QVERIFY(results);
    search->setFocus();
    search->setText("Refresh");
    QTRY_COMPARE(results->model()->rowCount(), 1);
    view.setNodeEnabled(group, false);
    QTRY_COMPARE(results->model()->rowCount(), 0);
    view.setNodeEnabled(group, true);
    view.setNodeVisible(group, false);
    QTRY_COMPARE(results->model()->rowCount(), 0);
    view.setNodeVisible(group, true);
    QTRY_COMPARE(results->model()->rowCount(), 1);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy removed(&view, &NNavigationView::navigationNodeRemoved);
    connect(&view, &NNavigationView::itemInvoked, &view, [&](auto type, const QString& key) {
        if (type == NNavigationType::ActionNode) view.removeNavigationNode(key);
    });
    auto* input = search->findChild<NLineEdit*>();
    QVERIFY(input);
    QTest::keyClick(input, Qt::Key_Down);
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(removed.first().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::ActionNode);
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), 0);
    QVERIFY(!view.isNodeVisible(action));
}

void TestNNavigation::expanderPageActivation() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    auto* overview = new QWidget;
    QString group;
    QSignalSpy added(&view, &NNavigationView::navigationNodeAdded);
    QCOMPARE(view.addExpanderNode("Projects", overview, group, icon), NNavigationType::Success);
    QCOMPARE(group, key(overview));
    QCOMPARE(added.size(), 1);
    QCOMPARE(added.first().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::ExpanderNode);
    QCOMPARE(added.first().at(2).value<QWidget*>(), overview);
    auto* child = new QWidget;
    view.addPageNode("Document", child, group, icon);
    view.show();
    QTest::qWait(30);
    auto* tree = view.findChild<QTreeView*>();
    const auto index = tree->model()->index(1, 0);
    const auto arrow = [&] { const auto r = tree->visualRect(index); return QPoint(r.right() - 20, r.center().y()); };
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, arrow());
    QVERIFY(tree->isExpanded(index));
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(invoked.size(), 0);
    QTest::qWait(300);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(index).center());
    QCOMPARE(view.currentWidget(), overview);
    QVERIFY(tree->isExpanded(index));
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(selected.size(), 1);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, arrow());
    QVERIFY(!tree->isExpanded(index));
    QCOMPARE(view.currentWidget(), overview);
    QCOMPARE(invoked.size(), 1);
    view.navigateTo(key(child));
    QTest::qWait(300);
    tree->setCurrentIndex(index);
    QTest::keyClick(tree, Qt::Key_Left);
    QVERIFY(!tree->isExpanded(index));
    QCOMPARE(view.currentWidget(), child);
    QTest::keyClick(tree, Qt::Key_Right);
    QVERIFY(tree->isExpanded(index));
    QCOMPARE(view.currentWidget(), child);
    QTest::keyClick(tree, Qt::Key_Return);
    QCOMPARE(view.currentWidget(), overview);
    const int history = view.historyCount();
    QTest::keyClick(tree, Qt::Key_Space);
    QCOMPARE(view.historyCount(), history);
    QCOMPARE(invoked.size(), 3);
    view.navigateBack();
    QCOMPARE(view.currentWidget(), child);
    view.replaceRoute(group);
    QCOMPARE(view.currentWidget(), overview);
    QCOMPARE(view.historyCount(), history - 1);
}

void TestNNavigation::expanderPageGuardsAndLifetime() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    auto* overview = new GuardedPage;
    overview->enterAllowed = false;
    QString parent, group;
    view.addExpanderNode("Parent", parent, icon);
    QCOMPARE(view.addExpanderNode("Projects", overview, group, parent, NFilledIconType::Folder16Filled), NNavigationType::Success);
    auto* child = new QWidget;
    view.addPageNode("Child", child, group, icon);
    auto* tree = view.findChild<QTreeView*>();
    QAbstractItemModelTester tester(tree->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
    view.navigateTo(group);
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(view.historyCount(), 0);
    overview->enterAllowed = true;
    view.navigateTo(group);
    QCOMPARE(view.currentWidget(), overview);
    QCOMPARE(overview->enters, 1);
    QCOMPARE(view.moveNavigationNode(group, QString(), 0), NNavigationType::Success);
    QCOMPARE(view.currentWidget(), overview);
    QCOMPARE(view.getNodeParentKey(key(child)), group);
    QString invalid = "unchanged";
    QCOMPARE(view.addExpanderNode("Duplicate", overview, invalid, icon), NNavigationType::PageInvalid);
    QCOMPARE(view.addExpanderNode("Null", nullptr, invalid, icon), NNavigationType::PageInvalid);
    auto* unused = new QWidget;
    QCOMPARE(view.addExpanderNode("Bad parent", unused, invalid, key(home), icon), NNavigationType::TargetNodeTypeError);
    QCOMPARE(invalid, QString("unchanged"));
    delete unused;
    QSignalSpy removed(&view, &NNavigationView::navigationNodeRemoved);
    delete overview;
    QCOMPARE(view.count(), 1);
    QCOMPARE(removed.size(), 2);
    QCOMPARE(removed.first().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::ExpanderNode);
    QCOMPARE(view.currentWidget(), home);
    QVERIFY(!view.router()->containsPage(group));
}

void TestNNavigation::expanderPageCompactMenu() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group, nested;
    auto* overview = new QWidget;
    auto* nestedPage = new QWidget;
    QCOMPARE(view.addExpanderNode("Projects", overview, group, NFilledIconType::Folder16Filled), NNavigationType::Success);
    QCOMPARE(view.addExpanderNode("Nested", nestedPage, nested, group, icon), NNavigationType::Success);
    view.addPageNode("Child", new QWidget, nested, icon);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    QTest::qWait(350);
    auto* tree = view.findChild<QTreeView*>();
    tree->setCurrentIndex(tree->model()->index(1, 0));
    QTest::keyClick(tree, Qt::Key_Return);
    auto* menu = qobject_cast<NMenu*>(QApplication::activePopupWidget());
    QVERIFY(menu);
    QCOMPARE(menu->actions().first()->data().toString(), group);
    QCOMPARE(menu->actions().first()->text(), QString("Projects"));
    auto* submenu = menu->actions().last()->menu();
    QVERIFY(submenu);
    QCOMPARE(submenu->actions().first()->data().toString(), nested);
    submenu->actions().first()->trigger();
    QCOMPARE(view.currentWidget(), nestedPage);
    menu->actions().first()->trigger();
    QCOMPARE(view.currentWidget(), overview);
    menu->close();
    view.setDisplayMode(NNavigationType::Maximal);
    QTest::qWait(350);
    auto* search = view.findChild<NAutoSuggestBox*>();
    search->setText("Projects");
    auto* popup = view.findChild<QWidget*>("NAutoSuggestPopup");
    QVERIFY(popup);
    auto* results = popup->findChild<QListView*>();
    QVERIFY(results);
    QTRY_COMPARE(results->model()->rowCount(), 1);
    view.setNodeEnabled(group, false);
    QTRY_COMPARE(results->model()->rowCount(), 0);
}

void TestNNavigation::decorativeNodesDoNotNavigate() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    auto* page = new QWidget;
    view.addPageNode("Home", home, icon);
    QSignalSpy added(&view, &NNavigationView::navigationNodeAdded);
    QString header, separator;
    QCOMPARE(view.addHeaderNode("Library", header), NNavigationType::Success);
    QCOMPARE(view.addSeparatorNode(separator), NNavigationType::Success);
    QCOMPARE(added.size(), 2);
    QCOMPARE(added.at(0).at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::HeaderNode);
    QCOMPARE(added.at(1).at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::SeparatorNode);
    QVERIFY(added.at(0).at(2).value<QWidget*>() == nullptr);
    QCOMPARE(view.count(), 1);
    view.addPageNode("Documents", page, icon);
    QVERIFY(!view.router()->containsPage(header));
    QVERIFY(!view.router()->containsPage(separator));
    view.show();
    QTest::qWait(30);
    auto* tree = view.findChild<QTreeView*>();
    auto* model = tree->model();
    QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    for (int row : {1, 2}) {
        const auto index = model->index(row, 0);
        QVERIFY(!(model->flags(index) & Qt::ItemIsSelectable));
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(index).center());
        tree->selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
        QTest::keyClick(tree, Qt::Key_Return);
        QTest::keyClick(tree, Qt::Key_Space);
    }
    view.replaceRoute(header);
    view.navigateTo(separator);
    view.navigateTo(header);
    QCOMPARE(invoked.size(), 0);
    QCOMPARE(selected.size(), 0);
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(view.historyCount(), 0);
    tree->setCurrentIndex(model->index(0, 0));
    QTest::keyClick(tree, Qt::Key_Down);
    QCOMPARE(tree->currentIndex(), model->index(3, 0));
    QTest::keyClick(tree, Qt::Key_Return);
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(invoked.size(), 1);
    auto* search = view.findChild<NAutoSuggestBox*>();
    search->setFocus();
    search->setText("Library");
    auto* results = view.findChild<QWidget*>("NAutoSuggestPopup")->findChild<QListView*>();
    QCOMPARE(results->model()->rowCount(), 0);
}

void TestNNavigation::accessibleTreeSelectionFollowsLogicalOrder() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    NNavigationBar bar;
    bar.setAnimationEnabled(false);
    QString group, first, second, last;
    bar.addExpanderNode("Group", group, icon);
    bar.addActionNode("First", first, group, icon);
    bar.addActionNode("Second", second, group, icon);
    bar.addActionNode("Last", last, icon);
    bar.expandNavigationNode(group);
    auto* tree = bar.findChild<QTreeView*>();
    QVERIFY(tree);
    auto* root = QAccessible::queryAccessibleInterface(tree);
    QVERIFY(root);
    auto* selection = root->selectionInterface();
    QVERIFY(selection);
    auto* model = tree->model();
    auto* selected = tree->selectionModel();
    const QModelIndex parent = model->index(0, 0);
    auto verify = [&](const QStringList& names) {
        // Presentation changes can clear selection. Reapply in reverse tree order.
        selected->clearSelection();
        if (!names.isEmpty()) {
            selected->select(model->index(1, 0), QItemSelectionModel::Select);
            selected->select(model->index(1, 0, parent), QItemSelectionModel::Select);
            selected->select(model->index(0, 0, parent), QItemSelectionModel::Select);
        }
        QCOMPARE(selection->selectedItemCount(), names.size());
        const auto items = selection->selectedItems();
        QCOMPARE(items.size(), names.size());
        for (int i = 0; i < names.size(); ++i) {
            QCOMPARE(items.at(i)->text(QAccessible::Name), names.at(i));
            QVERIFY(items.at(i)->state().selected);
            QCOMPARE(root->child(root->indexOfChild(items.at(i))), items.at(i));
        }
    };
    verify({"First", "Second", "Last"});
    bar.setNodeVisible(first, false);
    verify({"Second", "Last"});
    bar.collapseNavigationNode(group);
    verify({"Last"});
    verify({});
#else
    QSKIP("Requires QAccessibleSelectionInterface");
#endif
}

void TestNNavigation::accessibleFooterSelectionFollowsLogicalOrder() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    NNavigationBar bar;
    bar.setAnimationEnabled(false);
    QString first, second, third, last;
    bar.addFooterNode("First", first, 0, icon);
    bar.addFooterNode("Second", second, 0, icon);
    bar.addFooterNode("Third", third, 0, icon);
    bar.addFooterNode("Last", last, 0, icon);
    auto* footer = bar.findChild<QListView*>("navigationFooterView");
    QVERIFY(footer);
    auto* root = QAccessible::queryAccessibleInterface(footer);
    QVERIFY(root);
    auto* selection = root->selectionInterface();
    QVERIFY(selection);
    auto* model = footer->model();
    auto* selected = footer->selectionModel();
    auto verify = [&](const QStringList& names) {
        QCOMPARE(selection->selectedItemCount(), names.size());
        const auto items = selection->selectedItems();
        QCOMPARE(items.size(), names.size());
        for (int i = 0; i < names.size(); ++i) {
            QCOMPARE(items.at(i)->text(QAccessible::Name), names.at(i));
            QVERIFY(items.at(i)->state().selected);
        }
    };
    verify({});
    selected->select(model->index(3, 0), QItemSelectionModel::ClearAndSelect);
    selected->select(QItemSelection(model->index(0, 0), model->index(2, 0)), QItemSelectionModel::Select);
    verify({"First", "Second", "Third", "Last"});
    bar.setNodeVisible(second, false);
    verify({"First", "Third", "Last"});
    QCOMPARE(bar.moveNavigationNode(last, 0), NNavigationType::Success);
    verify({"Last", "First", "Third"});
    bar.removeNavigationNode(first);
    verify({"Last", "Third"});
    selected->clearSelection();
    verify({});
#else
    QSKIP("Requires QAccessibleSelectionInterface");
#endif
}

void TestNNavigation::decorativeNodeStateAndStructure() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString header, separator, group, childHeader;
    view.addHeaderNode("Main", header);
    view.addSeparatorNode(separator);
    view.addExpanderNode("Group", group, icon);
    view.addHeaderNode("Children", childHeader, group);
    auto* tree = view.findChild<QTreeView*>();
    auto* model = tree->model();
    QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    const QPersistentModelIndex headerIndex(model->index(1, 0));
    const QPersistentModelIndex separatorIndex(model->index(2, 0));
    const QPersistentModelIndex groupIndex(model->index(3, 0));
    QCOMPARE(view.count(), 1);
    QVERIFY(view.setNodeTitle(header, "Renamed"));
    QCOMPARE(headerIndex.data(Qt::AccessibleTextRole).toString(), QString("Renamed"));
    QVERIFY(!view.setNodeTitle(separator, "Not a title"));
    QVERIFY(!view.setNodeIcon(header, icon));
    QVERIFY(!view.setNodeIcon(separator, NFilledIconType::Home16Filled));
    view.setNodeKeyPoints(header, 7);
    QCOMPARE(view.getNodeKeyPoints(header), -1);
    QString invalid = "unchanged";
    QCOMPARE(view.addSeparatorNode(invalid, "missing"), NNavigationType::TargetNodeInvalid);
    QCOMPARE(view.addHeaderNode("Invalid", invalid, header), NNavigationType::TargetNodeTypeError);
    QCOMPARE(invalid, QString("unchanged"));
    view.show();
    QTest::qWait(30);
    view.setDisplayMode(NNavigationType::Compact);
    QVERIFY(tree->isRowHidden(headerIndex.row(), headerIndex.parent()));
    QVERIFY(!tree->isRowHidden(separatorIndex.row(), separatorIndex.parent()));
    QVERIFY(view.isNodeVisible(header));
    QVERIFY(view.setNodeVisible(header, true));
    QVERIFY(tree->isRowHidden(headerIndex.row(), headerIndex.parent()));
    view.setNodeVisible(header, false);
    view.setDisplayMode(NNavigationType::Maximal);
    QVERIFY(tree->isRowHidden(headerIndex.row(), headerIndex.parent()));
    view.setNodeVisible(header, true);
    QVERIFY(!tree->isRowHidden(headerIndex.row(), headerIndex.parent()));
    QSignalSpy moved(&view, &NNavigationView::navigationNodeMoved);
    QCOMPARE(view.moveNavigationNode(header, group, 0), NNavigationType::Success);
    QCOMPARE(headerIndex.parent(), QModelIndex(groupIndex));
    QCOMPARE(moved.last().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::HeaderNode);
    QCOMPARE(view.moveNavigationNode(separator, group), NNavigationType::Success);
    QCOMPARE(moved.last().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::SeparatorNode);
    QSignalSpy removed(&view, &NNavigationView::navigationNodeRemoved);
    view.removeNavigationNode(group);
    QVERIFY(!headerIndex.isValid());
    QVERIFY(!separatorIndex.isValid());
    QCOMPARE(removed.size(), 4);
    QCOMPARE(removed.at(1).at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::HeaderNode);
    QCOMPARE(removed.at(3).at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::SeparatorNode);
    QCOMPARE(view.count(), 1);
}

void TestNNavigation::decorativeNodesInCompactMenu() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group, header, separator, secondHeader;
    view.addExpanderNode("Group", group, icon);
    view.addHeaderNode("Primary", header, group);
    auto* first = new QWidget;
    view.addPageNode("First", first, group, icon);
    view.addSeparatorNode(separator, group);
    view.addHeaderNode("Secondary", secondHeader, group);
    view.addPageNode("Second", new QWidget, group, icon);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    QTest::qWait(350);
    auto* tree = view.findChild<QTreeView*>();
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(tree->model()->index(1, 0)).center());
    auto* menu = view.findChild<NMenu*>();
    QVERIFY(menu && menu->isVisible());
    QCOMPARE(menu->actions().size(), 5);
    auto* headerAction = menu->actions().at(0);
    auto* separatorAction = menu->actions().at(2);
    QVERIFY(!headerAction->isEnabled());
    QVERIFY(separatorAction->isSeparator());
    menu->setLightSeparatorColor(Qt::red);
    menu->setDarkSeparatorColor(Qt::red);
    QTest::qWait(200);
    const QRect separatorRect = menu->actionGeometry(separatorAction);
    QVERIFY(!separatorRect.isEmpty());
    const QImage menuImage = menu->grab().toImage();
    const qreal dpr = menuImage.devicePixelRatio();
    const QRect pixels(qRound(separatorRect.x() * dpr), qRound(separatorRect.y() * dpr),
                       qRound(separatorRect.width() * dpr), qRound(separatorRect.height() * dpr));
    QVERIFY2(colorPixels(menuImage.copy(pixels), Qt::red) > 0,
             "Compact menu separator must paint within its own action rectangle");
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    headerAction->trigger();
    separatorAction->trigger();
    QCOMPARE(invoked.size(), 0);
    view.setNodeTitle(header, "Updated header");
    QCOMPARE(headerAction->text(), QString("Updated header"));
    view.setNodeEnabled(header, true);
    QVERIFY(!headerAction->isEnabled());
    view.setNodeVisible(header, false);
    view.setNodeVisible(separator, false);
    QVERIFY(!headerAction->isVisible());
    QVERIFY(!separatorAction->isVisible());
    view.setNodeVisible(header, true);
    QVERIFY(headerAction->isVisible());
    menu->setActiveAction(nullptr);
    QTest::keyClick(menu, Qt::Key_Down);
    QCOMPARE(menu->activeAction(), menu->actions().at(1));
    menu->actions().at(1)->trigger();
    QCOMPARE(view.currentWidget(), first);
    QCOMPARE(invoked.size(), 1);
    menu->close();
}

void TestNNavigation::decorativeNodePainting_data() {
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void TestNNavigation::decorativeNodePainting() {
    QFETCH(bool, dark);
    const auto previousTheme = nTheme->themeMode();
    nTheme->setThemeMode(dark ? NThemeType::Dark : NThemeType::Light);
    NNavigationView view;
    configure(view);
    QString header, separator;
    view.addHeaderNode("Workspace", header);
    view.addSeparatorNode(separator);
    view.addPageNode("Home", new QWidget, icon);
    view.show();
    QTest::qWait(30);
    auto* tree = view.findChild<QTreeView*>();
    const auto headerIndex = tree->model()->index(0, 0);
    const auto separatorIndex = tree->model()->index(1, 0);
    QCOMPARE(tree->visualRect(headerIndex).height(), 32);
    QCOMPARE(tree->visualRect(separatorIndex).height(), 12);
    const auto render = [&](const QModelIndex& index, bool highlighted) {
        QImage image(280, tree->visualRect(index).height(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setFont(tree->font());
        QStyleOptionViewItem option;
        option.initFrom(tree);
        option.index = index;
        option.rect = image.rect();
        option.state = highlighted ? QStyle::State_Selected | QStyle::State_MouseOver : QStyle::State_None;
        tree->style()->drawControl(QStyle::CE_ItemViewItem, &option, &painter, tree);
        return image;
    };
    for (const auto& index : {headerIndex, separatorIndex}) {
        const QImage normal = render(index, false);
        QCOMPARE(render(index, true), normal);
        bool hasInk = false;
        for (int y = 0; y < normal.height(); ++y)
            for (int x = 0; x < normal.width(); ++x) hasInk |= normal.pixelColor(x, y).alpha() > 0;
        QVERIFY(hasInk);
    }
    NMenu menu;
    const auto renderMenuHeader = [&](QFont::Weight weight) {
        QImage image(200, 32, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setFont(menu.font());
        QStyleOptionMenuItem option;
        option.initFrom(&menu);
        option.rect = image.rect();
        option.text = "Workspace";
        option.state = QStyle::State_None;
        option.font = menu.font();
        option.font.setWeight(weight);
        menu.style()->drawControl(QStyle::CE_MenuItem, &option, &painter, &menu);
        return image;
    };
    QVERIFY(renderMenuHeader(QFont::Normal) != renderMenuHeader(QFont::DemiBold));
    nTheme->setThemeMode(previousTheme);
}

void TestNNavigation::moveRowsPreservesPagesAndIndexes() {
    NNavigationView view;
    configure(view);
    auto* first = new GuardedPage;
    auto* second = new GuardedPage;
    auto* third = new GuardedPage;
    view.addPageNode("First", first, icon);
    view.addPageNode("Second", second, icon);
    view.addPageNode("Third", third, icon);
    view.navigateTo(key(second));
    auto* tree = view.findChild<QTreeView*>();
    auto* model = tree->model();
    QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    const QPersistentModelIndex moved(model->index(1, 0)), sibling(model->index(2, 0));
    QSignalSpy reset(model, &QAbstractItemModel::modelReset);
    QSignalSpy routes(&view, &NNavigationView::routeChanged);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    const int history = view.historyCount(), enters = second->enters, leaves = second->leaves;
    QVERIFY(model->moveRow({}, 1, {}, 3));
    QCOMPARE(moved.row(), 2);
    QCOMPARE(moved.data().toString(), QString("Second"));
    QCOMPARE(sibling.row(), 1);
    QCOMPARE(view.currentWidget(), second);
    QCOMPARE(view.currentIndex(), 1);
    QCOMPARE(view.historyCount(), history);
    QCOMPARE(second->enters, enters);
    QCOMPARE(second->leaves, leaves);
    QCOMPARE(reset.size(), 0);
    QCOMPARE(routes.size(), 0);
    QCOMPARE(selected.size(), 0);
    QVERIFY(model->moveRow({}, 2, {}, 0));
    QCOMPARE(moved.row(), 0);
    view.navigateBack();
    QCOMPARE(view.currentWidget(), first);
}

void TestNNavigation::moveNodeValidatesTargets() {
    NNavigationView view;
    configure(view);
    auto* page = new QWidget;
    view.addPageNode("Page", page, icon);
    QString group, nested, footer;
    view.addExpanderNode("Group", group, icon);
    view.addExpanderNode("Nested", nested, group, icon);
    view.addFooterNode("Footer", footer, 0, icon);
    QSignalSpy moved(&view, &NNavigationView::navigationNodeMoved);
    QSignalSpy added(&view, &NNavigationView::navigationNodeAdded);
    QSignalSpy removed(&view, &NNavigationView::navigationNodeRemoved);
    QCOMPARE(view.moveNavigationNode("missing", 0), NNavigationType::TargetNodeInvalid);
    QCOMPARE(view.moveNavigationNode(key(page), "missing", 0), NNavigationType::TargetNodeInvalid);
    QCOMPARE(view.moveNavigationNode(group, key(page)), NNavigationType::TargetNodeTypeError);
    QCOMPARE(view.moveNavigationNode(group, footer), NNavigationType::TargetNodeTypeError);
    QCOMPARE(view.moveNavigationNode(footer, group), NNavigationType::TargetNodeTypeError);
    QCOMPARE(view.moveNavigationNode(group, group), NNavigationType::TargetNodeCycleError);
    QCOMPARE(view.moveNavigationNode(group, nested), NNavigationType::TargetNodeCycleError);
    QCOMPARE(view.moveNavigationNode(key(page), -2), NNavigationType::TargetNodeIndexError);
    QCOMPARE(view.moveNavigationNode(key(page), 2), NNavigationType::TargetNodeIndexError);
    QCOMPARE(view.moveNavigationNode(key(page), nested, 1), NNavigationType::TargetNodeIndexError);
    QCOMPARE(view.moveNavigationNode(key(page), 0), NNavigationType::Success);
    QCOMPARE(moved.size(), 0);
    QCOMPARE(view.moveNavigationNode(key(page), -1), NNavigationType::Success);
    QCOMPARE(view.getNodeIndex(key(page)), 1);
    QVERIFY(view.getNodeParentKey(key(page)).isEmpty());
    QCOMPARE(moved.size(), 1);
    QCOMPARE(moved.last().at(1).toString(), key(page));
    QCOMPARE(moved.last().at(3).toInt(), 1);
    QCOMPARE(view.moveNavigationNode(key(page), nested), NNavigationType::Success);
    QCOMPARE(view.getNodeIndex(key(page)), 0);
    QCOMPARE(view.getNodeParentKey(key(page)), nested);
    QCOMPARE(moved.last().at(2).toString(), nested);
    QCOMPARE(added.size(), 0);
    QCOMPARE(removed.size(), 0);
    QCOMPARE(view.getNodeIndex("missing"), -1);
    QVERIFY(view.getNodeParentKey("missing").isEmpty());

    QString deep;
    view.addExpanderNode("Deep", deep, icon);
    for (int depth = 2; depth <= 9; ++depth) {
        QString next;
        QCOMPARE(view.addExpanderNode(QString::number(depth), next, deep, icon), NNavigationType::Success);
        deep = next;
    }
    const int before = moved.size();
    QCOMPARE(view.moveNavigationNode(group, deep), NNavigationType::TargetNodeDepthLimit);
    QCOMPARE(moved.size(), before);
    QVERIFY(view.getNodeParentKey(group).isEmpty());
    QCOMPARE(view.moveNavigationNode(key(page), deep), NNavigationType::Success);
    QCOMPARE(view.getNodeParentKey(key(page)), deep);
}

void TestNNavigation::moveSubtreePreservesStateAndOwnership() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString source, nested, target;
    view.addExpanderNode("Source", source, icon);
    view.addExpanderNode("Nested", nested, source, icon);
    auto* page = new GuardedPage;
    auto* hidden = new QWidget;
    view.addPageNode("Find child", page, nested, icon);
    view.addPageNode("Hidden", hidden, nested, icon);
    view.addExpanderNode("Target", target, icon);
    view.setNodeVisible(key(hidden), false);
    view.setNodeEnabled(target, false);
    view.show();
    view.navigateTo(key(page));
    QTest::qWait(650);
    auto* tree = view.findChild<QTreeView*>();
    auto* model = tree->model();
    QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    const QPersistentModelIndex groupIndex(model->index(0, 0, model->index(1, 0)));
    const QPersistentModelIndex childIndex(model->index(0, 0, groupIndex));
    const QPersistentModelIndex hiddenIndex(model->index(1, 0, groupIndex));
    const QPersistentModelIndex targetIndex(model->index(2, 0));
    const int history = view.historyCount(), enters = page->enters, leaves = page->leaves;
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    QSignalSpy routes(&view, &NNavigationView::routeChanged);
    auto* search = view.findChild<NAutoSuggestBox*>();
    auto* results = view.findChild<QWidget*>("NAutoSuggestPopup")->findChild<QListView*>();
    search->setFocus();
    search->setText("Find");
    QTRY_COMPARE(results->model()->rowCount(), 1);
    QCOMPARE(view.moveNavigationNode(nested, target), NNavigationType::Success);
    QCOMPARE(groupIndex.parent(), QModelIndex(targetIndex));
    QCOMPARE(childIndex.parent(), QModelIndex(groupIndex));
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), history);
    QCOMPARE(page->enters, enters);
    QCOMPARE(page->leaves, leaves);
    QCOMPARE(selected.size(), 0);
    QCOMPARE(routes.size(), 0);
    QVERIFY(tree->isExpanded(groupIndex));
    QVERIFY(!tree->isExpanded(targetIndex));
    QCOMPARE(tree->currentIndex(), QModelIndex(targetIndex));
    QVERIFY(!(model->flags(childIndex) & Qt::ItemIsEnabled));
    QVERIFY(view.isNodeEnabled(key(page)));
    QVERIFY(tree->isRowHidden(hiddenIndex.row(), hiddenIndex.parent()));
    QTRY_COMPARE(results->model()->rowCount(), 0);
    view.setNodeEnabled(target, true);
    QTRY_COMPARE(results->model()->rowCount(), 1);
    view.removeNavigationNode(source);
    QVERIFY(groupIndex.isValid());
    QVERIFY(childIndex.isValid());
    QCOMPARE(view.currentWidget(), page);
    QVERIFY(view.router()->containsPage(key(page)));
    view.expandNavigationNode(target);
    QTest::qWait(350);
    QVERIFY(!tree->visualRect(childIndex).isEmpty());
    QCOMPARE(tree->currentIndex(), QModelIndex(childIndex));
    // Moving back to the root keeps descendants and their local visibility.
    view.setNodeVisible(target, false);
    search->setFocus();
    QTRY_COMPARE(results->model()->rowCount(), 0);
    QCOMPARE(view.moveNavigationNode(nested, QString(), 0), NNavigationType::Success);
    QCOMPARE(groupIndex.row(), 0);
    QVERIFY(!groupIndex.parent().isValid());
    QVERIFY(!view.isNodeVisible(key(hidden)));
    QTRY_COMPARE(results->model()->rowCount(), 1);
}

void TestNNavigation::moveFooterPreservesSelectionAndVisibility() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString selected, hidden, action;
    auto* page = new GuardedPage;
    view.addFooterNode("Settings", page, selected, 0, icon);
    view.addFooterNode("Hidden", hidden, 0, icon);
    view.addFooterNode("Help", action, 0, icon);
    view.setNodeVisible(hidden, false);
    view.navigateTo(selected);
    auto* footer = view.findChild<QListView*>("navigationFooterView");
    QAbstractItemModelTester tester(footer->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
    const QPersistentModelIndex index(footer->model()->index(0, 0));
    const int history = view.historyCount();
    QSignalSpy moved(&view, &NNavigationView::navigationNodeMoved);
    QCOMPARE(view.moveNavigationNode(hidden, 0), NNavigationType::Success);
    QCOMPARE(view.moveNavigationNode(selected, -1), NNavigationType::Success);
    QCOMPARE(index.row(), 2);
    QCOMPARE(footer->currentIndex(), QModelIndex(index));
    QVERIFY(footer->isRowHidden(0));
    QVERIFY(!footer->isRowHidden(1));
    QVERIFY(!footer->isRowHidden(2));
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), history);
    QCOMPARE(moved.size(), 2);
    QCOMPARE(moved.last().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::FooterNode);
    QVERIFY(view.getNodeParentKey(selected).isEmpty());
    QCOMPARE(view.moveNavigationNode(selected, QString()), NNavigationType::TargetNodeTypeError);
    QCOMPARE(view.moveNavigationNode(selected, 3), NNavigationType::TargetNodeIndexError);
}

void TestNNavigation::footerLayoutSyncsRowsBeyondHeightLimit() {
    NNavigationBar bar;
    auto* footer = bar.findChild<QListView*>("navigationFooterView");
    QVERIFY(footer);
    QStringList keys;
    for (int i = 0; i < 6; ++i) {
        QString key;
        QCOMPARE(bar.addFooterNode(QString::number(i), key, 0, icon), NNavigationType::Success);
        keys.append(key);
    }
    QCOMPARE(footer->height(), 120);
    QVERIFY(bar.setNodeVisible(keys.last(), false));
    QVERIFY(footer->isRowHidden(5));
    footer->setRowHidden(4, true);
    footer->setRowHidden(5, false);
    QVERIFY(bar.setNodeVisible(keys.first(), false));
    QVERIFY(footer->isRowHidden(0));
    QVERIFY(!footer->isRowHidden(4));
    QVERIFY(footer->isRowHidden(5));
    QCOMPARE(footer->height(), 120);
    QVERIFY(bar.setNodeVisible(keys.at(1), false));
    QVERIFY(bar.setNodeVisible(keys.at(2), false));
    QCOMPARE(footer->height(), 80);
    QCOMPARE(footer->model()->index(5, 0).data().toString(), QStringLiteral("5"));
}

void TestNNavigation::moveNodeRefreshesCompactMenu() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString first, second;
    view.addExpanderNode("First", first, icon);
    view.addExpanderNode("Second", second, icon);
    auto* page = new QWidget;
    view.addPageNode("Moved", page, first, icon);
    view.addPageNode("Existing", new QWidget, second, icon);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    QTest::qWait(350);
    auto* tree = view.findChild<QTreeView*>();
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(tree->model()->index(1, 0)).center());
    QPointer<NMenu> menu = view.findChild<NMenu*>();
    QVERIFY(menu && menu->isVisible());
    QCOMPARE(view.moveNavigationNode(key(page), second, 0), NNavigationType::Success);
    QTRY_VERIFY(menu.isNull());
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(tree->model()->index(2, 0)).center());
    menu = view.findChild<NMenu*>();
    QVERIFY(menu && menu->isVisible());
    QCOMPARE(menu->actions().size(), 2);
    QCOMPARE(menu->actions().first()->text(), QString("Moved"));
    menu->actions().first()->trigger();
    QCOMPARE(view.currentWidget(), page);
    menu->close();
}

void TestNNavigation::moveExpandedGroupAcrossCompactMode() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group, nested;
    view.addExpanderNode("Group", group, icon);
    view.addExpanderNode("Nested", nested, group, icon);
    auto* page = new QWidget;
    view.addPageNode("Child", page, nested, icon);
    view.navigateTo(key(page));
    QVERIFY(view.getNavigationNodeIsExpanded(nested));
    view.setDisplayMode(NNavigationType::Compact);
    const int history = view.historyCount();
    QCOMPARE(view.moveNavigationNode(nested, QString()), NNavigationType::Success);
    QVERIFY(!view.getNavigationNodeIsExpanded(nested));
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), history);
    view.setDisplayMode(NNavigationType::Maximal);
    QVERIFY(view.getNavigationNodeIsExpanded(nested));
    QCOMPARE(view.currentWidget(), page);
}

void TestNNavigation::nodeTitleUpdatesPresentation() {
    NNavigationView view;
    configure(view);
    auto* page = new QWidget;
    view.addPageNode("Original", page, icon);
    auto* tree = view.findChild<QTreeView*>();
    const auto index = tree->model()->index(0, 0);
    QSignalSpy changed(tree->model(), &QAbstractItemModel::dataChanged);
    QVERIFY(view.setNodeTitle(key(page), "Renamed"));
    QCOMPARE(index.data().toString(), QString("Renamed"));
    QCOMPARE(index.data(Qt::AccessibleTextRole).toString(), QString("Renamed"));
    QVERIFY(!changed.isEmpty());
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.historyCount(), 0);
}

void TestNNavigation::disabledGroupBlocksUserNavigation() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    auto* child = new QWidget;
    QString group;
    view.addPageNode("Home", home, icon);
    view.addExpanderNode("Group", group, icon);
    view.addPageNode("Child", child, group, icon);
    view.expandNavigationNode(group);
    view.show();
    QTest::qWait(250);
    auto* tree = view.findChild<QTreeView*>();
    const auto parent = tree->model()->index(1, 0);
    const auto index = tree->model()->index(0, 0, parent);
    QVERIFY(view.setNodeEnabled(group, false));
    QVERIFY(!(index.flags() & Qt::ItemIsEnabled));
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(index).center());
    tree->setCurrentIndex(index);
    QTest::keyClick(tree, Qt::Key_Return);
    auto* search = view.findChild<NAutoSuggestBox*>();
    emit search->suggestionClicked("Child", {{"NNodeType", "Stacked"}, {"NPageKey", key(child)}});
    QCOMPARE(view.currentWidget(), home);
    QCOMPARE(view.historyCount(), 0);
    view.navigateTo(key(child));
    QCOMPARE(view.currentWidget(), child);
    QVERIFY(view.setNodeEnabled(group, true));
    QVERIFY(index.flags() & Qt::ItemIsEnabled);
    QVERIFY(view.setNodeEnabled(key(child), false));
    QVERIFY(view.setNodeEnabled(group, false));
    QVERIFY(view.setNodeEnabled(group, true));
    QVERIFY(!(index.flags() & Qt::ItemIsEnabled));
    QVERIFY(!view.isNodeEnabled(key(child)));
}

void TestNNavigation::hiddenNodesKeepRouteAndCollapseState() {
    NNavigationView view;
    configure(view);
    QString group;
    view.addExpanderNode("Group", group, icon);
    auto* page = new QWidget;
    view.addPageNode("Child", page, group, icon);
    view.show();
    QTest::qWait(250);
    auto* tree = view.findChild<QTreeView*>();
    const auto parent = tree->model()->index(0, 0);
    const auto index = tree->model()->index(0, 0, parent);
    QVERIFY(view.setNodeVisible(key(page), false));
    QVERIFY(tree->isRowHidden(index.row(), parent));
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(view.currentRouteKey(), key(page));
    QCOMPARE(view.historyCount(), 0);
    view.collapseNavigationNode(group);
    view.expandNavigationNode(group);
    QVERIFY(tree->isRowHidden(index.row(), parent));
    QVERIFY(view.setNodeVisible(key(page), true));
    QVERIFY(!tree->isRowHidden(index.row(), parent));
    QVERIFY(tree->isExpanded(parent));
    QCOMPARE(tree->currentIndex(), index);
}

void TestNNavigation::liveSearchFollowsNodeState() {
    NNavigationView view;
    configure(view);
    auto* page = new QWidget;
    view.addPageNode("Find me", page, icon);
    view.show();
    QTest::qWait(20);
    auto* search = view.findChild<NAutoSuggestBox*>();
    auto* popup = view.findChild<QWidget*>("NAutoSuggestPopup");
    QVERIFY(popup);
    auto* results = popup->findChild<QListView*>();
    QVERIFY(results);
    search->setFocus();
    search->setText("Find");
    QTRY_COMPARE(results->model()->rowCount(), 1);
    QVERIFY(view.setNodeEnabled(key(page), false));
    QTRY_COMPARE(results->model()->rowCount(), 0);
    QVERIFY(view.setNodeEnabled(key(page), true));
    QTRY_COMPARE(results->model()->rowCount(), 1);
    QTest::qWait(350);
    QCOMPARE(results->model()->rowCount(), 1);
    QVERIFY(view.setNodeTitle(key(page), "Other"));
    QTRY_COMPARE(results->model()->rowCount(), 0);
    search->setText("Other");
    QTRY_COMPARE(results->model()->rowCount(), 1);
    QVERIFY(view.setNodeVisible(key(page), false));
    QTRY_COMPARE(results->model()->rowCount(), 0);
    QVERIFY(view.setNodeVisible(key(page), true));
    QTRY_COMPARE(results->model()->rowCount(), 1);
    auto* line = search->findChild<NLineEdit*>();
    QVERIFY(line);
    QTest::keyClick(line, Qt::Key_Escape);
    QTest::qWait(250);
    view.findChild<QTreeView*>()->setFocus();
    QTRY_VERIFY(!results->isVisible());
    QVERIFY(view.setNodeTitle(key(page), "Other renamed"));
    QTest::qWait(250);
    QVERIFY(!results->isVisible()); // 修改数据不能让已关闭的搜索弹窗重新出现。
}

void TestNNavigation::compactMenuFollowsNodeMutations() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString group;
    view.addExpanderNode("Group", group, icon);
    auto* page = new QWidget;
    view.addPageNode("Child", page, group, icon);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    QTest::qWait(300);
    auto* tree = view.findChild<QTreeView*>();
    const auto index = tree->model()->index(1, 0);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(index).center());
    auto* menu = view.findChild<NMenu*>();
    QVERIFY(menu);
    QVERIFY(menu->isVisible());
    QCOMPARE(menu->actions().size(), 1);
    auto* action = menu->actions().first();
    // Exercise a settled menu even if the platform selects a default action.
    menu->setActiveAction(nullptr);
    menu->resize(menu->sizeHint());
    const auto originalIcon = action->icon().cacheKey();
    const auto originalPixels = action->icon().pixmap(16, 16).toImage();
    QVERIFY(view.setNodeTitle(key(page), "Updated"));
    QCOMPARE(action->icon().cacheKey(), originalIcon);
    action->setIcon(QIcon());
    QVERIFY(view.setNodeTitle(key(page), "Restored"));
    QCOMPARE(action->icon().pixmap(16, 16).toImage(), originalPixels);
    const auto restoredIcon = action->icon().cacheKey();
    auto reenter = connect(action, &QAction::changed, &view, [&] {
        if (action->icon().cacheKey() != restoredIcon)
            view.setNodeTitle(key(page), "Updated");
    });
    QVERIFY(view.setNodeIcon(key(page), NFilledIconType::Settings16Filled));
    disconnect(reenter);
    QCOMPARE(action->text(), QString("Updated"));
    QVERIFY(action->icon().cacheKey() != restoredIcon);
    QCOMPARE(view.getNodeIcon(key(page)), NRegularIconType::None);
    QCOMPARE(view.getNodeFilledIcon(key(page)), NFilledIconType::Settings16Filled);
    QVERIFY(view.setNodeEnabled(key(page), false));
    QVERIFY(!action->isEnabled());
    action->trigger();
    QCOMPARE(view.currentWidget(), home);
    QVERIFY(view.setNodeVisible(key(page), false));
    QVERIFY(!action->isVisible());
    QVERIFY(view.setNodeVisible(key(page), true));
    QVERIFY(view.setNodeEnabled(key(page), true));
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    action->trigger();
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(view.currentWidget(), page);
    view.removeNavigationNode(key(page));
    QVERIFY(!action->isEnabled());
    QVERIFY(!action->isVisible());
    menu->close();
}

void TestNNavigation::footerVisibilityAndInvocationLifetime() {
    NNavigationView view;
    configure(view);
    auto* home = new QWidget;
    view.addPageNode("Home", home, icon);
    QString first, second;
    view.addFooterNode("First", first, 0, icon);
    view.addFooterNode("Second", second, 0, icon);
    view.show();
    QTest::qWait(20);
    auto* footer = view.findChild<QListView*>("navigationFooterView");
    QVERIFY(footer);
    QCOMPARE(footer->height(), 80);
    QVERIFY(view.setNodeVisible(first, false));
    QCOMPARE(footer->height(), 40);
    QVERIFY(footer->isRowHidden(0));
    QVERIFY(view.setNodeEnabled(second, false));
    QVERIFY(!(footer->model()->index(1, 0).flags() & Qt::ItemIsEnabled));
    QSignalSpy invoked(&view, &NNavigationView::itemInvoked);
    QSignalSpy selected(&view, &NNavigationView::selectionChanged);
    footer->setCurrentIndex(footer->model()->index(1, 0));
    QTest::keyClick(footer, Qt::Key_Space);
    QCOMPARE(invoked.size(), 0);
    QVERIFY(view.setNodeEnabled(second, true));
    footer->setCurrentIndex(footer->model()->index(1, 0));
    QTest::keyClick(footer, Qt::Key_Space);
    QCOMPARE(invoked.size(), 1);
    QCOMPARE(selected.size(), 0);
    connect(&view, &NNavigationView::itemInvoked, &view, [&view](auto, const QString& key) {
        view.removeNavigationNode(key);
    });
    QTest::keyClick(footer, Qt::Key_Space);
    QCOMPARE(invoked.size(), 2);
    QCOMPARE(view.currentWidget(), home);
    QVERIFY(footer->isHidden());
    QVERIFY(view.setNodeVisible(first, true));
    QCOMPARE(footer->height(), 40);
    QVERIFY(!footer->isHidden());
    QVERIFY(!view.setNodeTitle("missing", "Ignored"));
    QVERIFY(!view.setNodeIcon("missing", icon));
    QVERIFY(!view.setNodeEnabled("missing", false));
    QVERIFY(!view.setNodeVisible("missing", false));
}

void TestNNavigation::disabledFooterUsesDisabledText_data() {
    footerPaintsTitleOnce_data();
}

void TestNNavigation::disabledFooterUsesDisabledText() {
    QFETCH(bool, dark);
    const auto previous = nTheme->themeMode();
    nTheme->setThemeMode(dark ? NThemeType::Dark : NThemeType::Light);
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QPalette palette = view.palette();
    palette.setColor(QPalette::Window, NThemeColor(NFluentColorKey::SolidBackgroundFillColorBase, nTheme->themeMode()));
    view.setPalette(palette);
    view.setAutoFillBackground(true);
    QString footerKey;
    view.addFooterNode("Settings", footerKey, 0, icon);
    view.show();
    QTest::qWait(20);
    auto* footer = view.findChild<QListView*>("navigationFooterView");
    auto render = [&](bool enabled) {
        view.setNodeEnabled(footerKey, enabled);
        QImage image(280, 40, QImage::Format_ARGB32_Premultiplied);
        image.fill(dark ? QColor(32, 32, 32) : Qt::white);
        QPainter painter(&image);
        QStyleOptionViewItem option;
        option.initFrom(footer);
        option.rect = image.rect();
        option.state = enabled ? QStyle::State_Enabled : QStyle::State_None;
        footer->itemDelegate()->paint(&painter, option, footer->model()->index(0, 0));
        return image;
    };
    const auto enabled = render(true), disabled = render(false);
    const auto dir = qEnvironmentVariable("QTNATIVEUI_NAV_SNAPSHOT_DIR");
    if (!dir.isEmpty()) view.grab().save(dir + (dark ? "/disabled-footer-dark.png" : "/disabled-footer-light.png"));
    nTheme->setThemeMode(previous);
    QVERIFY(enabled.copy(42, 3, 180, 32) != disabled.copy(42, 3, 180, 32));
}

void TestNNavigation::standaloneStackDestructionWhileAnimating() {
    for (int round = 0; round < 3; ++round) {
        for (int type = NNavigationType::PopupTransition; type <= NNavigationType::RippleTransition; ++type) {
            auto* stack = new NStackedWidget;
            stack->resize(320, 240);
            stack->addWidget(new QLabel("old"));
            stack->addWidget(new QLabel("new"));
            stack->show();
            QTest::qWait(1);
            stack->doPageSwitch(static_cast<NNavigationType::PageTransitionType>(type), 1, false, 300);
            delete stack; // 顶层窗口析构发出 Hide 时，不能再访问 QStackedLayout。
        }
    }
    QTest::qWait(20);
}

void TestNNavigation::expandedGroupNavigationKeepsRowsVisible_data() {
    QTest::addColumn<bool>("nested");
    QTest::newRow("group") << false;
    QTest::newRow("nested-group") << true;
}

void TestNNavigation::expandedGroupNavigationKeepsRowsVisible() {
    QFETCH(bool, nested);
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group, parent;
    view.addExpanderNode("Navigation", group, icon);
    parent = group;
    if (nested) view.addExpanderNode("Nested", parent, group, icon);
    auto* a = new QWidget;
    auto* b = new QWidget;
    view.addPageNode("TabWidget", a, parent, icon);
    view.addPageNode("TabBar", b, parent, icon);
    view.addPageNode("Pivot", new QWidget, parent, icon);
    view.show();
    view.navigateTo(key(a));
    QTest::qWait(650);
    auto* tree = view.findChild<QTreeView*>();
    auto parentIndex = tree->model()->index(1, 0);
    if (nested) parentIndex = tree->model()->index(0, 0, parentIndex);
    const auto witness = tree->model()->index(2, 0, parentIndex);
    const QImage before = navigationRow(tree, witness);
    const QImage parentBefore = navigationRow(tree, parentIndex);
    QImage empty(before.size(), before.format());
    empty.fill(Qt::white);
    QVERIFY(before != empty);
    QSignalSpy expanded(tree, &QTreeView::expanded);
    for (int row : {1, 0, 1}) {
        const auto index = tree->model()->index(row, 0, parentIndex);
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(index).center());
        QCOMPARE(view.currentWidget(), row == 0 ? a : b);
        // 切换页面不能让同组内未选中的文字消失，也不能重播展开动画。
        QCOMPARE(navigationRow(tree, witness), before);
        QCOMPARE(navigationRow(tree, parentIndex), parentBefore);
    }
    QCOMPARE(expanded.size(), 0);
}

void TestNNavigation::expanderToggleKeepsChildPaint() {
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group;
    view.addExpanderNode("Navigation", group, icon);
    view.addPageNode("TabWidget", new QWidget, group, icon);
    view.show();
    QTest::qWait(20);
    auto* tree = view.findChild<QTreeView*>();
    const auto parent = tree->model()->index(1, 0);
    const auto child = tree->model()->index(0, 0, parent);
    const QImage before = navigationRow(tree, child);
    // QTreeView 在展开过程中使用子项快照，快照里的文字必须保持可见。
    for (int i = 0; i < 3; ++i) {
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, tree->visualRect(parent).center());
        QCOMPARE(navigationRow(tree, child), before);
        QTest::qWait(30);
    }
    // 通过公开接口反向请求，覆盖树视图原生动画尚未结束的情况。
    view.collapseNavigationNode(group);
    QVERIFY(!tree->isExpanded(parent));
    QCOMPARE(navigationRow(tree, child), before);
    view.expandNavigationNode(group);
    QVERIFY(tree->isExpanded(parent));
    QTest::qWait(650);
    QCOMPARE(navigationRow(tree, child), before);
}

void TestNNavigation::groupAnimationFramesDoNotOverlap_data() {
    QTest::addColumn<bool>("expanding");
    QTest::addColumn<bool>("reverse");
    QTest::addColumn<bool>("nested");
    QTest::addColumn<bool>("decorative");
    QTest::newRow("collapse") << false << false << false << false;
    QTest::newRow("expand") << true << false << false << false;
    QTest::newRow("reverse-collapse") << false << true << false << false;
    QTest::newRow("reverse-expand") << true << true << false << false;
    QTest::newRow("nested-selected-collapse") << false << false << true << false;
    QTest::newRow("nested-selected-expand") << true << false << true << false;
    QTest::newRow("mixed-height-collapse") << false << false << false << true;
    QTest::newRow("mixed-height-expand") << true << false << false << true;
    QTest::newRow("mixed-height-reverse-collapse") << false << true << false << true;
    QTest::newRow("mixed-height-reverse-expand") << true << true << false << true;
}

void TestNNavigation::groupAnimationFramesDoNotOverlap() {
    QFETCH(bool, expanding);
    QFETCH(bool, reverse);
    QFETCH(bool, nested);
    QFETCH(bool, decorative);
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group;
    view.addExpanderNode("Navigation", group, icon);
    QString parent = group;
    if (nested) view.addExpanderNode("Nested", group, parent, icon);
    QWidget* firstPage = nullptr;
    for (int i = 0; i < 5; ++i) {
        if (decorative) {
            QString decoration;
            if (i == 0) view.addHeaderNode("Pages", decoration, group);
            if (i == 2) view.addSeparatorNode(decoration, group);
        }
        auto* page = new QWidget;
        if (i == 0) firstPage = page;
        view.addPageNode(QString("Child %1").arg(i), page, group, NRegularIconType::None);
    }
    if (nested) view.addPageNode("Following", new QWidget, parent, icon);
    else view.addPageNode("Following", new QWidget, icon);
    auto* tree = view.findChild<QTreeView*>();
    auto* delegate = new GroupFrameDelegate(tree);
    delegate->group = tree->model()->index(1, 0);
    delegate->following = tree->model()->index(2, 0);
    if (nested) {
        delegate->following = tree->model()->index(1, 0, delegate->group);
        delegate->group = tree->model()->index(0, 0, delegate->group);
        view.navigateTo(key(firstPage));
    }
    tree->setItemDelegate(delegate);
    view.show();
    if (expanding) view.collapseNavigationNode(group);
    else view.expandNavigationNode(group);
    QTest::qWait(650);
    if (expanding) view.expandNavigationNode(group);
    else view.collapseNavigationNode(group);
    QElapsedTimer elapsed;
    elapsed.start();
    bool reversed = false;
    int movingFrames = 0;
    int previousBlue = -1;
    while (elapsed.elapsed() < 400) {
        const QImage frame = tree->viewport()->grab().toImage();
        int lastChild = -1, firstFollowing = frame.height();
        const int witnessLeft = qMax(0, frame.width() - qCeil(40 * frame.devicePixelRatio()));
        for (int y = 0; y < frame.height(); ++y)
            for (int x = witnessLeft; x < frame.width(); ++x) {
                const QColor pixel = frame.pixelColor(x, y);
                if (pixel.red() > 200 && pixel.green() < 30 && pixel.blue() < 30) lastChild = y;
                if (pixel.blue() > 200 && pixel.green() < 30 && pixel.red() < 30) firstFollowing = qMin(firstFollowing, y);
            }
        QVERIFY(firstFollowing < frame.height());
        QVERIFY2(lastChild < firstFollowing,
                 qPrintable(QString("Child reaches y=%1 below following row y=%2 at %3 ms (DPR %4)")
                                .arg(lastChild).arg(firstFollowing).arg(elapsed.elapsed()).arg(tree->devicePixelRatioF())));
        if (previousBlue >= 0 && firstFollowing != previousBlue) ++movingFrames;
        previousBlue = firstFollowing;
        if (reverse && !reversed && elapsed.elapsed() >= 70) {
            const int top = qRound((tree->visualRect(delegate->group).bottom() + 1) * frame.devicePixelRatio());
            const QRect movingRows(0, top, frame.width(), frame.height() - top);
            if (expanding) view.collapseNavigationNode(group);
            else view.expandNavigationNode(group);
            QCOMPARE(tree->viewport()->grab().toImage().copy(movingRows), frame.copy(movingRows));
            reversed = true;
        }
        QTest::qWait(12);
    }
    // Verify that motion remains enabled without asserting a machine-dependent frame rate.
    QVERIFY(movingFrames > 0);
    QCOMPARE(tree->isExpanded(delegate->group), expanding != reverse);
}

void TestNNavigation::groupAnimationInvalidation_data() {
    QTest::addColumn<QString>("operation");
    for (const auto* operation : {"resize", "hide", "remove", "rename", "scroll", "compact", "move"})
        QTest::newRow(operation) << QString::fromLatin1(operation);
}

void TestNNavigation::groupAnimationInvalidation() {
    QFETCH(QString, operation);
    NNavigationView view;
    configure(view);
    view.addPageNode("Home", new QWidget, icon);
    QString group;
    view.addExpanderNode("Navigation", group, icon);
    auto* child = new QWidget;
    view.addPageNode("Child", child, group, icon);
    for (int i = 0; i < 16; ++i) view.addPageNode(QString("Following %1").arg(i), new QWidget, icon);
    view.collapseNavigationNode(group);
    view.show();
    QTest::qWait(650);
    auto* tree = view.findChild<QTreeView*>();
    const auto index = tree->model()->index(1, 0);
    view.expandNavigationNode(group);
    QTest::qWait(50);
    if (operation == "resize") view.resize(960, 640);
    else if (operation == "hide") view.setNodeVisible(key(child), false);
    else if (operation == "remove") view.removeNavigationNode(key(child));
    else if (operation == "rename") view.setNodeTitle(key(child), "Renamed child");
    else if (operation == "scroll") tree->verticalScrollBar()->setValue(40);
    else if (operation == "move") QCOMPARE(view.moveNavigationNode(key(child), QString()), NNavigationType::Success);
    else {
        view.setDisplayMode(NNavigationType::Compact);
        QTest::qWait(400); // The pane width has its own transition.
        QVERIFY(!tree->isExpanded(index));
    }
    // Ignore the group's independent arrow and selection marker animations.
    QCoreApplication::processEvents();
    const int top = qMax(0, tree->visualRect(index).bottom() + 1);
    const auto settledRows = [&] {
        const QImage frame = tree->viewport()->grab().toImage();
        const int pixelTop = qRound(top * frame.devicePixelRatio());
        return frame.copy(0, pixelTop, frame.width(), frame.height() - pixelTop);
    };
    const QImage immediate = settledRows();
    QTest::qWait(400);
    QCOMPARE(settledRows(), immediate);
}

void TestNNavigation::footerPaintsTitleOnce_data() {
    QTest::addColumn<bool>("dark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void TestNNavigation::footerPaintsTitleOnce() {
    QFETCH(bool, dark);
    const auto previous = nTheme->themeMode();
    nTheme->setThemeMode(dark ? NThemeType::Dark : NThemeType::Light);
    NNavigationView view;
    configure(view);
    view.addPageNode("home", new QWidget, icon);
    QString a, b;
    view.addFooterNode("Settings", a, 0, icon);
    view.addFooterNode("WWWWWW", b, 0, icon);
    view.show();
    QTest::qWait(20);
    auto* footer = view.findChild<QListView*>("navigationFooterView");
    auto render = [&](int row) {
        QImage image(295, 40, QImage::Format_ARGB32_Premultiplied);
        image.fill(QColor(128, 128, 128));
        QPainter painter(&image);
        QStyleOptionViewItem option;
        option.initFrom(footer);
        option.rect = image.rect();
        option.widget = footer;
        option.state = QStyle::State_Enabled;
        footer->itemDelegate()->paint(&painter, option, footer->model()->index(row, 0));
        return image;
    };
    const QImage first = render(0), second = render(1);
    const auto dir = qEnvironmentVariable("QTNATIVEUI_NAV_SNAPSHOT_DIR");
    if (!dir.isEmpty()) view.grab().save(dir + (dark ? "/footer-dark.png" : "/footer-light.png"));
    nTheme->setThemeMode(previous);
    // 相同图标的区域不应随标题变化；标题只能出现在图标右侧。
    QCOMPARE(first.copy(0, 3, 39, 34), second.copy(0, 3, 39, 34));
    QCOMPARE(footer->model()->index(0, 0).data(Qt::AccessibleTextRole).toString(), QString("Settings"));
}

void TestNNavigation::scaleFramesDoNotOverlap() {
    NStackedWidget stack;
    stack.resize(400, 300);
    stack.addWidget(new ColorPage(Qt::red, QRect(45, 50, 70, 70)));
    stack.addWidget(new ColorPage(Qt::blue, QRect(230, 150, 70, 70)));
    stack.show();
    QTest::qWait(20);
    stack.doPageSwitch(NNavigationType::ScaleTransition, 1, false, 300);
    auto* animation = transitionAnimation(stack);
    QVERIFY(animation);
    animation->pause();
    animation->setCurrentTime(210);
    const QImage incoming = stack.grab().toImage();
    QVERIFY(colorPixels(incoming, Qt::blue) > 500);
    QCOMPARE(colorPixels(incoming, Qt::red), 0);
    animation->setCurrentTime(300);
    QVERIFY(stack.currentWidget()->isVisible());
    QCOMPARE(colorPixels(stack.grab().toImage(), Qt::red), 0);
}

void TestNNavigation::paneAndContentMoveTogether() {
    NNavigationView view;
    configure(view);
    view.addPageNode("home", new QWidget, icon);
    view.show();
    QTest::qWait(20);
    auto* bar = view.findChild<NNavigationBar*>();
    auto* stack = view.findChild<NStackedWidget*>();
    view.setPaneOpen(false);
    QTest::qWait(60);
    QVERIFY(bar->width() > 47 && bar->width() < 300);
    QCOMPARE(stack->x(), bar->width());
    view.setPaneOpen(true);
    QTest::qWait(60);
    QCOMPARE(stack->x(), bar->width());
    QTRY_COMPARE(stack->x(), 300);
}

void TestNNavigation::transitionFramesAndResize_data() {
    QTest::addColumn<int>("type");
    QTest::addColumn<bool>("back");
    for (int type = NNavigationType::PopupTransition; type <= NNavigationType::RippleTransition; ++type) {
        QTest::newRow(qPrintable(QString("%1-forward").arg(type))) << type << false;
        QTest::newRow(qPrintable(QString("%1-back").arg(type))) << type << true;
    }
}

void TestNNavigation::transitionFramesAndResize() {
    QFETCH(int, type);
    QFETCH(bool, back);
    NStackedWidget stack;
    stack.resize(400, 300);
    auto* oldPage = new ColorPage(Qt::red, QRect(40, 50, 70, 70));
    auto* newPage = new ColorPage(Qt::blue, QRect(240, 150, 70, 70));
    stack.addWidget(oldPage);
    stack.addWidget(newPage);
    stack.show();
    QTest::qWait(20);
    stack.doPageSwitch(static_cast<NNavigationType::PageTransitionType>(type), 1, back, 300);
    auto* animation = transitionAnimation(stack);
    QVERIFY(animation);
    animation->pause();
    const int paints = newPage->paints;
    for (int time : {30, 90, 150, 240, 290}) {
        animation->setCurrentTime(time);
        const QImage frame = stack.grab().toImage();
        QVERIFY(!frame.isNull());
        if (type == NNavigationType::ScaleTransition && time >= 150) QCOMPARE(colorPixels(frame, Qt::red), 0);
    }
    // 动画帧使用缓存画面，不反复触发业务页面的绘制。
    QCOMPARE(newPage->paints, paints);
    if (type != NNavigationType::BlurTransition) QVERIFY(!stack.graphicsEffect());
    stack.resize(450, 350);
    QCoreApplication::processEvents();
    QCOMPARE(stack.currentWidget(), newPage);
    QVERIFY(newPage->isVisible());
    QVERIFY(!oldPage->isVisible());
    QCOMPARE(newPage->size(), stack.size());
    QVERIFY(!stack.graphicsEffect());
    QVERIFY(colorPixels(stack.grab().toImage(), Qt::blue) > 1000);
    QCOMPARE(colorPixels(stack.grab().toImage(), Qt::red), 0);
}

void TestNNavigation::rippleKeepsUnrevealedCorners() {
    NStackedWidget stack;
    stack.resize(400, 400);
    stack.addWidget(new ColorPage(Qt::red, QRect(20, 20, 30, 30)));
    stack.addWidget(new ColorPage(Qt::blue, QRect(185, 185, 30, 30)));
    stack.show();
    QTest::qWait(20);
    stack.doPageSwitch(NNavigationType::RippleTransition, 1, false, 300);
    auto* animation = transitionAnimation(stack);
    QVERIFY(animation);
    animation->pause();
    animation->setCurrentTime(100); // 圆已超过半宽，但还没有覆盖到四角。
    const QImage frame = stack.grab().toImage();
    QVERIFY(colorPixels(frame, Qt::red) > 500);
    QVERIFY(colorPixels(frame, Qt::blue) > 500);
}

void TestNNavigation::instanceIsolationAndPlainPages() {
    NNavigationView a, b;
    configure(a); configure(b);
    auto* a0 = new QWidget; auto* a1 = new QWidget; auto* b0 = new QWidget; auto* b1 = new QWidget;
    a.addPageNode("a0", a0, icon); a.addPageNode("a1", a1, icon);
    b.addPageNode("b0", b0, icon); b.addPageNode("b1", b1, icon);
    QCOMPARE(a.currentRouteKey(), key(a0));
    QCOMPARE(b.currentRouteKey(), key(b0));
    QSignalSpy changes(&a, &NNavigationView::currentChanged);
    a.navigateTo(key(a1), {{"id", 42}});
    QCOMPARE(a.currentWidget(), a1);
    QCOMPARE(a.historyCount(), 1);
    QCOMPARE(changes.size(), 1);
    QCOMPARE(b.currentWidget(), b0);
    QCOMPARE(b.historyCount(), 0);
    b.navigateTo(key(a1)); // 不得跳到其他实例的页面。
    QCOMPARE(b.currentWidget(), b0);
    a.navigateBack({{"back", true}});
    QCOMPARE(a.currentWidget(), a0);
    QCOMPARE(a.currentRouteParams().value("back").toBool(), true);
    QCOMPARE(a.historyCount(), 0);
    a.replaceRoute(key(a1));
    QCOMPARE(a.currentWidget(), a1);
    QCOMPARE(a.currentRouteKey(), key(a1));
    QCOMPARE(a.historyCount(), 0);
    QCOMPARE(b.navigateTo(key(b1)), NNavigationRouterType::Success);
    QCOMPARE(b.currentWidget(), b1);
    QCOMPARE(a.currentWidget(), a1);
    QSignalSpy state(b.router(), &NNavigationRouter::navigationStateChanged);
    b.clearNavigationHistory();
    QCOMPARE(b.historyCount(), 0);
    QCOMPARE(a.currentWidget(), a1);
    QCOMPARE(state.size(), 1);
    QCOMPARE(state.first().first().toBool(), false);
}

void TestNNavigation::mouseActivationHonorsGuards() {
    NNavigationView view;
    configure(view);
    auto* a = new GuardedPage; auto* b = new GuardedPage;
    view.addPageComponent(a, icon); view.addPageComponent(b, icon);
    view.show();
    QTest::qWait(10);
    auto* tree = view.findChild<QTreeView*>();
    const auto rect = tree->visualRect(tree->model()->index(1, 0));
    QVERIFY(!rect.isEmpty());
    QSignalSpy clicked(&view, &NNavigationView::selectionChanged);
    b->enterAllowed = false;
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, rect.center());
    QCoreApplication::processEvents();
    QCOMPARE(view.currentWidget(), a);
    QCOMPARE(clicked.size(), 0);
    b->enterAllowed = true;
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, {}, rect.center());
    QTRY_COMPARE(view.currentWidget(), b);
    QCOMPARE(clicked.size(), 1);
    QCOMPARE(view.historyCount(), 1);
}

void TestNNavigation::guardsAndLifecycle() {
    NNavigationView view;
    configure(view);
    auto* a = new GuardedPage; auto* b = new GuardedPage;
    view.addPageComponent(a, icon); view.addPageComponent(b, icon);
    b->enterAllowed = false;
    view.navigateTo(key(b));
    QCOMPARE(view.currentWidget(), a);
    QCOMPARE(view.currentRouteKey(), key(a));
    QCOMPARE(view.historyCount(), 0);
    QCOMPARE(a->leaves, 0);
    b->enterAllowed = true;
    view.navigateTo(key(b));
    QCOMPARE(view.currentWidget(), b);
    QCOMPARE(a->leaves, 1);
    QCOMPARE(b->enters, 1);
    b->leaveAllowed = false;
    b->navigateBack();
    QCOMPARE(view.currentWidget(), b);
    QCOMPARE(view.historyCount(), 1);
    QCOMPARE(b->leaves, 0);
    b->leaveAllowed = true;
    const int checks = b->leaveChecks;
    b->navigateBack();
    QCOMPARE(b->leaveChecks, checks + 1);
    QCOMPARE(b->leaves, 1);
    QCOMPARE(view.currentWidget(), a);
    QCOMPARE(view.historyCount(), 0);
}

void TestNNavigation::rejectedInitialPage() {
    NNavigationView view;
    configure(view);
    auto* page = new GuardedPage;
    page->enterAllowed = false;
    QSignalSpy changes(&view, &NNavigationView::currentChanged);
    view.addPageComponent(page, icon);
    QVERIFY(!view.currentWidget());
    QCOMPARE(view.currentIndex(), -1);
    QCOMPARE(changes.size(), 0);
    page->enterAllowed = true;
    view.navigateTo(key(page));
    QCOMPARE(view.currentWidget(), page);
    QCOMPARE(changes.size(), 1);
}

void TestNNavigation::destructionWhileAnimating() {
    auto* view = new NNavigationView;
    configure(*view);
    auto* a = new QWidget; auto* b = new QWidget;
    view->addPageNode("a", a, icon); view->addPageNode("b", b, icon);
    view->show();
    QTest::qWait(10);
    view->setPageTransitionType(NNavigationType::ScaleTransition);
    view->navigateTo(key(b));
    delete view;
    QTest::qWait(650); // 样式、指示器和页面动画均不能保留已销毁视图。
}

void TestNNavigation::parentRowsTrackSiblingChanges() {
    NNavigationView view;
    configure(view);
    QString before, target, group, child;
    view.addActionNode("Before", before, icon);
    view.addExpanderNode("Target", target, icon);
    view.addExpanderNode("Group", group, icon);
    view.addActionNode("Child", child, group, icon);
    auto* model = view.findChild<QTreeView*>()->model();
    QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
    const QPersistentModelIndex targetIndex(model->index(1, 0));
    const QPersistentModelIndex groupIndex(model->index(2, 0));
    const QPersistentModelIndex childIndex(model->index(0, 0, groupIndex));
    QCOMPARE(childIndex.parent(), model->index(2, 0));

    view.removeNavigationNode(before);
    QCOMPARE(childIndex.parent(), model->index(1, 0));
    QVERIFY(model->moveRow({}, 1, {}, 0));
    QCOMPARE(childIndex.parent(), model->index(0, 0));
    QCOMPARE(view.moveNavigationNode(group, target), NNavigationType::Success);
    QCOMPARE(childIndex.parent(), model->index(0, 0, targetIndex));
    QCOMPARE(childIndex.parent().parent(), QModelIndex(targetIndex));

    QString sibling;
    view.addActionNode("Sibling", sibling, target, icon);
    QCOMPARE(view.moveNavigationNode(sibling, target, 0), NNavigationType::Success);
    QCOMPARE(childIndex.parent(), model->index(1, 0, targetIndex));
    view.removeNavigationNode(sibling);
    QCOMPARE(childIndex.parent(), QModelIndex(groupIndex));
    QCOMPARE(groupIndex.row(), 0);
    view.removeNavigationNode(target);
    QVERIFY(!childIndex.isValid());
    QVERIFY(!groupIndex.isValid());
}

void TestNNavigation::subtreeRemovalAndPersistentIndexes() {
    NNavigationView view;
    configure(view);
    QString group, nested;
    view.addExpanderNode("group", group, icon);
    view.addExpanderNode("nested", nested, group, icon);
    auto* a = new QWidget; auto* b = new QWidget; auto* survivor = new QWidget;
    view.addPageNode("a", a, nested, icon); view.addPageNode("b", b, group, icon);
    view.addPageNode("survivor", survivor, icon);
    auto* tree = view.findChild<QTreeView*>();
    QVERIFY(tree);
    QAbstractItemModelTester tester(tree->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
    QPersistentModelIndex survivorIndex(tree->model()->index(1, 0));
    QPointer<QObject> removedNode(static_cast<QObject*>(tree->model()->index(0, 0).internalPointer()));
    view.navigateTo(key(b));
    QSignalSpy removed(&view, &NNavigationView::navigationNodeRemoved);
    view.removeNavigationNode(group);
    QCOMPARE(view.count(), 1);
    QCOMPARE(view.currentWidget(), survivor);
    QCOMPARE(view.currentRouteKey(), key(survivor));
    QCOMPARE(view.historyCount(), 0);
    QCOMPARE(removed.size(), 4);
    QVERIFY(removedNode.isNull());
    QVERIFY(survivorIndex.isValid());
    QCOMPARE(survivorIndex.row(), 0);
    QCOMPARE(survivorIndex.data().toString(), QString("survivor"));
    view.removeNavigationNode(key(survivor));
    QCOMPARE(view.count(), 0);
    QVERIFY(view.currentRouteKey().isEmpty());
}

void TestNNavigation::footerKeyLookupDuringModelSignals() {
    NNavigationBar bar;
    auto* footer = bar.findChild<QListView*>("navigationFooterView");
    QVERIFY(footer);
    auto* model = footer->model();
    QString current;
    QStringList observed;
    connect(model, &QAbstractItemModel::rowsAboutToBeInserted, &bar, [&] { observed << bar.getNodeTitle(current); });
    connect(model, &QAbstractItemModel::rowsInserted, &bar, [&] { observed << bar.getNodeTitle(current); });
    connect(model, &QAbstractItemModel::rowsAboutToBeRemoved, &bar, [&] { observed << bar.getNodeTitle(current); });
    connect(model, &QAbstractItemModel::rowsRemoved, &bar, [&] { observed << bar.getNodeTitle(current); });
    for (int cycle = 0; cycle < 2; ++cycle) {
        QStringList keys;
        for (int i = 0; i < 32; ++i) {
            const QString title = QString::number(i);
            observed.clear();
            if (i % 2)
                bar.addFooterNode(title, current, 0, NFilledIconType::Home24Filled);
            else
                bar.addFooterNode(title, current, 0, icon);
            QCOMPARE(observed, QStringList({QString(), title}));
            keys << current;
        }
        QCOMPARE(bar.moveNavigationNode(keys.last(), 0), NNavigationType::Success);
        QVERIFY(bar.setNodeVisible(keys.last(), false));
        for (int i = 0; i < keys.size(); ++i) {
            current = keys.at(i);
            observed.clear();
            bar.removeNavigationNode(current);
            QCOMPARE(observed, QStringList({QString::number(i), QString()}));
            QVERIFY(!bar.setNodeTitle(current, "gone"));
        }
    }
}

void TestNNavigation::footerMutationAndActions() {
    NNavigationView view;
    configure(view);
    view.addPageNode("home", new QWidget, icon);
    QStringList footerKeys;
    for (int i = 0; i < 5; ++i) {
        QString footer;
        QCOMPARE(view.addFooterNode(QString::number(i), new QWidget, footer, 0, icon), NNavigationType::Success);
        footerKeys.append(footer);
    }
    auto* footer = view.findChild<QListView*>("navigationFooterView");
    QVERIFY(footer);
    QAbstractItemModelTester tester(footer->model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
    QPersistentModelIndex kept(footer->model()->index(3, 0));
    view.navigateTo(footerKeys.at(3));
    view.removeNavigationNode(footerKeys.first());
    QCOMPARE(kept.row(), 2);
    QCOMPARE(kept.data().toString(), QString("3"));
    QCOMPARE(view.currentRouteKey(), footerKeys.at(3));
    QString action;
    view.addFooterNode("action", action, 0, icon);
    const QString before = view.currentRouteKey();
    const int history = view.historyCount();
    QSignalSpy clicks(&view, &NNavigationView::itemInvoked);
    QCOMPARE(view.navigateTo(action), NNavigationRouterType::PageNotFound);
    QCOMPARE(clicks.size(), 0);
    footer->setCurrentIndex(footer->model()->index(footer->model()->rowCount() - 1, 0));
    QTest::keyClick(footer, Qt::Key_Space);
    QCOMPARE(view.currentRouteKey(), before);
    QCOMPARE(view.historyCount(), history);
    QCOMPARE(clicks.size(), 1);
    QCOMPARE(clicks.first().at(0).value<NNavigationType::NavigationNodeType>(), NNavigationType::FooterNode);
    view.setNodeKeyPoints(action, -1);
    QCOMPARE(view.getNodeKeyPoints(action), 0);
}

void TestNNavigation::cappedKeyPointsPreserveCounts() {
    struct Counter : QObject {
        int paints = 0;
        bool eventFilter(QObject*, QEvent* event) override {
            if (event->type() == QEvent::Paint) ++paints;
            return false;
        }
    } counter;
    NNavigationBar bar;
    bar.setAnimationEnabled(false);
    QString action, footer;
    bar.addActionNode("Inbox", action, icon);
    bar.addFooterNode("Saved", footer, 0, icon);
    bar.resize(300, 500);
    bar.show();
    QVERIFY(QTest::qWaitForWindowExposed(&bar));
    auto* tree = bar.findChild<QTreeView*>();
    auto* list = bar.findChild<QListView*>("navigationFooterView");
    QVERIFY(tree && list);
    auto check = [&](QAbstractItemView* view, const QString& key) {
        view->viewport()->installEventFilter(&counter);
        const auto change = [&](int value) {
            counter.paints = 0;
            bar.setNodeKeyPoints(key, value);
            QCoreApplication::sendPostedEvents(&bar, QEvent::UpdateRequest);
            QCOMPARE(bar.getNodeKeyPoints(key), value);
        };
        change(99);
        QVERIFY(counter.paints > 0);
        change(100);
        QCOMPARE(counter.paints, 0);
        change(98);
        QVERIFY(counter.paints > 0);

        auto* custom = new QStyledItemDelegate(view);
        view->setItemDelegateForRow(0, custom);
        change(103);
        change(104);
        QVERIFY(counter.paints > 0);
        view->viewport()->removeEventFilter(&counter);
    };
    check(tree, action);
    check(list, footer);
}

void TestNNavigation::keyPointsNotifyBeforeNodeRemoval() {
    NNavigationBar bar;
    QString key;
    bar.addActionNode("Inbox", key, icon);
    bar.setNodeKeyPoints(key, 99);
    auto* tree = bar.findChild<QTreeView*>();
    QVERIFY(tree);
    QPointer<QObject> node(static_cast<QObject*>(tree->model()->index(0, 0).internalPointer()));
    QVERIFY(node);
    QAction remove;
    connect(&remove, &QAction::triggered, &bar, [&] { bar.removeNavigationNode(key); });
    QVERIFY(connect(node, SIGNAL(pKeyPointsChanged()), &remove, SLOT(trigger())));
    bar.setNodeKeyPoints(key, 100);
    QVERIFY(node.isNull());
    QCOMPARE(tree->model()->rowCount(), 0);
}

void TestNNavigation::pageDestructionAndDuplicateRegistration() {
    NNavigationView view, other;
    configure(view); configure(other);
    auto* a = new QWidget; auto* b = new GuardedPage;
    view.addPageNode("a", a, icon); view.addPageComponent(b, icon);
    QCOMPARE(view.addPageNode("duplicate", a, icon), NNavigationType::PageInvalid);
    QCOMPARE(other.addPageNode("duplicate", a, icon), NNavigationType::PageInvalid);
    view.navigateTo(key(b));
    const QString removed = key(b);
    delete b;
    QCOMPARE(view.count(), 1);
    QCOMPARE(view.currentRouteKey(), key(a));
    QCOMPARE(view.router()->navigateTo(removed), NNavigationRouterType::PageNotFound);
}

void TestNNavigation::minimalAndCompactPane() {
    NNavigationView view;
    configure(view);
    auto* a = new QWidget; auto* b = new QWidget;
    view.addPageNode("a", a, icon); view.addPageNode("b", b, icon);
    view.setDisplayMode(NNavigationType::Minimal);
    view.show();
    QTest::qWait(10);
    auto* bar = view.findChild<NNavigationBar*>();
    auto* stack = view.findChild<NStackedWidget*>();
    QVERIFY(bar && stack);
    QTRY_COMPARE(bar->width(), 47);
    QVERIFY(!view.isPaneOpen());
    QCOMPARE(stack->x(), 0);
    const int width = stack->width();
    view.setPaneOpen(true);
    QTRY_COMPARE(bar->width(), 300);
    const auto snapshotDir = qEnvironmentVariable("QTNATIVEUI_NAV_SNAPSHOT_DIR");
    if (!snapshotDir.isEmpty()) view.grab().save(snapshotDir + "/navigation-minimal-open.png");
    QCOMPARE(stack->width(), width); // 覆盖式展开不挤压内容。
    view.navigateTo(key(b));
    QVERIFY(!view.isPaneOpen());
    QTRY_COMPARE(bar->width(), 47);
    view.setDisplayMode(NNavigationType::Compact);
    QTRY_COMPARE(stack->x(), 47);
    view.setPaneOpen(true);
    auto* scrim = view.findChild<QWidget*>("navigationPaneScrim");
    QVERIFY(scrim && scrim->isVisible());
    QTest::mouseClick(scrim, Qt::LeftButton, {}, QPoint(view.width() - 5, 100));
    QVERIFY(!view.isPaneOpen());
    // 连续请求必须以最后一次为准，不能因动画未完成而丢失。
    view.setDisplayMode(NNavigationType::Minimal);
    view.setDisplayMode(NNavigationType::Maximal);
    view.setDisplayMode(NNavigationType::Compact);
    QTRY_COMPARE(bar->width(), 47);
    QCOMPARE(view.effectiveDisplayMode(), NNavigationType::Compact);
}

void TestNNavigation::interruptedTransitions_data() {
    QTest::addColumn<int>("type");
    for (int i = NNavigationType::NoTransition; i <= NNavigationType::RippleTransition; ++i)
        QTest::newRow(qPrintable(QString::number(i))) << i;
}

void TestNNavigation::interruptedTransitions() {
    QFETCH(int, type);
    NNavigationView view;
    configure(view);
    auto* a = new QLabel("a"); auto* b = new QLabel("b"); auto* c = new QLabel("c");
    view.addPageNode("a", a, icon); view.addPageNode("b", b, icon); view.addPageNode("c", c, icon);
    view.setPageTransitionType(static_cast<NNavigationType::PageTransitionType>(type));
    view.setPageTransitionDuration(30);
    view.show();
    QTest::qWait(10);
    view.navigateTo(key(b));
    view.navigateTo(key(c));
    view.removeNavigationNode(key(b));
    view.navigateTo(key(a));
    QCOMPARE(view.currentWidget(), a);
    QTRY_VERIFY(a->isVisible());
    QVERIFY(!b->isVisible());
    QVERIFY(!c->isVisible());
    view.setPageTransitionDuration(0);
    view.navigateTo(key(c));
    QCOMPARE(view.currentWidget(), c);
    QVERIFY(c->isVisible());
}

void TestNNavigation::compactMenuAndKeyboard() {
    NNavigationView view;
    configure(view);
    QString group, nested;
    view.addExpanderNode("group", group, icon); view.addExpanderNode("nested", nested, group, icon);
    auto* page = new NPageComponent;
    page->setPageTitle("component");
    view.addPageComponent(page, nested, icon);
    auto* sibling = new QWidget;
    view.addPageNode("sibling", sibling, icon);
    view.setDisplayMode(NNavigationType::Compact);
    view.show();
    view.expandNavigationNode(group);
    auto* menu = view.findChild<NMenu*>();
    QVERIFY(menu);
    QCOMPARE(menu->actions().size(), 1);
    auto* submenu = menu->actions().first()->menu();
    QVERIFY(submenu);
    QCOMPARE(submenu->actions().size(), 1);
    const QString removed = key(page);
    view.removeNavigationNode(removed);
    submenu->actions().first()->trigger(); // 旧菜单只保留键，不解引用已删除节点。
    QCOMPARE(view.currentWidget(), sibling);
    menu->close();
    view.setDisplayMode(NNavigationType::Maximal);
    auto* tree = view.findChild<QTreeView*>();
    tree->setCurrentIndex(tree->model()->index(1, 0));
    QTest::keyClick(tree, Qt::Key_Return);
    QCOMPARE(view.currentRouteKey(), key(sibling));
}

QTEST_MAIN(TestNNavigation)
#include "tst_nnavigation.moc"
