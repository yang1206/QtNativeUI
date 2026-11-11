# NNavigationView 导航视图

### 介绍

导航视图是一个完整的导航容器，提供顶部或侧边导航栏和内容区域。支持多级导航、页面路由、自适应显示模式和页面管理。

### 基本用法

```cpp
// 创建导航视图
NNavigationView* navView = new NNavigationView();

// 设置显示模式
navView->setDisplayMode(NNavigationType::Auto);

// 添加页面节点
navView->addPageNode("首页", new HomePage(), NRegularIconType::Home24Regular);
navView->addPageNode("设置", new SettingsPage(), NRegularIconType::Settings24Regular);
navView->addPageNode("关于", new AboutPage(), NRegularIconType::Info24Regular);

// 设置为主窗口的中央控件
setCentralWidget(navView);
```

### 多级导航结构

```cpp
NNavigationView* navView = new NNavigationView();

// 添加展开节点（分组）
QString documentsKey, mediaKey, toolsKey;
navView->addExpanderNode("文档", documentsKey, NRegularIconType::Document24Regular);
navView->addExpanderNode("媒体", mediaKey, NRegularIconType::Video24Regular);
navView->addExpanderNode("工具", toolsKey, NRegularIconType::Wrench24Regular);

// 在分组下添加页面
navView->addPageNode("文本文档", new TextDocPage(), documentsKey, NRegularIconType::DocumentText24Regular);
navView->addPageNode("表格文档", new SpreadsheetPage(), documentsKey, NRegularIconType::Table24Regular);
navView->addPageNode("演示文档", new PresentationPage(), documentsKey, NRegularIconType::Presentation24Regular);

navView->addPageNode("图片", new ImagePage(), mediaKey, NRegularIconType::Image24Regular);
navView->addPageNode("视频", new VideoPage(), mediaKey, NRegularIconType::Video24Regular);
navView->addPageNode("音频", new AudioPage(), mediaKey, NRegularIconType::MusicNote24Regular);

navView->addPageNode("计算器", new CalculatorPage(), toolsKey, NRegularIconType::Calculator24Regular);
navView->addPageNode("日历", new CalendarPage(), toolsKey, NRegularIconType::Calendar24Regular);
```

### 分组首页与子页面

```cpp
QString projectKey, archiveKey;
navView->addExpanderNode("项目", new ProjectOverviewPage(), projectKey,
                         NRegularIconType::Folder24Regular);
navView->addPageNode("文档", new DocsPage(), projectKey, NRegularIconType::Document24Regular);
navView->addExpanderNode("归档", new ArchiveOverviewPage(), archiveKey, projectKey,
                         NFilledIconType::Folder24Filled);
```

带页面的 `addExpanderNode()` 重载在输出键之前接收 `QWidget* page`，其余参数和 Regular / Filled 图标重载与普通分组一致；独立的 `NNavigationBar` 也提供相同接口。页面不能为空或已注册到其他节点，分组类型仍为 `ExpanderNode`。分类首页计入页面总数，可使用路由参数、守卫、历史返回和页面生命周期。

完整面板中，点击标题或按 Enter / Space 进入分类首页，不改变该分组的展开状态；点击箭头或用左右方向键展开、收起，不触发页面导航。普通无页面分组仍可点击整行展开。紧凑模式中，有子项的分组打开菜单，第一项为分类首页，后续为子项；无子项时直接进入首页。

分类首页进入搜索建议。`navigateTo()`、`replaceRoute()` 和历史返回只导航页面；程序导航不会展开或收起目标分组本身。分类首页被选中时发出 `selectionChanged`。点击左侧分组箭头只控制展开；顶部入口打开分组菜单时发出 `itemInvoked`，从菜单选择首页时再发出相应的激活事件。

移动分组会保留其首页、子项、选中状态和历史。移除分组或销毁已注册的分类首页，会移除该分组及其所有子项的导航入口；其他页面实例按普通移除规则处理。

### 无页面操作项

```cpp
QString refreshKey, exportKey;
navView->addActionNode("刷新", refreshKey, NRegularIconType::ArrowClockwise16Regular);
navView->addActionNode("导出", exportKey, projectKey, NRegularIconType::Document24Regular);
connect(navView, &NNavigationView::itemInvoked, this,
        [this, refreshKey, exportKey](NNavigationType::NavigationNodeType type, const QString& key) {
    if (type != NNavigationType::ActionNode) return;
    if (key == refreshKey) refreshData();
    else if (key == exportKey) exportData();
});
```

`addActionNode()` 返回 `NodeOperateReturnType`，成功时写入节点键。根级和嵌套重载均支持 Regular / Filled 图标，嵌套重载的目标键必须是有效的展开节点。独立的 `NNavigationBar` 提供相同接口。

操作项支持鼠标、Enter / Space、搜索建议和紧凑菜单触发；只包含操作项的分组也可打开菜单。用户触发时发出一次 `itemInvoked(ActionNode, key)`，业务处理连接该信号。

