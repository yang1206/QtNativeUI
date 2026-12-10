#include "MenuPage.h"
#include <QActionGroup>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QtNativeUI/NLineEdit.h>
#include <QtNativeUI/NMenu.h>
#include <QtNativeUI/NPushButton.h>

MenuPage::MenuPage(QWidget* parent)
    : BasePage("Menu 菜单", "Menu 提供上下文菜单和下拉菜单功能，支持图标、快捷键和子菜单。", parent) {

    QHBoxLayout* basicLayout = new QHBoxLayout();
    basicLayout->setSpacing(16);

    NPushButton* basicMenuButton = new NPushButton("基本菜单", this);
    basicMenuButton->setFixedSize(120, 40);

    NMenu* basicMenu = new NMenu(this);
    basicMenu->addItem("新建");
    basicMenu->addItem("打开");
    basicMenu->addItem("保存");
    basicMenu->addSeparator();
    basicMenu->addItem("退出");

    connect(basicMenuButton, &NPushButton::clicked, [basicMenu, basicMenuButton]() {
        basicMenu->popupAt(basicMenuButton);
    });

    basicLayout->addWidget(basicMenuButton);
    basicLayout->addStretch();

    addSection("基本菜单", basicLayout);

    QHBoxLayout* iconLayout = new QHBoxLayout();
    iconLayout->setSpacing(16);

    NPushButton* iconMenuButton = new NPushButton("带图标菜单", this);
    iconMenuButton->setFixedSize(120, 40);

    NMenu* iconMenu = new NMenu(this);
    iconMenu->addItem("新建", NRegularIconType::DocumentAdd16Regular);
    iconMenu->addItem("打开", NRegularIconType::FolderOpen16Regular);
    iconMenu->addItem("保存", NRegularIconType::Save16Regular);
    iconMenu->addSeparator();
    iconMenu->addItem("退出", NRegularIconType::DismissCircle16Regular);

    connect(iconMenuButton, &NPushButton::clicked, [iconMenu, iconMenuButton]() {
        iconMenu->popupAt(iconMenuButton);
    });

    iconLayout->addWidget(iconMenuButton);
    iconLayout->addStretch();

    addSection("带图标的菜单", iconLayout);

    QHBoxLayout* shortcutLayout = new QHBoxLayout();
    shortcutLayout->setSpacing(16);

    NPushButton* shortcutMenuButton = new NPushButton("带快捷键菜单", this);
    shortcutMenuButton->setFixedSize(140, 40);

    NMenu* shortcutMenu = new NMenu(this);
    shortcutMenu->addItem("新建", NRegularIconType::DocumentAdd16Regular, QKeySequence::New);
    auto* openAction = shortcutMenu->addItem("打开", NRegularIconType::FolderOpen16Regular, QKeySequence::Open);
    shortcutMenu->setItemToolTip(openAction, tr("打开已有文件"));
    shortcutMenu->addItem("保存", NRegularIconType::Save16Regular, QKeySequence::Save);
    shortcutMenu->addSeparator();
    shortcutMenu->addItem("退出", NRegularIconType::DismissCircle16Regular, QKeySequence::Quit);

    connect(shortcutMenuButton, &NPushButton::clicked, [shortcutMenu, shortcutMenuButton]() {
        shortcutMenu->popupAt(shortcutMenuButton);
    });

    shortcutLayout->addWidget(shortcutMenuButton);
    shortcutLayout->addStretch();

    addSection("带快捷键的菜单", shortcutLayout);

    QHBoxLayout* checkableLayout = new QHBoxLayout();
    checkableLayout->setSpacing(16);

    NPushButton* checkableMenuButton = new NPushButton("可选中菜单", this);
    checkableMenuButton->setFixedSize(120, 40);

    NMenu* checkableMenu = new NMenu(this);
    checkableMenu->addCheckableItem("选项 1", NRegularIconType::Save16Regular, true);
    checkableMenu->addItem("恢复默认设置");
    checkableMenu->addCheckableItem("选项 2", false);
    checkableMenu->addCheckableItem("选项 3", false);

    connect(checkableMenuButton, &NPushButton::clicked, [checkableMenu, checkableMenuButton]() {
        checkableMenu->popupAt(checkableMenuButton);
    });

    checkableLayout->addWidget(checkableMenuButton);
    checkableLayout->addStretch();

    addSection("可选中的菜单项", checkableLayout);

    auto* radioLayout = new QHBoxLayout();
    auto* radioButton = new NPushButton(tr("视图密度"), this);
    auto* currentDensity = new QLabel(tr("当前：标准"), this);
    auto* radioMenu = new NMenu(this);
    auto* densityGroup = new QActionGroup(radioMenu);
    radioMenu->addRadioItem(tr("标准"), *densityGroup, true);
    radioMenu->addRadioItem(tr("紧凑"), *densityGroup);
    radioMenu->addRadioItem(tr("宽松"), *densityGroup);
    connect(radioButton, &NPushButton::clicked, radioMenu, [radioMenu, radioButton] {
        radioMenu->popupAt(radioButton);
    });
    connect(densityGroup, &QActionGroup::triggered, currentDensity, [currentDensity](QAction* action) {
        currentDensity->setText(tr("当前：%1").arg(action->text()));
    });
    radioLayout->addWidget(radioButton);
    radioLayout->addWidget(currentDensity);
    radioLayout->addStretch();
    addSection(tr("互斥选项"), radioLayout);

    auto* contextEditor = new NLineEdit(tr("右键或按 Shift+F10 打开菜单"), this);
    addSection(tr("输入框上下文菜单"), contextEditor);

    QHBoxLayout* submenuLayout = new QHBoxLayout();
    submenuLayout->setSpacing(16);

    NPushButton* submenuButton = new NPushButton("子菜单", this);
    submenuButton->setFixedSize(120, 40);

    NMenu* submenu = new NMenu(this);
    submenu->addItem("新建文件", NRegularIconType::DocumentAdd16Regular);
    
    NMenu* newSubmenu = submenu->addSubMenu("新建", NRegularIconType::Add16Regular);
    newSubmenu->addItem("文本文件");
    newSubmenu->addItem("文件夹");
    newSubmenu->addItem("项目");

    submenu->addItem("打开", NRegularIconType::FolderOpen16Regular);
    submenu->addSeparator();
    submenu->addItem("退出", NRegularIconType::DismissCircle16Regular);

    connect(submenuButton, &NPushButton::clicked, [submenu, submenuButton]() {
        submenu->popupAt(submenuButton);
    });

    submenuLayout->addWidget(submenuButton);
    submenuLayout->addStretch();

    addSection("带子菜单", submenuLayout);
}
