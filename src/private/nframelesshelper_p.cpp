#include "nframelesshelper_p.h"

#include <QAbstractButton>
#include <QApplication>
#include <QOperatingSystemVersion>
#include <QPalette>
#include <QPointer>
#include <QWidget>
#ifdef Q_OS_WIN
#include <QHash>
#include <QLibrary>
#include <QWKCore/qwkconfig.h>
#include <QtCore/qt_windows.h>
#include <dwmapi.h>
#endif

#include "QtNativeUI/NTheme.h"
#include <QWKWidgets/widgetwindowagent.h>

NFramelessHelper::NFramelessHelper(QWidget* host, QObject* parent)
    : QObject(parent)
    , m_host(host)
{
}

NFramelessHelper::~NFramelessHelper() = default;

#ifdef Q_OS_WIN
namespace {
// QWindowKit caches the first managed HWND's WNDPROC for all windows. OpenGL
// can subclass just one HWND, even across two shows of the same QDialog.
// Give QWindowKit a common entry point and keep each window's actual chain.
thread_local QHash<HWND, WNDPROC> previousWindowProcs;

LRESULT CALLBACK forwardToHostWindow(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    const auto previous = previousWindowProcs.value(window);
    if (!previous)
        return DefWindowProcW(window, message, wParam, lParam);

    // QWindowKit can detach before the last native messages are delivered.
    const LRESULT result = CallWindowProcW(previous, window, message, wParam, lParam);
    if (message == WM_NCDESTROY)
        previousWindowProcs.remove(window);
    return result;
}

void prepareWindowProc(QWidget* host) {
    const auto window = reinterpret_cast<HWND>(host->internalWinId());
    if (!window || QWINDOWKIT_CONFIG(FORCE_QT_WINDOW_CONTEXT)
        || QGuiApplication::platformName() != QStringLiteral("windows") || previousWindowProcs.contains(window))
        return;

    const auto previous = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(forwardToHostWindow)));
    if (!previous) {
        qErrnoWarning(int(GetLastError()), "QtNativeUI: failed to install window procedure");
        return;
    }
    previousWindowProcs.insert(window, previous);
}

bool setAccentBlur(HWND window, bool enabled) {
    struct AccentPolicy { int state; int flags; DWORD color; int animation; };
    struct CompositionData { int attribute; void* data; SIZE_T size; };
    using SetComposition = BOOL(WINAPI*)(HWND, CompositionData*);
    static const auto setComposition = reinterpret_cast<SetComposition>(
        QLibrary::resolve(QStringLiteral("user32"), "SetWindowCompositionAttribute"));
    if (!setComposition)
        return false;
    // WCA_ACCENT_POLICY; ACCENT_ENABLE_BLURBEHIND / ACCENT_DISABLED.
    AccentPolicy policy{enabled ? 3 : 0, 0, 0, 0};
    CompositionData data{19, &policy, sizeof(policy)};
    return setComposition(window, &data) != FALSE;
}
}

bool NFramelessHelper::applyWindowsBackdrop(quintptr windowId, WindowEffectType type,
                                           const QMargins& defaultMargins) {
    const auto window = reinterpret_cast<HWND>(windowId);
    if (!IsWindow(window))
        return false;
    const MARGINS restore{defaultMargins.left(), defaultMargins.right(),
                          defaultMargins.top(), defaultMargins.bottom()};
    constexpr DWORD systemBackdrop = 38; // DWMWA_SYSTEMBACKDROP_TYPE.
    constexpr DWORD legacyMica = 1029;
    if (type == None) {
        const BOOL disabled = FALSE;
        DwmSetWindowAttribute(window, legacyMica, &disabled, sizeof(disabled));
        const DWORD none = 1; // DWMSBT_NONE.
        DwmSetWindowAttribute(window, systemBackdrop, &none, sizeof(none));
        setAccentBlur(window, false);
        DWM_BLURBEHIND blur{};
        blur.dwFlags = DWM_BB_ENABLE;
        DwmEnableBlurBehindWindow(window, &blur);
        return SUCCEEDED(DwmExtendFrameIntoClientArea(window, &restore));
    }
    if (type == Blur) {
        if (FAILED(DwmExtendFrameIntoClientArea(window, &restore)))
            return false;
        if (QOperatingSystemVersion::current() >= QOperatingSystemVersion::Windows8)
            return setAccentBlur(window, true);
        DWM_BLURBEHIND blur{};
        blur.dwFlags = DWM_BB_ENABLE;
        blur.fEnable = TRUE;
        return SUCCEEDED(DwmEnableBlurBehindWindow(window, &blur));
    }
    if (type != Mica && type != MicaAlt && type != Acrylic)
        return false;
    const MARGINS extend{65536, 0, 0, 0};
    if (FAILED(DwmExtendFrameIntoClientArea(window, &extend)))
        return false;
    const DWORD backdrop = type == Mica ? 2 : type == MicaAlt ? 4 : 3;
    bool applied = SUCCEEDED(DwmSetWindowAttribute(window, systemBackdrop, &backdrop, sizeof(backdrop)));
    if (!applied && type == Mica) {
        const BOOL enabled = TRUE;
        applied = SUCCEEDED(DwmSetWindowAttribute(window, legacyMica, &enabled, sizeof(enabled)));
    }
    if (!applied)
        DwmExtendFrameIntoClientArea(window, &restore);
    return applied;
}
#endif