操作项没有页面，不改变当前页面、选中标记和返回历史，不计入 `count()`。`navigateTo()`、`replaceRoute()` 不执行操作项，返回 `PageNotFound`。禁用、隐藏及祖先分组的状态限制与普通入口一致。

操作项支持标题、图标、数字徽章、移动和删除。触发时不自动清除徽章；业务完成后可调用 `setNodeKeyPoints(key, 0)` 清除。添加信号的页面参数为 `nullptr`，节点类型为 `ActionNode`。

### 分隔线与分组标题

```cpp
QString commonHeader, separator, group, projectHeader;
navView->addHeaderNode("常用", commonHeader);
navView->addPageNode("首页", new HomePage(), NRegularIconType::Home24Regular);
navView->addSeparatorNode(separator);
navView->addExpanderNode("项目", group, NRegularIconType::Folder24Regular);
navView->addHeaderNode("项目页面", projectHeader, group);
navView->addPageNode("文档", new DocsPage(), group, NRegularIconType::Document24Regular);

navView->setNodeTitle(projectHeader, "工作资料");
navView->setNodeVisible(separator, false);
```

`addHeaderNode()` 和 `addSeparatorNode()` 返回 `NodeOperateReturnType`，成功时写入节点键。省略目标分组键或传空字符串时添加到根级；非空目标必须是展开节点，节点深度最多为 10 层。独立使用的 `NNavigationBar` 提供相同方法。

标题是静态说明，不能包含子项；需要包含子项时使用 `addExpanderNode()`。标题和分隔线不响应点击或键盘激活，不进入搜索、路由和页面计数，也不发出 `itemInvoked` 或 `selectionChanged`。两者都支持按节点键隐藏、移动和移除，并计入同级位置。

紧凑侧栏隐藏标题、保留分隔线；分组弹出菜单仍显示标题和分隔线。覆盖式打开面板时显示标题。模式切换不改变 `isNodeVisible()` 返回的自身显示设置。隐藏分组会同时隐藏其内部的标题和分隔线。

### 调整顺序与所属分组

```cpp
const QString pageKey = documentsPage->property("NPageKey").toString();

navView->moveNavigationNode(pageKey, 0);                   // 移到同级第一项
navView->moveNavigationNode(pageKey, -1);                  // 移到同级末尾
navView->moveNavigationNode(pageKey, archiveGroupKey, 0);  // 移入归档分组，放在第一项
navView->moveNavigationNode(pageKey, QString());           // 移到导航根级末尾
navView->moveNavigationNode(groupKey, archiveGroupKey);    // 移动整组及其所有子项

const int index = navView->getNodeIndex(pageKey);
const QString parentKey = navView->getNodeParentKey(pageKey);
```

位置从 `0` 开始，表示移动完成后的同级位置；`-1` 表示末尾。隐藏节点也计入位置。页脚使用两个参数的重载调整内部顺序，不能与主导航互移。

移动保留节点键、页面实例、徽章、节点自身的启用和显示设置，以及分组展开状态。子项继承目标分组的启用和显示状态；移动当前页面不会切换页面、改变内容栈索引或追加历史。目标分组保持原有展开状态，当前页移入折叠分组时，选中标记显示在可见的祖先分组上。

成功移动发出一次 `navigationNodeMoved`，不发出添加、移除或页面选中变化信号。移动到原位置返回 `Success`，不发出移动信号。结构变化会关闭已打开的紧凑菜单，再次展开时显示新结构。

### 页面路由系统

```cpp
NNavigationView* navView = new NNavigationView();

// 添加页面
navView->addPageNode("用户列表", new UserListPage(), NRegularIconType::People24Regular);
auto* detailPage = new UserDetailPage();
navView->addPageNode("用户详情", detailPage, NRegularIconType::Person24Regular);
navView->addPageNode("编辑用户", new EditUserPage(), NRegularIconType::Edit24Regular);

// 导航到指定页面并传递参数
QVariantMap params;
params["userId"] = 123;
params["mode"] = "edit";
const auto result = navView->navigateTo(detailPage->property("NPageKey").toString(), params);
if (result == NNavigationRouterType::RouteRejected) {
    // 当前页面或目标页面的守卫拒绝了请求。
}

// 替换当前页面，保留原有返回历史。
navView->replaceRoute(detailPage->property("NPageKey").toString(), params);

// 监听路由变化
connect(navView, &NNavigationView::routeChanged, 
        [](const QString& pageKey, const QVariantMap& params) {
    qDebug() << "导航到页面：" << pageKey;
    qDebug() << "参数：" << params;
});

// 返回上一页
navView->navigateBack();

// 监听返回事件
connect(navView, &NNavigationView::routeBack,
        [](const QString& fromKey, const QString& toKey, const QVariantMap& params) {
    qDebug() << "从" << fromKey << "返回到" << toKey;
});
```

### 徽章和通知

