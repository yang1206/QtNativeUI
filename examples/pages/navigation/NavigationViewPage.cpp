#include "NavigationViewPage.h"
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <memory>
#include <QtNativeUI/NComboBox.h>
#include <QtNativeUI/NLabel.h>
#include <QtNativeUI/NLineEdit.h>
#include <QtNativeUI/NNavigationView.h>
#include <QtNativeUI/NPlainTextEdit.h>
#include <QtNativeUI/NPushButton.h>
#include <QtNativeUI/NTheme.h>
#include <QtNativeUI/NToggleSwitch.h>

namespace {
void showNodeStateDemo(QWidget* parent) {
    auto* window = new QWidget(parent, Qt::Window);
    window->setObjectName("navigationNodeStateDemo");
    window->setWindowTitle("导航节点状态与事件");
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->resize(1000, 780);
    window->setMinimumSize(800, 680);
    window->setAutoFillBackground(true);
    auto updateTheme = [window] {
        auto palette = window->palette();
        palette.setColor(QPalette::Window, NThemeColor(NFluentColorKey::SolidBackgroundFillColorBase, nTheme->themeMode()));
        palette.setColor(QPalette::WindowText, NThemeColor(NFluentColorKey::TextFillColorPrimary, nTheme->themeMode()));
        palette.setColor(QPalette::Text, NThemeColor(NFluentColorKey::TextFillColorPrimary, nTheme->themeMode()));
        palette.setColor(QPalette::PlaceholderText, NThemeColor(NFluentColorKey::TextFillColorSecondary, nTheme->themeMode()));
        window->setPalette(palette);
        const auto updatePlaceholder = [palette](QWidget* input) {
            auto inputPalette = input->palette();
            inputPalette.setColor(QPalette::PlaceholderText, palette.color(QPalette::PlaceholderText));
            input->setPalette(inputPalette);
        };
        for (auto* input : window->findChildren<QLineEdit*>()) updatePlaceholder(input);
        for (auto* input : window->findChildren<QPlainTextEdit*>()) {
            updatePlaceholder(input);
            updatePlaceholder(input->viewport());
        }
    };
    updateTheme();
    QObject::connect(nTheme, &NTheme::themeModeChanged, window, updateTheme);

    auto* layout = new QVBoxLayout(window);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    auto* nav = new NNavigationView(window);
    nav->setObjectName("nodeStateNavigation");
    nav->setDisplayMode(NNavigationType::Maximal);
    nav->setMinimumHeight(280);
    layout->addWidget(nav, 1);

    auto makePage = [nav](const QString& title, const QString& description) {
        auto* page = new QWidget(nav);
        auto* content = new QVBoxLayout(page);
        content->setContentsMargins(24, 24, 24, 24);
        content->setSpacing(12);
        content->addWidget(new NLabel(title, NLabelType::Title, page));
        auto* body = new NLabel(description, NLabelType::Body, page);
        body->setWordWrap(true);
        content->addWidget(body);
        content->addStretch();
        return page;
    };
    auto* home = makePage("首页", "点击导航项切换页面，下方记录会分别显示用户触发和选中变化。重复点击当前页，只增加用户触发次数。");
    nav->addPageNode("首页", home, NRegularIconType::Home16Regular);
    QString groupKey;
    nav->addExpanderNode("工作区", groupKey, NRegularIconType::Folder16Regular);
    auto* documents = makePage("文档页面", "可在下方修改此入口的标题、图标和状态。隐藏或禁用当前入口时，页面内容仍然保留。");
    nav->addPageNode("文档", documents, groupKey, NRegularIconType::Document16Regular);
    auto* reports = makePage("报表页面", "试着禁用或隐藏工作区分组，观察其子项、搜索建议和紧凑模式菜单。");
    nav->addPageNode("报表", reports, groupKey, NRegularIconType::Document16Regular);
    QString settingsKey, helpKey;
    nav->addFooterNode("设置", makePage("设置页面", "带页面的页脚支持导航、历史返回，以及相同的节点状态操作。"),
                       settingsKey, 0, NRegularIconType::Settings16Regular);
    nav->addFooterNode("帮助", helpKey, 0, NRegularIconType::Info16Regular);
    nav->expandNavigationNode(groupKey);

    struct DemoNode {
        QString key;
        QString title;
        QString kind;
        NRegularIconType::Icon icon;
        bool hasPage;
    };
    const QList<DemoNode> nodes{
        {home->property("NPageKey").toString(), "首页", "页面", NRegularIconType::Home16Regular, true},
        {groupKey, "工作区", "分组", NRegularIconType::Folder16Regular, false},
        {documents->property("NPageKey").toString(), "文档", "页面", NRegularIconType::Document16Regular, true},
        {reports->property("NPageKey").toString(), "报表", "页面", NRegularIconType::Document16Regular, true},
        {settingsKey, "设置", "页脚页面", NRegularIconType::Settings16Regular, true},
        {helpKey, "帮助", "页脚动作", NRegularIconType::Info16Regular, false},
    };

    auto* controls = new QGridLayout;
    controls->setHorizontalSpacing(12);
    controls->setVerticalSpacing(10);
    controls->setColumnStretch(3, 1);
    auto* target = new NComboBox(window);
    target->setObjectName("nodeStateTarget");
    target->setAccessibleName("选择要修改的导航节点");
    target->setMinimumWidth(170);
    for (const auto& node : nodes) target->addItem(node.kind + " · " + node.title, node.key);
    auto* titleEdit = new NLineEdit(window);
    titleEdit->setProperty("demoRole", "nodeStateTitle");
    titleEdit->setAccessibleName("导航节点标题");
    auto* apply = new NPushButton("应用标题", window);
    apply->setProperty("demoRole", "nodeStateApplyTitle");
    auto* iconMode = new NComboBox({"原始图标", "Regular 文档", "Filled 文档", "无图标"}, window);
    iconMode->setObjectName("nodeStateIcon");
    iconMode->setAccessibleName("导航节点图标");
    auto* enabled = new NToggleSwitch("启用", window);
    enabled->setObjectName("nodeStateEnabled");
    auto* visible = new NToggleSwitch("显示", window);
    visible->setObjectName("nodeStateVisible");
    auto* stateLayout = new QHBoxLayout;
    stateLayout->setSpacing(24);
    stateLayout->addWidget(enabled);
    stateLayout->addWidget(visible);
    stateLayout->addStretch();
    auto* navigate = new NPushButton("程序跳转", window);
    navigate->setProperty("demoRole", "nodeStateNavigate");
    auto* mode = new NComboBox({"完整 Maximal", "紧凑 Compact", "最小 Minimal", "自动 Auto"}, window);
    mode->setObjectName("nodeStateDisplayMode");
    mode->setAccessibleName("导航显示模式");
    auto* back = new NPushButton("返回上一页", window);
    back->setProperty("demoRole", "nodeStateBack");
    auto* reset = new NPushButton("重置演示", window);
    reset->setProperty("demoRole", "nodeStateReset");
    auto* historyLayout = new QHBoxLayout;
    historyLayout->addWidget(back);
    historyLayout->addWidget(reset);
    historyLayout->addStretch();
    controls->addWidget(new NLabel("目标节点", window), 0, 0);
    controls->addWidget(target, 0, 1);
    controls->addWidget(new NLabel("标题", window), 0, 2);
    controls->addWidget(titleEdit, 0, 3);
    controls->addWidget(apply, 0, 4);
    controls->addWidget(new NLabel("图标", window), 1, 0);
    controls->addWidget(iconMode, 1, 1);
    controls->addLayout(stateLayout, 1, 2, 1, 2);
    controls->addWidget(navigate, 1, 4);
    controls->addWidget(new NLabel("显示模式", window), 2, 0);
    controls->addWidget(mode, 2, 1);
    controls->addLayout(historyLayout, 2, 2, 1, 3);
    layout->addLayout(controls);

    auto* hint = new NLabel("分组状态会影响子项；开关显示节点自身的设置。程序跳转可进入隐藏或禁用的页面。帮助是动作项，不切换页面。",
                            NLabelType::Caption, window);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto* status = new NLabel(window);
    status->setObjectName("nodeStateStatus");
    status->setWordWrap(true);
    layout->addWidget(status);
    auto* events = new NPlainTextEdit(window);
    events->setProperty("demoRole", "nodeStateEvents");
    events->setAccessibleName("导航事件记录");
    events->setReadOnly(true);
    events->setMaximumBlockCount(40);
    events->setFixedHeight(104);
    events->setPlaceholderText("点击上方导航项，或使用程序跳转、返回按钮，查看事件区别。");
    layout->addWidget(events);

    struct EventCounts { int invoked{0}; int selected{0}; };
    auto counts = std::make_shared<EventCounts>();
    auto updateStatus = [=] {
        status->setText(QString("用户触发 %1 次  ·  选中变化 %2 次  ·  当前页面：%3")
            .arg(counts->invoked).arg(counts->selected).arg(nav->getNodeTitle(nav->currentRouteKey())));
        back->setEnabled(nav->hasNavigationHistory());
    };
    auto syncControls = [=] {
        const auto& node = nodes.at(target->currentIndex());
        const QSignalBlocker enabledBlocker(enabled), visibleBlocker(visible), iconBlocker(iconMode);
        titleEdit->setText(nav->getNodeTitle(node.key));
        enabled->setChecked(nav->isNodeEnabled(node.key));
        visible->setChecked(nav->isNodeVisible(node.key));
        const auto regular = nav->getNodeIcon(node.key);
        const auto filled = nav->getNodeFilledIcon(node.key);
        iconMode->setCurrentIndex(filled != NFilledIconType::None ? 2
            : (regular == NRegularIconType::None ? 3 : (regular == node.icon ? 0 : 1)));
        navigate->setEnabled(node.hasPage);
    };
    QObject::connect(target, QOverload<int>::of(&NComboBox::currentIndexChanged), window, syncControls);
    auto applyTitle = [=] {
        const int index = target->currentIndex();
        const auto& node = nodes.at(index);
        nav->setNodeTitle(node.key, titleEdit->text());
        target->setItemText(index, node.kind + " · " + (titleEdit->text().isEmpty() ? "（空标题）" : titleEdit->text()));
        updateStatus();
    };
    QObject::connect(apply, &NPushButton::clicked, window, applyTitle);
    QObject::connect(titleEdit, &NLineEdit::returnPressed, window, applyTitle);
    QObject::connect(iconMode, QOverload<int>::of(&NComboBox::currentIndexChanged), window, [=](int index) {
        const auto& node = nodes.at(target->currentIndex());
        if (index == 0) nav->setNodeIcon(node.key, node.icon);
        else if (index == 1) nav->setNodeIcon(node.key, NRegularIconType::Document16Regular);
        else if (index == 2) nav->setNodeIcon(node.key, NFilledIconType::Document16Filled);
        else nav->setNodeIcon(node.key, NRegularIconType::None);
    });
    QObject::connect(enabled, &NToggleSwitch::checkedChanged, window, [=](bool checked) {
        nav->setNodeEnabled(target->currentData().toString(), checked);
    });
    QObject::connect(visible, &NToggleSwitch::checkedChanged, window, [=](bool checked) {
        nav->setNodeVisible(target->currentData().toString(), checked);
    });
    QObject::connect(mode, QOverload<int>::of(&NComboBox::currentIndexChanged), window, [=](int index) {
        const NNavigationType::NavigationDisplayMode modes[]{NNavigationType::Maximal, NNavigationType::Compact,
                                                             NNavigationType::Minimal, NNavigationType::Auto};
        nav->setDisplayMode(modes[index]);
    });
    QObject::connect(navigate, &NPushButton::clicked, window, [=] { nav->navigateTo(target->currentData().toString()); });
    QObject::connect(back, &NPushButton::clicked, window, [nav] { nav->navigateBack(); });
    QObject::connect(nav, &NNavigationView::navigationStateChanged, window, updateStatus);
    QObject::connect(nav, &NNavigationView::itemInvoked, window, [=](auto type, const QString& key) {
        ++counts->invoked;
        const QString kind = type == NNavigationType::ExpanderNode ? "分组"
            : (type == NNavigationType::FooterNode ? "页脚" : "页面");
        events->appendPlainText(QString("itemInvoked · 用户触发%1「%2」").arg(kind, nav->getNodeTitle(key)));
        updateStatus();
    });
    QObject::connect(nav, &NNavigationView::selectionChanged, window, [=](const QString& key) {
        ++counts->selected;
        events->appendPlainText("selectionChanged · 当前页面「" + nav->getNodeTitle(key) + "」");
        updateStatus();
    });
    QObject::connect(reset, &NPushButton::clicked, window, [=] {
        for (int i = 0; i < nodes.size(); ++i) {
            const auto& node = nodes.at(i);
            nav->setNodeTitle(node.key, node.title);
            nav->setNodeIcon(node.key, node.icon);
            nav->setNodeEnabled(node.key, true);
            nav->setNodeVisible(node.key, true);
            target->setItemText(i, node.kind + " · " + node.title);
        }
        mode->setCurrentIndex(0);
        nav->setPaneOpen(true);
        nav->expandNavigationNode(groupKey);
        nav->navigateTo(nodes.first().key);
        nav->clearNavigationHistory();
        target->setCurrentIndex(2);
        syncControls();
        *counts = {};
        events->clear();
        updateStatus();
    });
    target->setCurrentIndex(2);
    syncControls();
    updateStatus();
    window->show();
}
}

