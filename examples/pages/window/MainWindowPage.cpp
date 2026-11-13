#include "MainWindowPage.h"
#include <QColor>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaEnum>
#include <QVBoxLayout>
#include <QtNativeUI/NCheckBox.h>
#include <QtNativeUI/NMainWindow.h>
#include <QtNativeUI/NPushButton.h>

namespace {
QLabel* effectDescription(NMainWindow* window, NMainWindow::WindowEffectType requested, QWidget* parent) {
    auto* label = new QLabel(parent);
    label->setWordWrap(true);
    const auto names = QMetaEnum::fromType<NMainWindow::WindowEffectType>();
    const auto update = [window, label, requested, names] {
        label->setText(QStringLiteral("请求效果：%1\n实际效果：%2")
                           .arg(QString::fromLatin1(names.valueToKey(requested)),
                                QString::fromLatin1(names.valueToKey(window->windowEffect()))));
    };
    QObject::connect(window, &NMainWindow::windowEffectChanged, label, [update] { update(); });
    update();
    return label;
}

class StateDemoWindow : public NMainWindow {
  public:
    bool preventClose = false;

  protected:
    void closeEvent(QCloseEvent* event) override {
        if (preventClose)
            event->ignore();
        else
            NMainWindow::closeEvent(event);
    }
};
}