void NFramelessHelper::setup()
{
    if (!m_host || m_windowAgent)
        return;

    m_host->setAttribute(Qt::WA_DontCreateNativeAncestors);
    m_host->setAttribute(Qt::WA_TranslucentBackground);

    m_windowAgent = new QWK::WidgetWindowAgent(m_host);
#ifdef Q_OS_WIN
    // setup() immediately takes over any existing native window.
    prepareWindowProc(m_host);
#endif
    m_windowAgent->setup(m_host);
    // Qt invokes the last installed filter first, before QWindowKit handles WinIdChange.
    m_host->installEventFilter(this);

#ifdef Q_OS_MAC
    m_host->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
#endif

    setupThemeConnection();
    updateBackgroundColor();
}

bool NFramelessHelper::eventFilter(QObject* object, QEvent* event) {
#ifdef Q_OS_WIN
    if (object == m_host) {
        const auto refresh = [this] {
            if (m_windowEffect != None && m_host->effectiveWinId()
                && m_effectWindowId != quintptr(m_host->effectiveWinId()))
                setWindowEffect(m_windowEffect);
        };
        if (event->type() == QEvent::ShowToParent && m_windowEffect != None) {
            QPointer<QWidget> guard(m_host);
            // Showing can reset DWM state while retaining the same native handle.
            m_effectWindowId = 0;
            refresh();
            if (!guard)
                return true;
        } else if (event->type() == QEvent::WinIdChange) {
            prepareWindowProc(m_host);
            // Refresh after QWindowKit finishes initializing the new native handle.
            QMetaObject::invokeMethod(this, refresh, Qt::QueuedConnection);
        }
    }
#endif
    return QObject::eventFilter(object, event);
}

void NFramelessHelper::setupThemeConnection()
{
#ifdef Q_OS_WIN
    m_windowAgent->setWindowAttribute(QStringLiteral("dark-mode"), nTheme->isDarkMode());
#endif
    connect(nTheme, &NTheme::themeModeChanged, this, [this]() {
        QPointer<NFramelessHelper> guard(this);
#ifdef Q_OS_WIN
        m_windowAgent->setWindowAttribute(QStringLiteral("dark-mode"), nTheme->isDarkMode());
#elif defined(Q_OS_MAC)
        if (m_windowEffect == Blur
            && !m_windowAgent->setWindowAttribute(QStringLiteral("blur-effect"),
                nTheme->isDarkMode() ? QStringLiteral("dark") : QStringLiteral("light"))) {
            if (!guard)
                return;
            setWindowEffect(None);
        }
#endif
        if (!guard)
            return;
        if (m_windowEffect == None) {
            updateBackgroundColor();
            QPalette palette = m_host->palette();
            palette.setColor(QPalette::Window, m_backgroundColor);
            m_host->setPalette(palette);
            if (!guard)
                return;
            m_host->update();
        }
        QEvent event(QEvent::StyleChange);
        QApplication::sendEvent(m_host, &event);
    });
}
void NFramelessHelper::updateBackgroundColor()
{
    m_backgroundColor = nTheme->isDarkMode()
        ? nTheme->getColorForTheme(NFluentColorKey::SolidBackgroundFillColorBase, NThemeType::Dark)
        : nTheme->getColorForTheme(NFluentColorKey::SolidBackgroundFillColorBase, NThemeType::Light);
}