```cpp
NNavigationView* navView = new NNavigationView();

// 添加带徽章的页面
auto* messages = new MessagePage();
auto* notifications = new NotificationPage();
navView->addPageNode("消息", messages, 5, NRegularIconType::Mail24Regular);
navView->addPageNode("通知", notifications, 99, NRegularIconType::Alert24Regular);
const QString messagesKey = messages->property("NPageKey").toString();
const QString notificationsKey = notifications->property("NPageKey").toString();

// 动态更新徽章
navView->setNodeKeyPoints(messagesKey, 3);  // 更新消息数量
navView->setNodeKeyPoints(notificationsKey, 0);  // 清除通知徽章

// 获取当前徽章数量
int messageCount = navView->getNodeKeyPoints(messagesKey);
```

### 页脚节点

```cpp
NNavigationView* navView = new NNavigationView();

// 添加普通页面
navView->addPageNode("首页", new HomePage(), NRegularIconType::Home24Regular);
navView->addPageNode("文档", new DocsPage(), NRegularIconType::Document24Regular);

// 添加页脚节点（通常用于设置、帮助等）
QString settingsKey, helpKey;
navView->addFooterNode("设置", new SettingsPage(), settingsKey, 0, NRegularIconType::Settings24Regular);
navView->addFooterNode("帮助", new HelpPage(), helpKey, 0, NRegularIconType::QuestionCircle24Regular);
```

### 动态更新导航入口

节点操作使用节点键，标题不是节点键。页面添加成功后，可通过页面的 `NPageKey` 属性获取键；分组、页脚、标题和分隔线的键通过添加方法的输出参数获取。

```cpp
const QString settingsKey = settingsPage->property("NPageKey").toString();
navView->setNodeTitle(settingsKey, "应用设置");
navView->setNodeIcon(settingsKey, NFilledIconType::Settings24Filled);
navView->setNodeEnabled(settingsKey, false);
navView->setNodeVisible(settingsKey, false);
```

标题和图标同步到导航树、页脚、搜索建议及已打开的紧凑菜单。设置 Regular 图标会清除 Filled 图标，反之亦然；传入对应枚举的 `None` 可清除图标。

禁用项不能通过鼠标、键盘、搜索或紧凑菜单触发。隐藏项不占导航空间，也不出现在搜索和菜单中。分组的禁用或隐藏状态对其子项生效；恢复分组时，子项自身的设置保留。

禁用和隐藏只控制导航入口，不删除页面或历史，不改变当前页面。程序仍可通过 `navigateTo()`、`replaceRoute()` 或返回历史进入相应页面，路由守卫照常执行。隐藏状态与分组展开状态相互独立。

`isNodeEnabled()` 和 `isNodeVisible()` 返回节点自身的设置，不包含祖先分组的限制；折叠分组不会将其子项的 `isNodeVisible()` 改为 `false`。

### 自定义头部和搜索

```cpp
NNavigationView* navView = new NNavigationView();

// 创建自定义头部控件
QWidget* headerWidget = new QWidget();
QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);

NLabel* titleLabel = new NLabel("我的应用", NLabelType::Title);
NPushButton* profileBtn = new NPushButton();
profileBtn->setFluentIcon(NRegularIconType::Person24Regular, 20);

headerLayout->addWidget(titleLabel);
headerLayout->addStretch();
headerLayout->addWidget(profileBtn);

navView->setHeaderWidget(headerWidget);

// 启用搜索功能
navView->setSearchVisible(true);
```

### 显示模式控制

导航位置由 `setPanePosition()` 控制，默认是 `LeftPane`。`setDisplayMode()` 设置左侧面板的展开策略，默认 `Auto`。两项配置相互独立：选择 `TopPane` 后，左侧策略保留，切回 `LeftPane` 时生效。

```cpp
NNavigationView* navView = new NNavigationView();

// 自动模式（根据窗口大小自适应）
navView->setDisplayMode(NNavigationType::Auto);

// 手动控制显示模式
navView->setDisplayMode(NNavigationType::Compact);   // 紧凑模式
navView->setDisplayMode(NNavigationType::Minimal);   // 最小模式
navView->setDisplayMode(NNavigationType::Maximal);   // 完整模式

// 监听显示模式变化
connect(navView, &NNavigationView::displayModeChanged,
        [](NNavigationType::NavigationDisplayMode mode) {
    switch (mode) {
        case NNavigationType::Minimal:
            qDebug() << "切换到最小模式";
            break;
        case NNavigationType::Compact:
            qDebug() << "切换到紧凑模式";
            break;
        case NNavigationType::Maximal:
            qDebug() << "切换到完整模式";
            break;
    }
});
```

### 顶部导航

```cpp
navView->setPanePosition(NNavigationType::TopPane);
navView->setBackButtonVisible(true);
navView->setSearchVisible(true);
```

Top 模式将导航置于内容区上方，高度为 `48` 个逻辑像素。主导航根节点从左到右排列，页脚入口位于右侧；标题、图标和数字徽章与左侧布局使用相同的节点设置。自定义头部位于返回按钮后，搜索框位于末尾。

点击页面或操作项遵守相同的 `itemInvoked`、路由守卫与选中规则。点击有子项的分组打开下拉菜单；带分类首页的分组在菜单首项提供首页入口，随后是子项。搜索建议及程序导航可直接进入分类首页。所有可用子项均隐藏、且没有首页的分组不可展开。