MainWindowPage::MainWindowPage(QWidget* parent)
    : BasePage("MainWindow 主窗口",
               "基于 QWindowKit 的无边框主窗口，支持多种窗口效果和自定义标题栏。",
               parent) {

    QHBoxLayout* effectLayout = new QHBoxLayout();
    effectLayout->setSpacing(16);

    NPushButton* noneButton = new NPushButton("无效果窗口");
    noneButton->setFixedSize(140, 40);
    connect(noneButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("无效果主窗口");
        window->setWindowEffect(NMainWindow::None);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::None, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    NPushButton* blurButton = new NPushButton("Blur 效果窗口");
    blurButton->setFixedSize(140, 40);
    connect(blurButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("Blur 效果主窗口");
        window->setWindowEffect(NMainWindow::Blur);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::Blur, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    NPushButton* acrylicButton = new NPushButton("Acrylic 效果窗口");
    acrylicButton->setFixedSize(140, 40);
    connect(acrylicButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("Acrylic 效果主窗口");
        window->setWindowEffect(NMainWindow::Acrylic);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::Acrylic, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    NPushButton* micaButton = new NPushButton("Mica 效果窗口");
    micaButton->setFixedSize(140, 40);
    connect(micaButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("Mica 效果主窗口");
        window->setWindowEffect(NMainWindow::Mica);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::Mica, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    NPushButton* micaAltButton = new NPushButton("MicaAlt 效果窗口");
    micaAltButton->setFixedSize(140, 40);
    connect(micaAltButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("MicaAlt 效果主窗口");
        window->setWindowEffect(NMainWindow::MicaAlt);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::MicaAlt, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

#ifdef Q_OS_MAC
    NPushButton* glassRegularButton = new NPushButton("Glass Regular");
    glassRegularButton->setFixedSize(140, 40);
    connect(glassRegularButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("Glass Regular 主窗口");
        window->setWindowEffect(NMainWindow::GlassRegular);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::GlassRegular, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    NPushButton* glassRoundedButton = new NPushButton("Glass 圆角");
    glassRoundedButton->setFixedSize(140, 40);
    connect(glassRoundedButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("Glass 圆角主窗口");
        window->setWindowEffect(NMainWindow::GlassRegular);
        window->setGlassCornerRadius(24);
        window->setGlassTintColor(QColor(255, 255, 255, 46));
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = effectDescription(window, NMainWindow::GlassRegular, central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });
#endif

    effectLayout->addWidget(noneButton);
    effectLayout->addWidget(blurButton);
    effectLayout->addWidget(acrylicButton);
    effectLayout->addWidget(micaButton);
    effectLayout->addWidget(micaAltButton);
#ifdef Q_OS_MAC
    if (NMainWindow::isGlassEffectSupported()) {
        effectLayout->addWidget(glassRegularButton);
        effectLayout->addWidget(glassRoundedButton);
    }
#endif
    effectLayout->addStretch();

    addSection("窗口效果", effectLayout);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(16);

    NPushButton* themeButton = new NPushButton("主题按钮示例");
    themeButton->setFixedSize(140, 40);
    connect(themeButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("主题按钮示例");
        window->setWindowEffect(NMainWindow::Mica);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = new QLabel("点击标题栏的主题按钮可以切换明暗主题", central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    NPushButton* pinButton = new NPushButton("置顶按钮示例");
    pinButton->setFixedSize(140, 40);
    connect(pinButton, &NPushButton::clicked, this, []() {
        NMainWindow* window = new NMainWindow();
        window->setWindowTitle("置顶按钮示例");
        window->setWindowEffect(NMainWindow::Mica);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = new QLabel("点击标题栏的置顶按钮可以将窗口置顶", central);
        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    auto* replaceButtons = new NPushButton("替换系统按钮");
    replaceButtons->setFixedSize(140, 40);
    connect(replaceButtons, &NPushButton::clicked, this, [] {
        auto* window = new NMainWindow;
        window->setAttribute(Qt::WA_DeleteOnClose);
        window->setWindowTitle("替换系统按钮");
        window->resize(800, 500);

        auto* maximize = new NPushButton("最大化 / 还原");
        auto* close = new NPushButton("关闭");
        maximize->setFixedWidth(120);
        close->setFixedWidth(64);
        window->setSystemButton(NMainWindow::Maximize, maximize);
        window->setSystemButton(NMainWindow::Close, close);

        auto* central = new QWidget(window);
        auto* layout = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);
        auto* label = new QLabel("标题栏中的最大化和关闭按钮已替换为 NPushButton。", central);
        label->setWordWrap(true);
        layout->addWidget(label);
        auto* reset = new NPushButton("恢复默认标题栏", central);
        connect(reset, &NPushButton::clicked, window, [window] { window->setTitleBarWidget(nullptr); });
        layout->addWidget(reset);
        layout->addStretch();
        window->setCentralWidget(central);
        window->show();
    });

    buttonLayout->addWidget(themeButton);
    buttonLayout->addWidget(pinButton);
    buttonLayout->addWidget(replaceButtons);
    buttonLayout->addStretch();

    addSection("系统按钮", buttonLayout);

    auto* stateLayout = new QVBoxLayout;
    auto* openStateDemo = new NPushButton("窗口状态与关闭信号");
    auto* stateStatus = new QLabel("打开窗口后，可通过按钮、系统菜单或快捷键改变窗口状态。", this);
    stateStatus->setWordWrap(true);
    stateLayout->addWidget(openStateDemo);
    stateLayout->addWidget(stateStatus);
    connect(openStateDemo, &NPushButton::clicked, this, [stateStatus] {
        auto* window = new StateDemoWindow;
        window->setAttribute(Qt::WA_DeleteOnClose);
        window->setWindowTitle("窗口状态与关闭信号");
        window->resize(760, 460);
        auto* central = new QWidget(window);
        auto* layout = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);
        auto* preventClose = new NCheckBox("阻止关闭（选中后点击标题栏关闭按钮）", central);
        layout->addWidget(preventClose);
        auto* maximize = new NPushButton("最大化 / 还原", central);
        auto* minimize = new NPushButton("最小化", central);
        auto* pin = new NPushButton("切换置顶", central);
        layout->addWidget(maximize);
        layout->addWidget(minimize);
        layout->addWidget(pin);
        layout->addStretch();
        window->setCentralWidget(central);
        QObject::connect(preventClose, &NCheckBox::toggled, window,
                         [window](bool blocked) { window->preventClose = blocked; });
        QObject::connect(maximize, &NPushButton::clicked, window, [window] {
            window->isMaximized() ? window->showNormal() : window->showMaximized();
        });
        QObject::connect(minimize, &NPushButton::clicked, window, &QWidget::showMinimized);
        QObject::connect(pin, &NPushButton::clicked, window,
                         [window] { window->setAlwaysOnTop(!window->isAlwaysOnTop()); });
        const auto refresh = [window, stateStatus] {
            const QString state = window->isMinimized() ? QStringLiteral("最小化")
                                  : window->isFullScreen() ? QStringLiteral("全屏")
                                  : window->isMaximized() ? QStringLiteral("最大化") : QStringLiteral("普通");
            stateStatus->setText(QStringLiteral("窗口状态：%1；置顶：%2")
                                     .arg(state, window->isAlwaysOnTop() ? QStringLiteral("是") : QStringLiteral("否")));
        };
        QObject::connect(window, &NMainWindow::windowStateChanged, stateStatus, [refresh] { refresh(); });
        QObject::connect(window, &NMainWindow::alwaysOnTopChanged, stateStatus, [refresh] { refresh(); });
        QObject::connect(window, &NMainWindow::windowClosed, stateStatus,
                         [stateStatus] { stateStatus->setText(QStringLiteral("收到 windowClosed：关闭获准，窗口已隐藏。")); });
        window->show();
        refresh();
    });
    addSection("窗口状态", stateLayout);

    QHBoxLayout* customLayout = new QHBoxLayout();
    customLayout->setSpacing(16);

    NPushButton* customTitleBarButton = new NPushButton("自定义标题栏");
    customTitleBarButton->setFixedSize(140, 40);
    connect(customTitleBarButton, &NPushButton::clicked, this, []() {
        class CustomTitleBarWindow : public NMainWindow {
          public:
            CustomTitleBarWindow() : NMainWindow() {}

          protected:
            void showEvent(QShowEvent* event) override {
                NMainWindow::showEvent(event);
#ifdef Q_OS_MAC
                setNativeSystemButtonsVisible(false);
#endif
            }
        };

        CustomTitleBarWindow* window = new CustomTitleBarWindow();
        window->setWindowTitle("自定义标题栏");
        window->setWindowEffect(NMainWindow::Mica);
        window->resize(800, 600);
        window->setAttribute(Qt::WA_DeleteOnClose);

        QWidget*     titleBar       = new QWidget(window);
        QHBoxLayout* titleBarLayout = new QHBoxLayout(titleBar);
        titleBarLayout->setContentsMargins(10, 5, 5, 5);

        QLabel* titleLabel = new QLabel("自定义标题栏", titleBar);
        QFont   titleFont  = titleLabel->font();
        titleFont.setBold(true);
        titleLabel->setFont(titleFont);

        NPushButton* closeBtn = new NPushButton("×", titleBar);
        closeBtn->setFixedSize(30, 30);
        NPushButton* maximizeBtn = new NPushButton("最大化 / 还原", titleBar);

        titleBarLayout->addWidget(titleLabel);
        titleBarLayout->addStretch();
        titleBarLayout->addWidget(maximizeBtn);
        titleBarLayout->addWidget(closeBtn);

        titleBar->setFixedHeight(40);
        window->setTitleBarWidget(titleBar);
        window->setSystemButton(NMainWindow::Maximize, maximizeBtn);
        window->setSystemButton(NMainWindow::Close, closeBtn);

        QWidget*     central = new QWidget(window);
        QVBoxLayout* layout  = new QVBoxLayout(central);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel* label = new QLabel(
            "这个窗口使用了自定义标题栏，\n标题栏区域可以拖动窗口，\n关闭按钮可以正常点击。\n\n在macOS上，原生红绿灯已被隐藏。",
            central);
        label->setWordWrap(true);

        layout->addWidget(label);
        layout->addStretch();

        window->setCentralWidget(central);
        window->show();
    });

    customLayout->addWidget(customTitleBarButton);
    customLayout->addStretch();

    addSection("自定义标题栏", customLayout);
}