bool NFramelessHelper::isGlassEffectSupported()
{
#ifdef Q_OS_MAC
    const auto version = QOperatingSystemVersion::current();
    return version.type() == QOperatingSystemVersion::MacOS && version.majorVersion() >= 26;
#else
    return false;
#endif
}

bool NFramelessHelper::isGlassEffect(WindowEffectType type) const
{
    return type == GlassRegular || type == GlassClear;
}

NFramelessHelper::WindowEffectType NFramelessHelper::applyBackdropEffect(WindowEffectType type)
{
#if defined(Q_OS_WIN) || defined(Q_OS_MAC)
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        return None;
#else
    if (QGuiApplication::platformName() != QStringLiteral("cocoa"))
        return None;
#endif
    QPointer<NFramelessHelper> guard(this);
    auto* agent = m_windowAgent;
    const quint64 revision = m_effectRevision;
    const auto current = [guard, revision] { return guard && guard->m_effectRevision == revision; };
    // QWindowKit only caches attributes until a native window exists.
    if (type != None) {
        const auto id = m_host->winId();
        if (!current() || !id)
            return None;
    }
#ifdef Q_OS_WIN
    const quintptr windowId = m_host->effectiveWinId();
    const auto margins = agent->windowAttribute(QStringLiteral("extra-margins")).value<QMargins>();
    if (windowId)
        applyWindowsBackdrop(windowId, None, margins);
    m_effectWindowId = windowId;
    return resolveWindowEffect(type, [windowId, margins, current](WindowEffectType candidate) {
        return current() && applyWindowsBackdrop(windowId, candidate, margins);
    });
#else
    const qreal radius = m_glassCornerRadius;
    const QColor tint = m_glassTintColor;
    const QString appearance = nTheme->isDarkMode() ? QStringLiteral("dark") : QStringLiteral("light");
    agent->setWindowAttribute(QStringLiteral("blur-effect"), QStringLiteral("none"));
    if (!current())
        return None;
    agent->setWindowAttribute(QStringLiteral("glass-effect"), QStringLiteral("none"));
    return resolveWindowEffect(type, [agent, current, radius, tint, appearance](WindowEffectType candidate) {
        if (!current())
            return false;
        if (candidate == Blur)
            return agent->setWindowAttribute(QStringLiteral("blur-effect"), appearance);
        agent->setWindowAttribute(QStringLiteral("glass-corner-radius"), radius);
        if (!current())
            return false;
        agent->setWindowAttribute(QStringLiteral("glass-tint-color"),
                                 tint.isValid() ? QVariant::fromValue(tint) : QVariant(QStringLiteral("none")));
        if (!current())
            return false;
        return agent->setWindowAttribute(QStringLiteral("glass-effect"),
                                        candidate == GlassRegular ? QStringLiteral("regular") : QStringLiteral("clear"));
    });
#endif
#else
    Q_UNUSED(type)
    return None;
#endif
}

void NFramelessHelper::setWindowEffect(WindowEffectType type)
{
    if (m_windowEffect == type
#ifdef Q_OS_WIN
        && m_effectWindowId == quintptr(m_host->effectiveWinId())
#endif
    )
        return;
    QPointer<NFramelessHelper> guard(this);
    const quint64 revision = ++m_effectRevision;
    const WindowEffectType previous = m_windowEffect;
    const WindowEffectType applied = applyBackdropEffect(type);
    if (!guard || m_effectRevision != revision)
        return;
    m_windowEffect = applied;
    if (applied == None) {
        updateBackgroundColor();
        QPalette palette = m_host->palette();
        palette.setColor(QPalette::Window, m_backgroundColor);
        m_host->setPalette(palette);
    } else {
        m_host->setPalette(QPalette());
    }
    if (!guard || m_effectRevision != revision)
        return;
    m_host->update();
    if (applied != previous)
        emit windowEffectChanged(applied);
}
NFramelessHelper::WindowEffectType NFramelessHelper::windowEffect() const
{
    return m_windowEffect;
}