空间不足时，未显示的根节点和页脚入口进入“更多”菜单，顺序保持不变。当前页面属于下拉分组时标记该分组；当前入口位于溢出菜单时标记“更多”，菜单内同时标记当前页面。放大窗口后，入口会重新显示在横向导航中。

选中指示条采用拉伸、收回的两段动效，顶部与左侧的节奏一致。快速切换时从当前形状继续运动。同一分组内切换子页面、重复选择当前页面或守卫拒绝导航时，不重播指示条动画。窗口或字体尺寸改变时，指示条落在重新布局后的入口位置；隐藏、删除节点或切回左侧布局会结束原有运动。

横向入口支持 Tab、左右方向键、Home / End 移动焦点，Enter / Space 触发入口，下方向键打开分组或“更多”菜单。焦点所在入口因窗口缩窄而进入溢出菜单时，焦点移至“更多”。禁用入口和静态标题、分隔线不参与键盘触发。

Top 没有可展开的左侧面板：`isPaneOpen()` 返回 `false`，`setPaneOpen()` 不执行操作。返回按钮与 Alt+Left 直接执行历史返回。左侧展开 / 紧凑宽度配置在 Top 下保留，切回左侧布局后生效。

切换 Top 与左侧布局不重建页面、不改变历史；左侧分组的展开状态在返回左侧时恢复。Auto 按宽度计算左侧 Minimal / Compact / Maximal 策略。需要在窄窗口切换到左侧布局时，由应用调用 `setPanePosition(NNavigationType::LeftPane)`。

独立使用 `NNavigationBar` 时，也通过 `setPanePosition(NNavigationType::TopPane)` 显示横向导航，再设置控件宽度。页面导航继续使用该导航栏自身的路由。

### 面板尺寸与自适应阈值

```cpp
navView->setExpandedPaneWidth(360);
navView->setCompactPaneWidth(64);
navView->setExpandedModeThresholdWidth(1000);
navView->setCompactModeThresholdWidth(640);
navView->setDisplayMode(NNavigationType::Auto);
```

尺寸和阈值均使用 Qt 逻辑像素，无需自行乘以屏幕缩放比例。默认展开宽度为 `300`，紧凑宽度为 `47`。配置变更立即更新当前布局；面板展开与收起仍使用宽度动画。

`setExpandedPaneWidth()` 的最小值为 `160`；展开宽度减小到紧凑宽度以下时，紧凑宽度同步减小。`setCompactPaneWidth()` 将输入限制在 `47` 到展开宽度之间。getter 返回实际采用的值。独立的 `NNavigationBar` 提供同名宽度接口。

Auto 模式按 **NNavigationView 自身宽度** 判断：

| 宽度范围 | 实际模式 |
|---|---|
| 小于 `compactModeThresholdWidth()` | Minimal |
| 达到紧凑阈值、低于 `expandedModeThresholdWidth()` | Compact |
| 达到完整阈值 | Maximal |

紧凑阈值默认 `550`，完整阈值默认 `850`。负值按 `0` 处理；提高紧凑阈值超过完整阈值时，完整阈值同步提高；降低完整阈值低于紧凑阈值时，紧凑阈值同步降低。两个阈值相等时跳过 Compact 区间，均为 `0` 时 Auto 始终采用 Maximal。

阈值修改会立即重新计算 Auto 策略，显式指定的 Maximal / Compact / Minimal 不受阈值影响。阈值不会改变导航位置、当前页面或返回历史；左侧计算模式改变时发出 `displayModeChanged`。

### 返回按钮与快捷键

```cpp
navView->setBackButtonVisible(true);
```

返回按钮默认隐藏。显示后，按钮随本实例的返回历史自动启用或禁用；点击执行 `navigateBack()`，遵守页面路由守卫。守卫拒绝时，当前页面和历史保持不变。

Compact / Minimal 模式的面板展开时，返回按钮先收起面板，不消耗历史；此时没有历史也能收起面板。完整模式下，返回按钮直接返回上一页。

焦点位于 `NNavigationView` 或其子控件内时，`Alt+Left` 执行相同操作；隐藏返回按钮不关闭快捷键。快捷键不作用于其他导航实例或视图外的控件。返回操作不发出 `itemInvoked`，成功后通过 `routeBack` 等现有路由信号通知。

独立的 `NNavigationBar` 也支持 `setBackButtonVisible()` / `isBackButtonVisible()`，按钮使用其自身路由历史；`Alt+Left` 由 `NNavigationView` 提供。

### 页面过渡动画

```cpp
NNavigationView* navView = new NNavigationView();

// 设置过渡动画类型
navView->setPageTransitionType(NNavigationType::ScaleTransition);

// 设置动画时长
navView->setPageTransitionDuration(300);

// 关闭该导航视图的全部导航动画
navView->setAnimationEnabled(false);

// 可用的过渡类型：
// - NoTransition: 无动画
// - PopupTransition: 弹出效果
// - ScaleTransition: 缩放效果
// - FlipTransition: 翻转效果
// - BlurTransition: 模糊效果
// - CubeTransition: 立方体翻转
// - RippleTransition: 波纹扩散
```

