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
#include <QtNativeUI/NSpinBox.h>
#include <QtNativeUI/NTheme.h>
#include <QtNativeUI/NToggleSwitch.h>

namespace {
void showPaneDemo(QWidget* parent, bool topDemo = false) {
    auto* window = new QWidget(parent, Qt::Window);
    window->setObjectName(topDemo ? "navigationTopDemo" : "navigationPaneDemo");
    window->setWindowTitle(topDemo ? "顶部导航" : "导航面板与返回");
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->resize(1000, 680);
    window->setAutoFillBackground(true);
    auto updateTheme = [window] {
        auto palette = window->palette();
        palette.setColor(QPalette::Window, NThemeColor(NFluentColorKey::SolidBackgroundFillColorBase, nTheme->themeMode()));
        palette.setColor(QPalette::WindowText, NThemeColor(NFluentColorKey::TextFillColorPrimary, nTheme->themeMode()));
        window->setPalette(palette);
        for (auto* input : window->findChildren<NLineEdit*>()) {
            auto inputPalette = input->palette();
            inputPalette.setColor(QPalette::Text, palette.color(QPalette::WindowText));
            inputPalette.setColor(QPalette::PlaceholderText, NThemeColor(NFluentColorKey::TextFillColorSecondary, nTheme->themeMode()));
            input->setPalette(inputPalette);
        }
    };
    updateTheme();
    QObject::connect(nTheme, &NTheme::themeModeChanged, window, updateTheme);
    auto* layout = new QVBoxLayout(window);
    auto* nav = new NNavigationView(window);
    nav->setObjectName("paneDemoNavigation");
    nav->setBackButtonVisible(true);
    nav->setDisplayMode(topDemo ? NNavigationType::Maximal : NNavigationType::Auto);
    layout->addWidget(nav, 1);
    auto makePage = [topDemo](const QString& title) {
        auto* page = new QWidget;
        auto* content = new QVBoxLayout(page);
        content->setContentsMargins(24, 24, 24, 24);
        content->addWidget(new NLabel(title, NLabelType::Title, page));
        auto* description = new NLabel(topDemo
            ? "点击工作区可打开分类首页与子页面菜单。缩窄窗口后，其余入口会收进“更多”。切换顶部与左侧布局后，当前页面、输入内容和历史会保留。"
            : "切换导航页面后，点击左上角返回按钮或按 Alt+Left 返回。紧凑与最小模式下，返回操作会先收起已展开的面板。", NLabelType::Body, page);
        description->setWordWrap(true);
        content->addWidget(description);
        auto* input = new NLineEdit(page);
        input->setPlaceholderText("在这里输入，检查返回后内容是否保留");
        content->addWidget(input);
        content->addStretch();
        return page;
    };
    nav->addPageNode("首页", makePage("首页"), NRegularIconType::Home16Regular);
    QString group;
    nav->addExpanderNode("工作区", makePage("工作区首页"), group, NRegularIconType::Folder16Regular);
    nav->addPageNode("文档与项目资料", makePage("文档与项目资料"), group, 12, NRegularIconType::Document16Regular);
    nav->expandNavigationNode(group);
    QString footer;
    nav->addFooterNode("消息通知", makePage("消息通知"), footer, 6, NRegularIconType::Info16Regular);
    QString refreshKey;
    if (topDemo) {
        nav->addPageNode("项目概览", makePage("项目概览"), NRegularIconType::Document16Regular);
        nav->addPageNode("数据统计", makePage("数据统计"), NRegularIconType::Document16Regular);
        nav->addPageNode("任务管理", makePage("任务管理"), NRegularIconType::Document16Regular);
        nav->addPageNode("资源归档", makePage("资源归档"), NRegularIconType::Document16Regular);
        nav->addActionNode("刷新", refreshKey, NRegularIconType::ArrowClockwise16Regular);
        auto* title = new NLabel("工作台", NLabelType::BodyStrong, window);
        nav->setHeaderWidget(title);
        nav->setPanePosition(NNavigationType::TopPane);
    }
    auto* controls = new QGridLayout;
    auto* position = new NComboBox({"左侧 Left", "顶部 Top"}, window);
    position->setObjectName("paneDemoPosition");
    position->setCurrentIndex(topDemo ? 1 : 0);
    auto* mode = new NComboBox({"自动 Auto", "完整 Maximal", "紧凑 Compact", "最小 Minimal"}, window);
    mode->setObjectName("paneDemoMode");
    if (topDemo) mode->setCurrentIndex(1);
    auto* backVisible = new NToggleSwitch("显示返回按钮", window);
    backVisible->setObjectName("paneDemoBackVisible");
    backVisible->setChecked(true);
    auto* clear = new NPushButton("清空历史", window);
    clear->setObjectName("paneDemoClearHistory");
    controls->addWidget(new NLabel("导航位置", window), 0, 0);
    controls->addWidget(position, 0, 1);
    controls->addWidget(new NLabel("左侧模式", window), 0, 2);
    controls->addWidget(mode, 0, 3);
    controls->addWidget(backVisible, 4, 0, 1, 2);
    controls->addWidget(clear, 4, 3);
    auto makeSizeInput = [window](const QString& name, int minimum, int maximum, int value) {
        auto* input = new NSpinBox(window);
        input->setObjectName(name);
        input->setRange(minimum, maximum);
        input->setValue(value);
        return input;
    };
    auto* expandedWidth = makeSizeInput("paneDemoExpandedWidth", 160, 600, nav->expandedPaneWidth());
    auto* compactWidth = makeSizeInput("paneDemoCompactWidth", 47, 600, nav->compactPaneWidth());
    auto* compactThreshold = makeSizeInput("paneDemoCompactThreshold", 0, 1600, nav->compactModeThresholdWidth());
    auto* expandedThreshold = makeSizeInput("paneDemoExpandedThreshold", 0, 1600, nav->expandedModeThresholdWidth());
    expandedWidth->setAccessibleName("展开面板宽度");
    compactWidth->setAccessibleName("紧凑面板宽度");
    compactThreshold->setAccessibleName("进入紧凑模式的宽度阈值");
    expandedThreshold->setAccessibleName("进入完整模式的宽度阈值");
    controls->addWidget(new NLabel("展开宽度", window), 1, 0);
    controls->addWidget(expandedWidth, 1, 1);
    controls->addWidget(new NLabel("紧凑宽度", window), 1, 2);
    controls->addWidget(compactWidth, 1, 3);
    controls->addWidget(new NLabel("紧凑阈值", window), 2, 0);
    controls->addWidget(compactThreshold, 2, 1);
    controls->addWidget(new NLabel("完整阈值", window), 2, 2);
    controls->addWidget(expandedThreshold, 2, 3);
    auto* apply = new NPushButton("应用配置", window);
    apply->setObjectName("paneDemoApply");
    auto* reset = new NPushButton("恢复默认", window);
    reset->setObjectName("paneDemoReset");
    controls->addWidget(apply, 3, 1);
    controls->addWidget(reset, 3, 3);
    if (topDemo) {
        for (int i = 0; i < controls->count(); ++i) {
            int row, column, rowSpan, columnSpan;
            controls->getItemPosition(i, &row, &column, &rowSpan, &columnSpan);
            if (row > 0 && row < 4 && controls->itemAt(i)->widget()) controls->itemAt(i)->widget()->hide();
        }
    }
    layout->addLayout(controls);
    auto* hint = new NLabel(topDemo
        ? "调整窗口宽度观察“更多”菜单；左右方向键移动焦点，Enter / Space 触发入口，下方向键打开分组。刷新操作只累计执行次数。"
        : "Auto 模式按导航视图宽度切换：小于紧凑阈值为最小模式，达到完整阈值为完整模式，其余为紧凑模式。拖动窗口边缘可观察变化。", NLabelType::Caption, window);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    auto* status = new NLabel(window);
    status->setObjectName("paneDemoStatus");
    status->setWordWrap(true);
    layout->addWidget(status);
    auto actionCount = std::make_shared<int>(0);
    auto updateStatus = [=] {
        const QString modeName = nav->effectiveDisplayMode() == NNavigationType::Maximal ? "完整"
            : (nav->effectiveDisplayMode() == NNavigationType::Compact ? "紧凑" : "最小");
        const bool top = nav->panePosition() == NNavigationType::TopPane;
        mode->setEnabled(!top);
        expandedWidth->setEnabled(!top);
        compactWidth->setEnabled(!top);
        compactThreshold->setEnabled(!top && nav->getDisplayMode() == NNavigationType::Auto);
        expandedThreshold->setEnabled(!top && nav->getDisplayMode() == NNavigationType::Auto);
        status->setText(topDemo ? QString("当前模式：%1 · 历史：%2 条 · 操作执行：%3 次")
            .arg(top ? "顶部" : modeName).arg(nav->historyCount()).arg(*actionCount)
            : QString("当前模式：%1 · 面板%2 · 历史：%3 条")
            .arg(top ? "顶部" : modeName, nav->isPaneOpen() ? "展开" : "收起").arg(nav->historyCount()));
        clear->setEnabled(nav->hasNavigationHistory());
    };
    QObject::connect(mode, QOverload<int>::of(&NComboBox::currentIndexChanged), window, [=](int index) {
        const NNavigationType::NavigationDisplayMode modes[]{NNavigationType::Auto, NNavigationType::Maximal,
            NNavigationType::Compact, NNavigationType::Minimal};
        nav->setDisplayMode(modes[index]);
    });
    QObject::connect(position, QOverload<int>::of(&NComboBox::currentIndexChanged), window, [=](int index) {
        nav->setPanePosition(index == 0 ? NNavigationType::LeftPane : NNavigationType::TopPane);
    });
    QObject::connect(backVisible, &NToggleSwitch::checkedChanged, nav, &NNavigationView::setBackButtonVisible);
    QObject::connect(clear, &NPushButton::clicked, nav, &NNavigationView::clearNavigationHistory);
    QObject::connect(nav, &NNavigationView::navigationStateChanged, window, updateStatus);
    QObject::connect(nav, &NNavigationView::displayModeChanged, window, updateStatus);
    QObject::connect(nav, &NNavigationView::paneOpenChanged, window, updateStatus);
    QObject::connect(nav, &NNavigationView::panePositionChanged, window, updateStatus);
    QObject::connect(nav, &NNavigationView::itemInvoked, window, [=](auto type, const QString&) {
        if (type == NNavigationType::ActionNode) { ++*actionCount; updateStatus(); }
    });
    auto applySizes = [=] {
        nav->setExpandedPaneWidth(expandedWidth->value());
        nav->setCompactPaneWidth(compactWidth->value());
        nav->setExpandedModeThresholdWidth(expandedThreshold->value());
        nav->setCompactModeThresholdWidth(compactThreshold->value());
        expandedWidth->setValue(nav->expandedPaneWidth());
        compactWidth->setValue(nav->compactPaneWidth());
        compactThreshold->setValue(nav->compactModeThresholdWidth());
        expandedThreshold->setValue(nav->expandedModeThresholdWidth());
        updateStatus();
    };
    QObject::connect(apply, &NPushButton::clicked, window, applySizes);
    QObject::connect(reset, &NPushButton::clicked, window, [=] {
        expandedWidth->setValue(300);
        compactWidth->setValue(47);
        compactThreshold->setValue(550);
        expandedThreshold->setValue(850);
        applySizes();
    });
    updateStatus();
    updateTheme();
    window->show();
}

void showNodeStateDemo(QWidget* parent) {
    auto* window = new QWidget(parent, Qt::Window);
    window->setObjectName("navigationNodeStateDemo");
    window->setWindowTitle("导航节点状态、结构与事件");
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->resize(1000, 840);
    window->setMinimumSize(800, 740);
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
    auto* workspace = makePage("工作区首页", "工作区同时拥有首页和子页面。点击导航标题进入本页，点击右侧箭头展开或收起子项；键盘 Enter / Space 进入首页，左右方向键控制展开状态。紧凑模式菜单的第一项也可进入首页。");
    nav->addExpanderNode("工作区", workspace, groupKey, NRegularIconType::Folder16Regular);
    auto* documents = makePage("文档页面", "可在下方修改此入口的标题、图标和状态。隐藏或禁用当前入口时，页面内容仍然保留。");
    auto* draft = new NLineEdit(documents);
    draft->setProperty("demoRole", "nodeMoveDraft");
    draft->setPlaceholderText("输入一些文字，再移动文档入口，检查内容是否保留");
    qobject_cast<QVBoxLayout*>(documents->layout())->insertWidget(2, draft);
    nav->addPageNode("文档", documents, groupKey, NRegularIconType::Document16Regular);
    auto* reports = makePage("报表页面", "试着禁用或隐藏工作区分组，观察其子项、搜索建议和紧凑模式菜单。");
    nav->addPageNode("报表", reports, groupKey, NRegularIconType::Document16Regular);
    QString archiveKey;
    nav->addExpanderNode("归档", archiveKey, NRegularIconType::Folder16Regular);
    auto* reference = makePage("参考资料", "页面和整组导航都可以移动。移动当前入口时，页面、输入内容和返回历史会保留。");
    nav->addPageNode("参考资料", reference, archiveKey, NRegularIconType::Document16Regular);
    QString refreshKey, checkKey;
    nav->addActionNode("刷新工作区", refreshKey, groupKey, NRegularIconType::ArrowClockwise16Regular);
    nav->addActionNode("检查更新", checkKey, NRegularIconType::ArrowClockwise16Regular);
    QString settingsKey, helpKey;
    nav->addFooterNode("设置", makePage("设置页面", "带页面的页脚支持导航、历史返回，以及相同的节点状态操作。"),
                       settingsKey, 0, NRegularIconType::Settings16Regular);
    nav->addFooterNode("帮助", helpKey, 0, NRegularIconType::Info16Regular);
    nav->expandNavigationNode(groupKey);
    nav->expandNavigationNode(archiveKey);

    struct DemoNode {
        QString key;
        QString title;
        QString kind;
        NRegularIconType::Icon icon;
        bool hasPage;
    };
    const QList<DemoNode> nodes{
        {home->property("NPageKey").toString(), "首页", "页面", NRegularIconType::Home16Regular, true},
        {groupKey, "工作区", "分组首页", NRegularIconType::Folder16Regular, true},
        {documents->property("NPageKey").toString(), "文档", "页面", NRegularIconType::Document16Regular, true},
        {reports->property("NPageKey").toString(), "报表", "页面", NRegularIconType::Document16Regular, true},
        {settingsKey, "设置", "页脚页面", NRegularIconType::Settings16Regular, true},
        {helpKey, "帮助", "页脚动作", NRegularIconType::Info16Regular, false},
        {archiveKey, "归档", "分组", NRegularIconType::Folder16Regular, false},
        {reference->property("NPageKey").toString(), "参考资料", "页面", NRegularIconType::Document16Regular, true},
        {checkKey, "检查更新", "操作", NRegularIconType::ArrowClockwise16Regular, false},
        {refreshKey, "刷新工作区", "操作", NRegularIconType::ArrowClockwise16Regular, false},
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
    auto* destination = new NComboBox(window);
    destination->setObjectName("nodeMoveDestination");
    destination->setAccessibleName("移动目标分组");
    destination->addItem("保持所属分组");
    destination->addItem("导航根级", QString());
    destination->addItem("工作区", groupKey);
    destination->addItem("归档", archiveKey);
    auto* position = new NSpinBox(window);
    position->setProperty("demoRole", "nodeMoveIndex");
    position->setAccessibleName("移动后的位置，从零开始");
    position->setRange(-1, nodes.size() - 1);
    position->setSpecialValueText("末尾");
    auto* move = new NPushButton("移动节点", window);
    move->setProperty("demoRole", "nodeMoveApply");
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
    controls->addWidget(new NLabel("移动到", window), 3, 0);
    controls->addWidget(destination, 3, 1);
    controls->addWidget(new NLabel("位置（从 0 开始）", window), 3, 2);
    controls->addWidget(position, 3, 3);
    controls->addWidget(move, 3, 4);
    layout->addLayout(controls);

    auto* hint = new NLabel("分组状态影响子项；程序跳转可进入隐藏或禁用页面。移动整组会携带子项，页脚只能在页脚内排序。位置包含隐藏节点。",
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

    struct EventCounts { int invoked{0}; int selected{0}; int actions{0}; };
    auto counts = std::make_shared<EventCounts>();
    auto updateStatus = [=] {
        status->setText(QString("用户触发 %1 次  ·  选中变化 %2 次  ·  操作执行 %3 次  ·  当前页面：%4")
            .arg(counts->invoked).arg(counts->selected).arg(counts->actions).arg(nav->getNodeTitle(nav->currentRouteKey())));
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
        const QSignalBlocker destinationBlocker(destination);
        destination->setCurrentIndex(0);
        destination->setEnabled(node.key != settingsKey && node.key != helpKey);
        destination->setItemText(2, nav->getNodeTitle(groupKey));
        destination->setItemText(3, nav->getNodeTitle(archiveKey));
        position->setValue(nav->getNodeIndex(node.key));
    };
    QObject::connect(target, QOverload<int>::of(&NComboBox::currentIndexChanged), window, syncControls);
    auto applyTitle = [=] {
        const int index = target->currentIndex();
        const auto& node = nodes.at(index);
        nav->setNodeTitle(node.key, titleEdit->text());
        target->setItemText(index, node.kind + " · " + (titleEdit->text().isEmpty() ? "（空标题）" : titleEdit->text()));
        destination->setItemText(2, nav->getNodeTitle(groupKey));
        destination->setItemText(3, nav->getNodeTitle(archiveKey));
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
    QObject::connect(destination, QOverload<int>::of(&NComboBox::currentIndexChanged), window,
                     [=] { position->setValue(-1); });
    QObject::connect(move, &NPushButton::clicked, window, [=] {
        const QString key = target->currentData().toString();
        const auto result = destination->currentIndex() == 0
            ? nav->moveNavigationNode(key, position->value())
            : nav->moveNavigationNode(key, destination->currentData().toString(), position->value());
        if (result == NNavigationType::Success) {
            position->setValue(nav->getNodeIndex(key));
            return;
        }
        const QString reason = result == NNavigationType::TargetNodeCycleError ? "分组不能移入自身或后代"
            : (result == NNavigationType::TargetNodeDepthLimit ? "移动后层级超过上限"
            : (result == NNavigationType::TargetNodeIndexError ? "位置超出目标分组范围，可选择末尾"
            : "目标分组不可用"));
        events->appendPlainText("无法移动 · " + reason);
    });
    QObject::connect(nav, &NNavigationView::navigationNodeMoved, window,
                     [=](auto type, const QString& key, const QString& parent, int index) {
        const QString location = type == NNavigationType::FooterNode ? "页脚"
            : (parent.isEmpty() ? "导航根级" : nav->getNodeTitle(parent));
        events->appendPlainText(QString("navigationNodeMoved ·「%1」→ %2，第 %3 项")
                                   .arg(nav->getNodeTitle(key), location).arg(index + 1));
        updateStatus();
    });
    QObject::connect(nav, &NNavigationView::navigationStateChanged, window, updateStatus);
    QObject::connect(nav, &NNavigationView::itemInvoked, window, [=](auto type, const QString& key) {
        ++counts->invoked;
        if (type == NNavigationType::ActionNode) ++counts->actions;
        const QString kind = type == NNavigationType::ExpanderNode ? "分组"
            : (type == NNavigationType::FooterNode ? "页脚" : (type == NNavigationType::ActionNode ? "操作" : "页面"));
        events->appendPlainText(QString("itemInvoked · 用户触发%1「%2」").arg(kind, nav->getNodeTitle(key)));
        updateStatus();
    });
    QObject::connect(nav, &NNavigationView::selectionChanged, window, [=](const QString& key) {
        ++counts->selected;
        events->appendPlainText("selectionChanged · 当前页面「" + nav->getNodeTitle(key) + "」");
        updateStatus();
    });
    QObject::connect(reset, &NPushButton::clicked, window, [=] {
        draft->clear();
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
        nav->moveNavigationNode(nodes.at(0).key, QString(), 0);
        nav->moveNavigationNode(groupKey, QString(), 1);
        nav->moveNavigationNode(archiveKey, QString(), 2);
        nav->moveNavigationNode(nodes.at(2).key, groupKey, 0);
        nav->moveNavigationNode(nodes.at(3).key, groupKey, 1);
        nav->moveNavigationNode(nodes.at(7).key, archiveKey, 0);
        nav->moveNavigationNode(checkKey, QString(), 3);
        nav->moveNavigationNode(refreshKey, groupKey, 2);
        nav->moveNavigationNode(settingsKey, 0);
        nav->moveNavigationNode(helpKey, 1);
        nav->expandNavigationNode(groupKey);
        nav->expandNavigationNode(archiveKey);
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

void showNavigationGroupingDemo(QWidget* parent) {
    auto* window = new QWidget(parent, Qt::Window);
    window->setObjectName("navigationGroupingDemo");
    window->setWindowTitle("导航分隔线与分组标题");
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->resize(900, 760);
    window->setMinimumSize(660, 640);
    window->setAutoFillBackground(true);
    auto updateTheme = [window] {
        auto palette = window->palette();
        palette.setColor(QPalette::Window, NThemeColor(NFluentColorKey::SolidBackgroundFillColorBase, nTheme->themeMode()));
        palette.setColor(QPalette::WindowText, NThemeColor(NFluentColorKey::TextFillColorPrimary, nTheme->themeMode()));
        palette.setColor(QPalette::Text, NThemeColor(NFluentColorKey::TextFillColorPrimary, nTheme->themeMode()));
        palette.setColor(QPalette::PlaceholderText, NThemeColor(NFluentColorKey::TextFillColorSecondary, nTheme->themeMode()));
        window->setPalette(palette);
        for (auto* input : window->findChildren<QLineEdit*>()) {
            auto inputPalette = input->palette();
            inputPalette.setColor(QPalette::PlaceholderText, palette.color(QPalette::PlaceholderText));
            input->setPalette(inputPalette);
        }
    };
    updateTheme();
    QObject::connect(nTheme, &NTheme::themeModeChanged, window, updateTheme);
    auto* layout = new QVBoxLayout(window);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);
    auto* nav = new NNavigationView(window);
    nav->setObjectName("groupingNavigation");
    nav->setDisplayMode(NNavigationType::Maximal);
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
    QString commonHeader, workspaceHeader, projectHeader, referenceHeader;
    QString rootSeparator, projectSeparator, group, settings;
    nav->addHeaderNode("常用", commonHeader);
    nav->addPageNode("首页", makePage("分隔线与分组标题", "标题用于说明后续条目的用途，分隔线用于划分区域。它们不会被选中，也不会切换页面。可用下方控件调整显示方式。"),
                     NRegularIconType::Home16Regular);
    nav->addSeparatorNode(rootSeparator);
    nav->addHeaderNode("工作区", workspaceHeader);
    nav->addExpanderNode("项目", group, NRegularIconType::Folder16Regular);
    nav->addHeaderNode("项目页面", projectHeader, group);
    nav->addPageNode("文档", makePage("文档", "标题和分隔线也可放在可折叠分组内。折叠“项目”可以查看混合行高的收起效果。"),
                     group, NRegularIconType::Document16Regular);
    nav->addPageNode("报表", makePage("报表", "使用方向键浏览导航，焦点会跳过标题和分隔线。"),
                     group, NRegularIconType::Document16Regular);
    nav->addSeparatorNode(projectSeparator, group);
    nav->addHeaderNode("参考", referenceHeader, group);
    nav->addPageNode("参考资料", makePage("参考资料", "紧凑模式下，点击“项目”图标查看含标题和分隔线的弹出菜单。"),
                     group, NRegularIconType::Info16Regular);
    nav->addFooterNode("设置", makePage("设置", "页脚入口保持在导航底部。"), settings, 0, NRegularIconType::Settings16Regular);
    nav->expandNavigationNode(group);

    auto* controls = new QGridLayout;
    controls->setHorizontalSpacing(12);
    controls->setVerticalSpacing(10);
    controls->setColumnStretch(1, 1);
    auto* mode = new NComboBox({"完整 Maximal", "紧凑 Compact", "最小 Minimal"}, window);
    mode->setObjectName("groupingDisplayMode");
    mode->setAccessibleName("导航显示模式");
    auto* headers = new NToggleSwitch("显示标题", window);
    headers->setObjectName("groupingHeadersVisible");
    headers->setChecked(true);
    auto* separators = new NToggleSwitch("显示分隔线", window);
    separators->setObjectName("groupingSeparatorsVisible");
    separators->setChecked(true);
    auto* title = new NLineEdit(window);
    title->setProperty("demoRole", "groupingHeaderTitle");
    title->setAccessibleName("项目内的标题");
    title->setText("项目页面");
    auto* apply = new NPushButton("应用标题", window);
    apply->setProperty("demoRole", "groupingApplyTitle");
    controls->addWidget(new NLabel("显示模式", window), 0, 0);
    controls->addWidget(mode, 0, 1);
    controls->addWidget(headers, 0, 2);
    controls->addWidget(separators, 0, 3);
    controls->addWidget(new NLabel("项目内标题", window), 1, 0);
    controls->addWidget(title, 1, 1, 1, 2);
    controls->addWidget(apply, 1, 3);
    layout->addLayout(controls);
    auto* hint = new NLabel("紧凑侧栏隐藏标题、保留分隔线；分组菜单仍显示标题。标题本身不包含子项。", NLabelType::Caption, window);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    QObject::connect(mode, qOverload<int>(&NComboBox::currentIndexChanged), window, [nav](int index) {
        const NNavigationType::NavigationDisplayMode modes[]{NNavigationType::Maximal, NNavigationType::Compact, NNavigationType::Minimal};
        if (index >= 0 && index < 3) nav->setDisplayMode(modes[index]);
    });
    const QStringList headerKeys{commonHeader, workspaceHeader, projectHeader, referenceHeader};
    QObject::connect(headers, &NToggleSwitch::checkedChanged, window, [nav, headerKeys](bool visible) {
        for (const auto& key : headerKeys) nav->setNodeVisible(key, visible);
    });
    const QStringList separatorKeys{rootSeparator, projectSeparator};
    QObject::connect(separators, &NToggleSwitch::checkedChanged, window, [nav, separatorKeys](bool visible) {
        for (const auto& key : separatorKeys) nav->setNodeVisible(key, visible);
    });
    QObject::connect(apply, &NPushButton::clicked, window, [nav, projectHeader, title] {
        nav->setNodeTitle(projectHeader, title->text());
    });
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

    auto* paneLayout = new QVBoxLayout;
    auto* paneDescription = new NLabel("体验内置返回按钮与 Alt+Left，配置展开 / 紧凑宽度和自适应阈值，调整窗口大小观察面板、分组与徽章。", NLabelType::Body, this);
    paneDescription->setWordWrap(true);
    paneLayout->addWidget(paneDescription);
    auto* paneButton = new NPushButton("面板与返回演示", this);
    paneButton->setProperty("demoRole", "openNavigationPaneDemo");
    connect(paneButton, &NPushButton::clicked, this, [this] { showPaneDemo(this); });
    paneLayout->addWidget(paneButton, 0, Qt::AlignLeft);
    addSection("面板与返回", paneLayout);

    auto* topLayout = new QVBoxLayout;
    auto* topDescription = new NLabel("根节点横向排列，分组通过下拉菜单展开，未显示的入口进入“更多”。支持页脚、搜索、返回，以及顶部 / 左侧布局切换。", NLabelType::Body, this);
    topDescription->setWordWrap(true);
    topLayout->addWidget(topDescription);
    auto* topButton = new NPushButton("顶部导航演示", this);
    topButton->setProperty("demoRole", "openTopNavigationDemo");
    connect(topButton, &NPushButton::clicked, this, [this] { showPaneDemo(this, true); });
    topLayout->addWidget(topButton, 0, Qt::AlignLeft);
    addSection("顶部导航", topLayout);

    auto* stateLayout = new QVBoxLayout;
    stateLayout->setSpacing(12);
    auto* stateDescription = new NLabel("工作区包含分类首页和子页面：点击标题进入首页，点击箭头展开子项。“刷新工作区”和“检查更新”演示无页面操作，只增加执行次数。还可编辑状态、移动节点和观察事件。",
                                        NLabelType::Body, this);
    stateDescription->setWordWrap(true);
    stateLayout->addWidget(stateDescription);
    auto* stateButton = new NPushButton("节点状态与结构演示", this);
    stateButton->setProperty("demoRole", "openNodeStateDemo");
    stateButton->setFixedSize(180, 40);
    connect(stateButton, &NPushButton::clicked, this, [this] { showNodeStateDemo(this); });
    stateLayout->addWidget(stateButton, 0, Qt::AlignLeft);
    addSection("节点状态与结构", stateLayout);

    auto* groupingLayout = new QVBoxLayout;
    groupingLayout->setSpacing(12);
    auto* groupingDescription = new NLabel("在根级和可折叠分组内加入静态标题与分隔线，切换显示模式并调整标题和可见性。", NLabelType::Body, this);
    groupingDescription->setWordWrap(true);
    groupingLayout->addWidget(groupingDescription);
    auto* groupingButton = new NPushButton("标题与分隔线演示", this);
    groupingButton->setProperty("demoRole", "openNavigationGroupingDemo");
    groupingButton->setFixedSize(180, 40);
    connect(groupingButton, &NPushButton::clicked, this, [this] { showNavigationGroupingDemo(this); });
    groupingLayout->addWidget(groupingButton, 0, Qt::AlignLeft);
    addSection("分隔线与分组标题", groupingLayout);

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