void NFramelessHelper::setGlassCornerRadius(qreal radius)
{
    if (qFuzzyCompare(m_glassCornerRadius, radius))
        return;

    m_glassCornerRadius = radius;
    if (isGlassEffect(m_windowEffect)) {
        m_windowAgent->setWindowAttribute(QStringLiteral("glass-corner-radius"), radius);
    }
}

qreal NFramelessHelper::glassCornerRadius() const
{
    return m_glassCornerRadius;
}

void NFramelessHelper::setGlassTintColor(const QColor& color)
{
    if (m_glassTintColor == color)
        return;

    m_glassTintColor = color;
    if (isGlassEffect(m_windowEffect)) {
        m_windowAgent->setWindowAttribute(QStringLiteral("glass-tint-color"),
                                          color.isValid() ? QVariant::fromValue(color)
                                                          : QVariant(QStringLiteral("none")));
    }
}

QColor NFramelessHelper::glassTintColor() const
{
    return m_glassTintColor;
}

int NFramelessHelper::borderThickness() const
{
    QVariant val = m_windowAgent->windowAttribute(QStringLiteral("border-thickness"));
    return val.isValid() ? val.toInt() : 0;
}

int NFramelessHelper::titleBarHeight() const
{
    QVariant val = m_windowAgent->windowAttribute(QStringLiteral("title-bar-height"));
    return val.isValid() ? val.toInt() : 32;
}

void NFramelessHelper::setTitleBar(QWidget* titleBar)
{
    if (m_windowAgent) {
        m_windowAgent->setTitleBar(titleBar);
    }
}

void NFramelessHelper::setHitTestVisible(QWidget* widget, bool visible)
{
    if (m_windowAgent) {
        m_windowAgent->setHitTestVisible(widget, visible);
    }
}

void NFramelessHelper::setSystemButton(SystemButtonType type, QAbstractButton* button)
{
    if (!m_windowAgent)
        return;

    QWK::WindowAgentBase::SystemButton qwkType;
    switch (type) {
        case WindowIcon:
            qwkType = QWK::WindowAgentBase::WindowIcon;
            break;
        case Minimize:
            qwkType = QWK::WindowAgentBase::Minimize;
            break;
        case Maximize:
            qwkType = QWK::WindowAgentBase::Maximize;
            break;
        case Close:
            qwkType = QWK::WindowAgentBase::Close;
            break;
        default:
            return;
    }

    m_windowAgent->setSystemButton(qwkType, button);
}

bool NFramelessHelper::setWindowAttribute(const QString& key, const QVariant& value)
{
    if (m_windowAgent) {
        return m_windowAgent->setWindowAttribute(key, value);
    }
    return false;
}

QVariant NFramelessHelper::windowAttribute(const QString& key) const
{
    if (m_windowAgent) {
        return m_windowAgent->windowAttribute(key);
    }
    return QVariant();
}

QWK::WidgetWindowAgent* NFramelessHelper::windowAgent() const
{
    return m_windowAgent;
}

QWidget* NFramelessHelper::hostWidget() const
{
    return m_host;
}

QColor NFramelessHelper::backgroundColor() const
{
    return m_backgroundColor;
}

#ifdef Q_OS_MAC
void NFramelessHelper::setSystemButtonAreaCallback(const std::function<QRect(const QSize&)>& callback)
{
    if (m_windowAgent) {
        m_windowAgent->setSystemButtonAreaCallback(callback);
    }
}

void NFramelessHelper::setNativeSystemButtonsVisible(bool visible)
{
    if (!m_windowAgent)
        return;

    if (!visible) {
        setWindowAttribute(QStringLiteral("no-system-buttons"), true);
        setSystemButtonAreaCallback([](const QSize& size) {
            constexpr int width = -75;
            return QRect(QPoint(size.width() - width, 0), QSize(width, size.height()));
        });
    } else {
        setWindowAttribute(QStringLiteral("no-system-buttons"), false);
        m_windowAgent->setSystemButtonAreaCallback(nullptr);
    }
}
#endif