`setAnimationEnabled()` 同时控制页面过渡、面板宽度、分组展开与收起、箭头旋转、分组及溢出菜单的淡入，以及左侧、底部、顶部的选中指示条，默认开启。关闭时，正在运行的导航动画立即到达最终状态，已打开的菜单保持可用。重新开启只影响后续操作，不重播已完成的切换。独立的 `NNavigationBar` 提供相同开关。

`isAnimationEnabled()` 返回配置值；样式将动画时长设为零或 Windows 关闭客户端区域动画时，导航直接显示最终状态。`setPageTransitionDuration()` 只设置页面过渡时长，`NoTransition` 只关闭页面过渡。

### 键盘与辅助功能

Tab 可在导航、搜索、返回按钮和页面内容之间移动焦点。左侧导航使用上下方向键移动行焦点，左右方向键展开或收起分组，Enter / Space 激活入口；底部使用上下方向键和 Enter / Space。顶部使用左右方向键、Home / End 移动焦点，Enter / Space 激活，下方向键打开分组菜单。键盘焦点以主题焦点边框显示，与当前页面的选中指示条分别表示。

辅助功能提供页面、分组、操作项、标题和分隔线的名称与角色，以及选中、焦点、禁用、展开和弹出菜单状态。辅助功能激活与鼠标、键盘共用路由守卫和节点状态限制。禁用项不提供激活动作，标题和分隔线不参与选择。

## API

### 构造函数

| 构造函数 | 说明 |
|---------|------|
| `NNavigationView(QWidget* parent = nullptr)` | 创建导航视图 |

### 显示模式

| 方法 | 说明 | 参数 |
|------|------|------|
| `setPanePosition(NNavigationType::NavigationPanePosition position)` | 设置导航位置，默认 `LeftPane` | `LeftPane` / `TopPane` |
| `panePosition()` | 获取导航位置 | - |
| `setDisplayMode(NNavigationType::NavigationDisplayMode mode)` | 设置显示模式 | 显示模式枚举 |
| `getDisplayMode()` | 获取配置的显示模式 | - |
| `effectiveDisplayMode()` | 获取当前宽度对应的左侧模式；Top 下也返回计算结果，供切回左侧使用 | - |
| `setPaneOpen(bool open)` | 展开或收起导航面板 | `true` / `false` |
| `isPaneOpen()` | 获取导航面板是否展开 | - |
| `setNavigationBarVisible(bool visible)` | 设置导航栏可见性 | `true` / `false` |
| `isNavigationBarVisible()` | 获取导航栏可见性 | - |
| `setBackButtonVisible(bool visible)` | 设置内置返回按钮可见性，默认隐藏 | `true` / `false` |
| `isBackButtonVisible()` | 获取返回按钮的可见性设置 | - |
| `setExpandedPaneWidth(int width)` / `expandedPaneWidth()` | 设置 / 获取展开面板宽度，默认 `300` | 逻辑像素 |
| `setCompactPaneWidth(int width)` / `compactPaneWidth()` | 设置 / 获取紧凑面板宽度，默认 `47` | 逻辑像素 |
| `setCompactModeThresholdWidth(int width)` / `compactModeThresholdWidth()` | 设置 / 获取进入 Compact 的宽度阈值，默认 `550` | 逻辑像素 |
| `setExpandedModeThresholdWidth(int width)` / `expandedModeThresholdWidth()` | 设置 / 获取进入 Maximal 的宽度阈值，默认 `850` | 逻辑像素 |

### 头部控件

| 方法 | 说明 | 参数 |
|------|------|------|
| `setHeaderWidget(QWidget* widget)` | 设置头部控件 | 控件指针 |
| `headerWidget()` | 获取头部控件 | - |
| `setSearchVisible(bool visible)` | 设置搜索框可见性 | `true` / `false` |
| `isSearchVisible()` | 获取搜索框可见性 | - |

### 节点管理