NavigationViewPage::NavigationViewPage(QWidget* parent)
    : BasePage("NavigationView 导航视图",
               "提供左侧导航栏和右侧内容区的布局，支持多级导航和页面切换。",
               parent) {

    QHBoxLayout* basicLayout = new QHBoxLayout();
    basicLayout->setSpacing(16);

    NPushButton* basicButton = new NPushButton("基本导航视图");
    basicButton->setFixedSize(140, 40);
    connect(basicButton, &NPushButton::clicked, this, []() {
        QWidget* window = new QWidget();
        window->setWindowTitle("基本导航视图");
        window->resize(900, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QVBoxLayout* layout = new QVBoxLayout(window);
        layout->setContentsMargins(0, 0, 0, 0);

        NNavigationView* navView = new NNavigationView(window);

        QString group1;
        navView->addExpanderNode("分组 1", group1, NRegularIconType::Folder16Regular);
        navView->addPageNode("页面 1-1", new QLabel("这是页面 1-1 的内容"), group1, NRegularIconType::Document16Regular);
        navView->addPageNode("页面 1-2", new QLabel("这是页面 1-2 的内容"), group1, NRegularIconType::Document16Regular);

        QString group2;
        navView->addExpanderNode("分组 2", group2, NRegularIconType::Folder16Regular);
        navView->addPageNode("页面 2-1", new QLabel("这是页面 2-1 的内容"), group2, NRegularIconType::Document16Regular);
        navView->addPageNode("页面 2-2", new QLabel("这是页面 2-2 的内容"), group2, NRegularIconType::Document16Regular);

        navView->addPageNode("独立页面", new QLabel("这是独立页面的内容"), NRegularIconType::Home16Regular);

        layout->addWidget(navView);
        window->show();
    });

    NPushButton* displayModeButton = new NPushButton("显示模式切换");
    displayModeButton->setFixedSize(140, 40);
    connect(displayModeButton, &NPushButton::clicked, this, []() {
        QWidget* window = new QWidget();
        window->setWindowTitle("显示模式切换");
        window->resize(900, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QVBoxLayout* layout = new QVBoxLayout(window);
        layout->setContentsMargins(0, 0, 0, 0);

        NNavigationView* navView = new NNavigationView(window);

        QString group;
        navView->addExpanderNode("示例分组", group, NRegularIconType::Folder16Regular);
        navView->addPageNode("页面 1", new QLabel("页面 1 内容"), group, NRegularIconType::Document16Regular);
        navView->addPageNode("页面 2", new QLabel("页面 2 内容"), group, NRegularIconType::Document16Regular);

        QWidget*     controlWidget = new QWidget();
        QHBoxLayout* controlLayout = new QHBoxLayout(controlWidget);

        NPushButton* autoBtn = new NPushButton("Auto", controlWidget);
        NPushButton* minimalBtn = new NPushButton("Minimal", controlWidget);
        NPushButton* compactBtn = new NPushButton("Compact", controlWidget);
        NPushButton* maximalBtn = new NPushButton("Maximal", controlWidget);

        autoBtn->setFixedSize(100, 32);
        minimalBtn->setFixedSize(100, 32);
        compactBtn->setFixedSize(100, 32);
        maximalBtn->setFixedSize(100, 32);

        connect(autoBtn, &NPushButton::clicked, [navView]() {
            navView->setDisplayMode(NNavigationType::Auto);
        });
        connect(minimalBtn, &NPushButton::clicked, [navView]() {
            navView->setDisplayMode(NNavigationType::Minimal);
        });
        connect(compactBtn, &NPushButton::clicked, [navView]() {
            navView->setDisplayMode(NNavigationType::Compact);
        });
        connect(maximalBtn, &NPushButton::clicked, [navView]() {
            navView->setDisplayMode(NNavigationType::Maximal);
        });

        controlLayout->addWidget(new QLabel("显示模式:"));
        controlLayout->addWidget(autoBtn);
        controlLayout->addWidget(minimalBtn);
        controlLayout->addWidget(compactBtn);
        controlLayout->addWidget(maximalBtn);
        controlLayout->addStretch();

        QWidget*     contentWidget = new QWidget();
        QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
        contentLayout->addWidget(controlWidget);
        contentLayout->addWidget(new QLabel("点击按钮切换导航栏显示模式"));
        contentLayout->addStretch();

        navView->addPageNode("控制面板", contentWidget, NRegularIconType::Settings16Regular);

        layout->addWidget(navView);
        window->show();
    });

    basicLayout->addWidget(basicButton);
    basicLayout->addWidget(displayModeButton);
    basicLayout->addStretch();

    addSection("基本示例", basicLayout);

    auto* stateLayout = new QVBoxLayout;
    stateLayout->setSpacing(12);
    auto* stateDescription = new NLabel("修改页面、分组和页脚的标题、图标、启用与显示状态，观察用户触发和选中变化事件。",
                                        NLabelType::Body, this);
    stateDescription->setWordWrap(true);
    stateLayout->addWidget(stateDescription);
    auto* stateButton = new NPushButton("节点状态与事件演示", this);
    stateButton->setProperty("demoRole", "openNodeStateDemo");
    stateButton->setFixedSize(180, 40);
    connect(stateButton, &NPushButton::clicked, this, [this] { showNodeStateDemo(this); });
    stateLayout->addWidget(stateButton, 0, Qt::AlignLeft);
    addSection("节点状态与事件", stateLayout);

    QHBoxLayout* transitionLayout = new QHBoxLayout();
    transitionLayout->setSpacing(16);

    NPushButton* transitionButton = new NPushButton("页面过渡动画");
    transitionButton->setFixedSize(140, 40);
    connect(transitionButton, &NPushButton::clicked, this, []() {
        QWidget* window = new QWidget();
        window->setWindowTitle("页面过渡动画");
        window->resize(900, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QVBoxLayout* layout = new QVBoxLayout(window);
        layout->setContentsMargins(0, 0, 0, 0);

        NNavigationView* navView = new NNavigationView(window);

        QWidget*     controlWidget = new QWidget();
        QVBoxLayout* controlLayout = new QVBoxLayout(controlWidget);

        QLabel* titleLabel = new QLabel("选择过渡动画类型:");
        titleLabel->setStyleSheet("font-weight: bold;");

        QHBoxLayout* btnLayout = new QHBoxLayout();

        NPushButton* noTransBtn = new NPushButton("无动画", controlWidget);
        NPushButton* popupBtn = new NPushButton("弹出", controlWidget);
        NPushButton* scaleBtn = new NPushButton("缩放", controlWidget);
        NPushButton* flipBtn = new NPushButton("翻转", controlWidget);

        noTransBtn->setFixedSize(100, 32);
        popupBtn->setFixedSize(100, 32);
        scaleBtn->setFixedSize(100, 32);
        flipBtn->setFixedSize(100, 32);

        connect(noTransBtn, &NPushButton::clicked, [navView]() {
            navView->setPageTransitionType(NNavigationType::NoTransition);
        });
        connect(popupBtn, &NPushButton::clicked, [navView]() {
            navView->setPageTransitionType(NNavigationType::PopupTransition);
        });
        connect(scaleBtn, &NPushButton::clicked, [navView]() {
            navView->setPageTransitionType(NNavigationType::ScaleTransition);
        });
        connect(flipBtn, &NPushButton::clicked, [navView]() {
            navView->setPageTransitionType(NNavigationType::FlipTransition);
        });

        btnLayout->addWidget(noTransBtn);
        btnLayout->addWidget(popupBtn);
        btnLayout->addWidget(scaleBtn);
        btnLayout->addWidget(flipBtn);
        btnLayout->addStretch();

        controlLayout->addWidget(titleLabel);
        controlLayout->addLayout(btnLayout);
        controlLayout->addWidget(new QLabel("\n点击按钮设置过渡动画，然后切换页面查看效果"));
        controlLayout->addStretch();

        navView->addPageNode("动画控制", controlWidget, NRegularIconType::Settings16Regular);

        for (int i = 1; i <= 5; i++) {
            QLabel* pageLabel = new QLabel(QString("这是页面 %1 的内容").arg(i));
            navView->addPageNode(QString("页面 %1").arg(i), pageLabel, NRegularIconType::Document16Regular);
        }

        layout->addWidget(navView);
        window->show();
    });

    transitionLayout->addWidget(transitionButton);
    transitionLayout->addStretch();

    addSection("页面过渡", transitionLayout);

    QVBoxLayout* infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(8);

    QLabel* infoLabel = new QLabel(
        "NNavigationView 特性：\n\n"
        "• 支持多级导航结构（分组 + 页面）\n"
        "• 四种显示模式：Auto（自动）、Minimal（最小化）、Compact（紧凑）、Maximal（最大化）\n"
        "• 多种页面过渡动画：弹出、缩放、翻转等\n"
        "• 支持搜索功能\n"
        "• 支持页脚节点\n"
        "• 支持路由系统和导航历史\n"
        "• 支持关键点标记（keyPoints）\n"
        "• 支持动态修改节点标题、图标、启用和显示状态\n"
        "• 区分用户触发与选中页面变化事件\n\n"
        "本示例程序就是使用 NNavigationView 构建的！",
        this);
    infoLabel->setWordWrap(true);

    infoLayout->addWidget(infoLabel);

    addSection("组件说明", infoLayout);
}