| 方法 | 说明 | 参数 |
|------|------|------|
| `addExpanderNode(QString title, QString& key, NRegularIconType::Icon icon)` | 添加展开节点 | 标题、键值、图标 |
| `addExpanderNode(QString title, QWidget* page, QString& key, NRegularIconType::Icon icon)` | 添加带分类首页的根级分组 | 标题、页面、输出键、图标（也支持 Filled） |
| `addExpanderNode(QString title, QWidget* page, QString& key, QString targetExpanderKey, NRegularIconType::Icon icon)` | 添加带分类首页的嵌套分组 | 标题、页面、输出键、父分组键、图标（也支持 Filled） |
| `addPageNode(QString title, QWidget* page, NRegularIconType::Icon icon)` | 添加页面节点 | 标题、页面、图标 |
| `addActionNode(QString title, QString& key, NRegularIconType::Icon icon)` | 添加根级无页面操作项 | 标题、输出键、图标（也支持 Filled） |
| `addActionNode(QString title, QString& key, QString targetExpanderKey, NRegularIconType::Icon icon)` | 添加分组内无页面操作项 | 标题、输出键、父分组键、图标（也支持 Filled） |
| `addFooterNode(QString title, QWidget* page, QString& key, int keyPoints, NRegularIconType::Icon icon)` | 添加页脚节点 | 标题、页面、键值、徽章、图标 |
| `addSeparatorNode(QString& key, QString targetExpanderKey = QString())` | 添加静态分隔线 | 输出键、目标分组键（空字符串为根级） |
| `addHeaderNode(QString title, QString& key, QString targetExpanderKey = QString())` | 添加静态分组标题 | 标题、输出键、目标分组键（空字符串为根级） |
| `removeNavigationNode(QString nodeKey)` | 移除导航节点 | 节点键值 |
| `moveNavigationNode(QString nodeKey, int index)` | 调整同级顺序，返回 `NodeOperateReturnType` | 节点键值、最终位置（`-1` 为末尾） |
| `moveNavigationNode(QString nodeKey, QString targetExpanderKey, int index = -1)` | 移入分组或导航根级，返回 `NodeOperateReturnType` | 节点键值、目标分组键（空字符串为根级）、最终位置 |
| `getNodeIndex(const QString& nodeKey)` | 获取同级位置，无效键返回 `-1` | 节点键值 |
| `getNodeParentKey(const QString& nodeKey)` | 获取父分组键；根级、页脚和无效键返回空字符串 | 节点键值 |
| `expandNavigationNode(QString expanderKey)` | 展开节点 | 展开器键值 |
| `collapseNavigationNode(QString expanderKey)` | 折叠节点 | 展开器键值 |
| `getNavigationNodeIsExpanded(QString expanderKey)` | 获取节点展开状态 | 展开器键值 |

以上移动和查询方法也适用于独立的 `NNavigationBar`。移动失败时不改变结构。

| 移动返回值 | 含义 |
|------------|------|
| `Success` | 移动成功，或已处于指定位置 |
| `TargetNodeInvalid` | 源节点或目标分组键无效 |
| `TargetNodeTypeError` | 目标不是分组，或尝试在页脚与主导航之间移动 |
| `TargetNodeIndexError` | 位置小于 `-1` 或超出可插入范围 |
| `TargetNodeCycleError` | 将分组移入自身或其后代 |
| `TargetNodeDepthLimit` | 移动后任一节点超过 10 层深度 |

同级排序的非负位置范围为 `0` 到同级数量减一；移入另一分组时为 `0` 到目标分组原有子项数量（含末尾位置）。

### 徽章管理

| 方法 | 说明 | 参数 |
|------|------|------|
| `setNodeKeyPoints(QString nodeKey, int keyPoints)` | 设置页面、操作项或页脚节点徽章；其他类型忽略设置 | 节点键值、徽章数量 |
| `getNodeKeyPoints(QString nodeKey)` | 获取节点徽章；不支持徽章的类型或无效键返回 `-1` | 节点键值 |

### 路由系统

| 方法 | 说明 | 参数 |
|------|------|------|
| `navigateTo(const QString& pageKey, const QVariantMap& params)` | 导航到页面 | 页面键值、参数 |
| `navigateBack(const QVariantMap& params)` | 返回上一页 | 参数 |
| `replaceRoute(const QString& pageKey, const QVariantMap& params)` | 替换当前页面，不追加历史 | 页面键值、参数 |
| `currentRouteKey()` | 获取当前路由键值 | - |
| `currentRouteParams()` | 获取当前路由参数 | - |
| `historyCount()` | 获取历史记录数量 | - |
| `clearNavigationHistory()` | 清除导航历史 | - |
| `hasNavigationHistory()` | 是否有导航历史 | - |
| `router()` | 获取当前视图的路由器 | - |

三个路由入口均返回 `NNavigationRouterType::NavigationRouteType`；结果含义见“状态、路由与生命周期”。

### 节点状态

以下方法也适用于独立使用的 `NNavigationBar`。设置方法返回 `bool`：节点存在且支持该属性时返回 `true`，键无效或不支持时返回 `false`。重复设置相同值不会刷新节点。分隔线不支持标题；标题和分隔线均不支持图标。启用静态项不会使其可选中或可激活。

| 方法 | 说明 |
|------|------|
| `setNodeTitle(const QString& key, const QString& title)` | 设置标题，可为空 |
| `getNodeTitle(const QString& key)` | 获取标题，无效键返回空字符串 |
| `setNodeIcon(const QString& key, NRegularIconType::Icon icon)` | 设置 Regular 图标 |
| `setNodeIcon(const QString& key, NFilledIconType::Icon icon)` | 设置 Filled 图标 |
| `getNodeIcon(const QString& key)` | 获取 Regular 图标，无效键或未设置时返回 `None` |
| `getNodeFilledIcon(const QString& key)` | 获取 Filled 图标，无效键或未设置时返回 `None` |
| `setNodeEnabled(const QString& key, bool enabled)` | 设置是否启用，默认启用 |
| `isNodeEnabled(const QString& key)` | 获取节点自身的启用设置，无效键返回 `false` |
| `setNodeVisible(const QString& key, bool visible)` | 设置是否显示，默认显示 |
| `isNodeVisible(const QString& key)` | 获取节点自身的显示设置，无效键返回 `false` |

### 页面管理

| 方法 | 说明 | 参数 |
|------|------|------|
| `currentWidget()` | 获取当前页面控件 | - |
| `currentIndex()` | 获取当前页面索引 | - |
| `count()` | 获取页面总数，包含分类首页，不含无页面的分组、标题、分隔线和操作项 | - |

### 动画设置

| 方法 | 说明 | 参数 |
|------|------|------|
| `setAnimationEnabled(bool enabled)` | 设置全部导航动画是否启用 | 默认 `true` |
| `isAnimationEnabled()` | 获取动画配置值 | - |
| `setPageTransitionType(NNavigationType::PageTransitionType type)` | 设置过渡动画类型 | 动画类型枚举 |
| `getPageTransitionType()` | 获取过渡动画类型 | - |
| `setPageTransitionDuration(int duration)` | 设置动画时长 | 毫秒数 |
| `pageTransitionDuration()` | 获取动画时长 | - |

### 信号

| 信号 | 说明 | 参数 |
|------|------|------|
| `itemInvoked(NNavigationType::NavigationNodeType, QString)` | 用户通过鼠标、Enter / Space、搜索或紧凑菜单触发入口，先于相应展开或路由操作发出 | 节点类型、键值 |
| `selectionChanged(QString)` | 当前选中页面键改变；清空选中时键为空 | 新的页面键 |
| `navigationNodeAdded(NNavigationType::NavigationNodeType, QString, QWidget*)` | 导航节点被添加 | 节点类型、键值、页面 |
| `navigationNodeRemoved(NNavigationType::NavigationNodeType, QString)` | 导航节点被移除 | 节点类型、键值 |
| `navigationNodeMoved(NNavigationType::NavigationNodeType, QString, QString, int)` | 节点的顺序或父分组改变 | 节点类型、键值、新父分组键、最终位置 |
| `displayModeChanged(NNavigationType::NavigationDisplayMode)` | 显示模式改变 | 新的显示模式 |
| `panePositionChanged(NNavigationType::NavigationPanePosition)` | 导航位置改变 | `LeftPane` / `TopPane` |
| `currentChanged(int)` | 当前页面改变 | 新的页面索引 |
| `routeChanged(const QString&, const QVariantMap&)` | 跳转、替换、返回或参数更新已提交；清空当前路由时键为空 | 页面键值、参数 |
| `routeBack(const QString&, const QString&, const QVariantMap&)` | 路由返回 | 来源页面、目标页面、参数 |
| `navigationStateChanged(bool)` | 导航状态改变 | 是否有历史记录 |
| `paneOpenChanged(bool)` | 导航面板展开状态改变 | 是否展开 |
| `animationEnabledChanged(bool)` | 动画配置改变 | 是否启用导航动画 |

`itemInvoked` 包括分组、操作项和无页面页脚动作；重复触发当前项、路由被守卫拒绝时仍会发出。禁用、隐藏的项不会发出，程序导航也不会发出。可以在回调中禁用、隐藏或移除该项，阻止这次入口操作。

`selectionChanged` 只在页面键变化时发出，支持程序导航和历史返回。重复选择当前页、只更新路由参数、展开分组或执行无页面动作均不会发出；守卫拒绝时也不会发出。该信号表示选中状态变化，不表示页面动画完成。

### 枚举

#### NNavigationType::NavigationNodeType

| 值 | 说明 |
|----|------|
| `PageNode` | 页面入口 |
| `FooterNode` | 页脚页面或动作 |
| `ExpanderNode` | 可折叠分组，可包含分类首页 |
| `SeparatorNode` | 静态分隔线 |
| `HeaderNode` | 静态分组标题 |
| `ActionNode` | 无页面操作项 |

添加、移动和移除信号使用对应的节点类型。标题和分隔线的 `navigationNodeAdded` 页面参数为 `nullptr`。

#### NNavigationType::NavigationPanePosition

| 值 | 说明 |
|----|------|
| `LeftPane` | 左侧导航 |
| `TopPane` | 顶部导航 |

#### NNavigationType::NavigationDisplayMode

| 值 | 说明 |
|----|------|
| `Auto` | 自动模式（根据窗口大小自适应） |
| `Minimal` | 最小模式（保留菜单按钮，展开后覆盖内容） |
| `Compact` | 紧凑模式（只显示图标） |
| `Maximal` | 完整模式（显示完整导航栏） |

#### NNavigationType::PageTransitionType

| 值 | 说明 |
|----|------|
| `NoTransition` | 无过渡效果 |
| `PopupTransition` | 弹出过渡 |
| `ScaleTransition` | 缩放过渡 |
| `FlipTransition` | 翻转过渡 |
| `BlurTransition` | 模糊过渡 |
| `CubeTransition` | 立方体翻转 |
| `RippleTransition` | 波纹扩散 |

## 主题定制

### 样式变量

| 变量 | 默认值 | 说明 |
|------|--------|------|
| 导航栏宽度（完整） | `300px` | Maximal 模式下的导航栏宽度 |
| 导航栏宽度（紧凑） | `47px` | Compact 模式下的导航栏宽度 |
| 节点高度 | `40px` | 页面、分组和页脚节点高度 |
| 标题高度 | `32px` | 静态分组标题高度 |
| 分隔线高度 | `12px` | 分隔线及上下间距 |
| 动画时长 | `250ms` | 默认页面过渡动画时长 |

### 主题适配

```cpp
// 导航视图会自动响应主题变化
connect(nTheme, &NTheme::themeModeChanged, [](NThemeType::ThemeMode mode) {
    // 导航栏和页面颜色会自动更新
});
```

## 状态、路由与生命周期

每个导航视图独立维护当前页面、选中状态和返回历史。通过 `router()` 可设置历史容量或获取导航结果。

普通 `QWidget` 页面支持导航历史；`NPageComponent` 可提供进入、离开守卫及生命周期回调。守卫拒绝时，当前页面与历史保持不变。生命周期回调内的重入导航请求返回 `RouteRejected`。

`navigateTo()`、`replaceRoute()`、`navigateBack()` 均返回 `NNavigationRouterType::NavigationRouteType`。这些入口也适用于独立的 `NNavigationBar` 和已注册的 `NPageComponent`。

| 结果 | 含义 |
|------|------|
| `Success` | 路由请求成功；重复选择相同页面和参数也返回成功 |
| `PageNotFound` | 目标键未在本实例注册为页面，包括无页面的分组、静态项和动作项 |
| `RouteRejected` | 页面守卫拒绝，或在路由处理回调中重入导航 |
| `NoHistory` | 没有可返回的页面 |
| `ObjectInvalid` | 页面组件未绑定路由，或请求过程中相关对象被销毁、移除 |

`navigateTo()` 跳转到不同页面时将原路由加入历史；`replaceRoute()` 执行相同的守卫和生命周期，但保留已有历史，不追加记录。同页参数变化会更新当前路由，不追加历史，也不重播页面过渡；相同页面、相同参数不重复触发生命周期。

重复激活当前入口会保留已有参数，不重播生命周期或页面过渡，仍发出 `itemInvoked`。程序导航与用户激活使用相同的路由守卫、历史和选中规则；用户触发事件与业务参数相互独立。

返回时恢复该历史项的参数，并由 `navigateBack(params)` 中的同名参数覆盖。`routeChanged` 在跳转、替换、返回和参数更新后统一发出；`routeBack` 额外提供返回的来源与目标。`routeChanged` 发出时，当前页面、选中入口和路由信息已经同步。

`router()` 返回本实例的路由器，查询、返回、清空历史和历史容量配置都只作用于该实例。`NPageComponent::router()` 返回页面所属的路由器，未注册时返回 `nullptr`；其导航方法在未注册时返回 `ObjectInvalid`。页面的 `routeKey()` 由注册过程分配，注销后清空。

导航视图和导航栏通过节点 API 注册和移除页面；从它们取得的托管路由器不能直接修改页面注册，`registerPage()` 返回 `false`，`unregisterPage()` / `unregisterPages()` 不执行操作。使用 `addPageNode()` 等节点入口添加页面，使用 `removeNavigationNode()` 移除。

独立使用 `NNavigationRouter` 时，`registerPage(key, page)` 成功返回 `true`，空键、空页面、重复键或页面已有所属路由器时返回 `false`。不同路由器可使用相同键；同一个页面对象同时只能注册一次。注销或销毁路由器后，页面可注册到其它路由器。

移除分组会同时移除其所有子节点，并按各节点的实际类型发出 `navigationNodeRemoved`。移除当前页面后，优先显示相邻页面。

`removeNavigationNode()` 将页面移出内容栈并隐藏，不销毁页面对象。页面由原父对象持有，调用方可重新挂接或显式销毁。外部销毁已注册页面时，对应节点自动移除。同一个页面对象只能注册到一个导航视图。

页脚超过三项时可滚动查看。无页面的页脚项作为动作项，点击时发出 `itemInvoked(FooterNode, key)`，不切换页面或记录历史。

## 面板打开状态

`getDisplayMode()` 返回配置策略，`effectiveDisplayMode()` 返回当前宽度对应的模式。`Auto` 模式下，宽度小于 550 为 `Minimal`，550 到 849 为 `Compact`，850 及以上为 `Maximal`。

```cpp
navView->setDisplayMode(NNavigationType::Compact);
navView->setPaneOpen(true);  // 在内容上方展开，不挤压页面
connect(navView, &NNavigationView::paneOpenChanged, [](bool open) {
    qDebug() << "导航面板打开:" << open;
});
```

`Minimal` 保留菜单按钮并为它预留顶部空间。`Minimal` 和 `Compact` 中点击菜单按钮可覆盖式展开；选择页面、点击遮罩或按 Escape 收起。`Maximal` 中展开和收起会调整页面可用宽度。快速改变模式或页面时，以最后一次有效请求为准；页面过渡时长为 0 表示直接切换。

树和页脚均支持用方向键定位、Enter / Space 激活。紧凑模式的分组菜单支持嵌套分组和页面组件。
