#ifndef QTNATIVEUI_NMAINWINDOW_H
#define QTNATIVEUI_NMAINWINDOW_H

#include <QColor>
#include <QMainWindow>
#include <QVariant>
#include <functional>

#include "NWindowButton.h"
#include "stdafx.h"

class QAbstractButton;
namespace QWK {
class WidgetWindowAgent;
}

class NWindowBar;
class NMainWindowPrivate;

class QTNATIVEUI_EXPORT NMainWindow : public QMainWindow {
    Q_OBJECT
    Q_PROPERTY(WindowEffectType windowEffect READ windowEffect WRITE setWindowEffect NOTIFY windowEffectChanged)

  public:
    /**
     * @brief Window backdrop effect type enumeration
     * 
     * Defines the window backdrop effect types supported on different platforms. 
     * These effects are implemented through the QWindowKit library, which calls 
     * native window APIs on each platform.
     */
    enum WindowEffectType { 
        None = 0,    ///< No effect, uses standard window background
        Blur,        ///< Blur effect
        Acrylic,     ///< Acrylic material effect
        Mica,        ///< Mica material effect
        MicaAlt,     ///< Mica alternative material effect
        GlassRegular,///< macOS 26+ Liquid Glass regular effect
        GlassClear   ///< macOS 26+ Liquid Glass clear effect
    };
    Q_ENUM(WindowEffectType)

    /**
     * @brief System button type enumeration
     * 
     * Defines the system button types in the window title bar. These buttons 
     * integrate with the system window manager through QWindowKit, providing 
     * native window operation behavior.
     */
    enum SystemButtonType { 
        WindowIcon,  ///< Window icon button (Windows only, for system menu)
        Theme,       ///< Theme toggle button (custom functionality)
        Pin,         ///< Window pin/stay-on-top button (custom functionality)
        Minimize,    ///< Minimize button
        Maximize,    ///< Maximize/restore button
        Close        ///< Close button
    };
    Q_ENUM(SystemButtonType)

    explicit NMainWindow(QWidget* parent = nullptr);
    ~NMainWindow() override;

    /**
     * @brief Set window backdrop effect type
     * 
     * Sets the window backdrop effect through the QWindowKit library. Different platforms 
     * have varying implementations and support:
     * 
     * **Windows Platform:**
     * - None: Standard window background, no effects
     * - Blur: DWM blur effect, calls DwmEnableBlurBehindWindow API
     * - Acrylic: Windows 10+ acrylic material, calls SetWindowCompositionAttribute API
     * - Mica: Windows 11+ mica material, calls DwmSetWindowAttribute(DWMWA_SYSTEMBACKDROP_TYPE, DWMSBT_MAINWINDOW)
     * - MicaAlt: Windows 11+ mica alternative material, calls DwmSetWindowAttribute(DWMWA_SYSTEMBACKDROP_TYPE, DWMSBT_TABBEDWINDOW)
     * 
     * **macOS Platform:**
     * - None: Standard window background
     * - Blur: NSVisualEffectView blur effect, supports automatic light/dark mode switching
     * - GlassRegular: macOS 26+ Liquid Glass regular effect
     * - GlassClear: macOS 26+ Liquid Glass clear effect
     * - Acrylic/Mica/MicaAlt: Not supported, fall back to None
     * 
     * On macOS versions below 26, GlassRegular and GlassClear automatically fall back to Blur.
     * 
     * **Linux Platform:**
     * - All effect types fall back to None due to lack of unified window effect APIs in X11/Wayland
     * 
     * @param type The backdrop effect type to set
     * @note After setting effects, the window background becomes transparent to allow effects to show through. 
     *       If the platform doesn't support the specified effect, it will automatically fall back to a supported type
     * @see windowEffect(), WindowEffectType
     */
    void setWindowEffect(WindowEffectType type);

    /**
     * @brief Get current window effect type
     * @return Currently set window effect type
     * @see setWindowEffect()
     */
    WindowEffectType windowEffect() const;

    /**
     * @brief Set Liquid Glass corner radius (macOS 26+)
     * @param radius Corner radius in pixels
     * @note Only takes effect when windowEffect is GlassRegular or GlassClear
     */
    void  setGlassCornerRadius(qreal radius);
    qreal glassCornerRadius() const;

    /**
     * @brief Set Liquid Glass tint color (macOS 26+)
     * @param color Tint color, pass invalid QColor to clear tint
     * @note Only takes effect when windowEffect is GlassRegular or GlassClear
     */
    void   setGlassTintColor(const QColor& color);
    QColor glassTintColor() const;

    static bool isGlassEffectSupported();

    /**
     * @brief Get window border thickness
     * 
     * Returns the current window's border thickness in pixels. This value is obtained 
     * from the system by QWindowKit and is used to correctly calculate the window's 
     * draggable area and layout.
     * 
     * @return Border thickness in pixels, returns 0 if unable to obtain
     */
    int borderThickness() const;

    /**
     * @brief Get title bar height
     * 
     * Returns the recommended height of the current window's title bar in pixels. 
     * This value is obtained from the system by QWindowKit to ensure the title bar 
     * height conforms to platform specifications.
     * 
     * @return Title bar height in pixels, defaults to 32 pixels
     */
    int titleBarHeight() const;

#ifdef Q_OS_MAC
    /**
     * @brief Set macOS system button area callback
     * 
     * Sets a callback function to customize the position of macOS native system buttons
     * (traffic light buttons). The callback receives the window size and should return
     * the rectangle area where system buttons should be placed.
     * 
     * To hide the traffic light buttons, move them off-screen:
     * @code
     * // In showEvent or after window is shown
     * mainWindow->setSystemButtonAreaCallback([](const QSize& size) {
     *     constexpr int width = -75;
     *     return QRect(QPoint(size.width() - width, 0), QSize(width, size.height()));
     * });
     * @endcode
     * 
     * To move buttons to right side:
     * @code
     * mainWindow->setSystemButtonAreaCallback([](const QSize& size) {
     *     constexpr int width = 75;
     *     return QRect(QPoint(size.width() - width, 0), QSize(width, size.height()));
     * });
     * @endcode
     * 
     * @param callback Function that returns system button area, pass nullptr to reset to default (top-left)
     * @note Must be called after the window is shown for the callback to work properly
     */
    void setSystemButtonAreaCallback(const std::function<QRect(const QSize&)>& callback);

    /**
     * @brief Set native system buttons visibility (macOS only)
     * 
     * Controls the visibility of macOS traffic light buttons. When set to false,
     * this method calls both setWindowAttribute("no-system-buttons", true) and
     * setSystemButtonAreaCallback to move buttons off-screen.
     * 
     * @param visible Whether system buttons should be visible
     * @note This method only works on macOS and must be called after the window is shown
     * @note For custom positioning, use setSystemButtonAreaCallback() directly
     */
    void setNativeSystemButtonsVisible(bool visible);
#endif

    /**
     * @brief Set window attribute
     * 
     * Directly sets QWindowKit window attributes. This is a low-level API that allows 
     * access to all window attributes provided by QWindowKit, including platform-specific 
     * functionality.
     * 
     * Common attributes include:
     * - "dark-mode": Set window dark mode state (Windows)
     * - "blur-effect": Set blur effect type (macOS)
     * - "glass-effect": Set Liquid Glass effect type (macOS 26+)
     * - "glass-corner-radius": Set Liquid Glass corner radius (macOS 26+)
     * - "glass-tint-color": Set Liquid Glass tint color (macOS 26+)
     * - "no-system-buttons": Set macOS system buttons visibility
     * - "border-thickness": Window border thickness
     * 
     * @param key Attribute name
     * @param value Attribute value
     * @return true if set successfully, false if attribute is not supported or setting failed
     * @see windowAttribute(), QWK::WidgetWindowAgent::setWindowAttribute()
     */
    bool setWindowAttribute(const QString& key, const QVariant& value);

    /**
     * @brief Get window attribute
     * @param key Attribute name
     * @return Attribute value, returns invalid QVariant if attribute doesn't exist
     * @see setWindowAttribute()
     */
    QVariant windowAttribute(const QString& key) const;

    /**
     * @brief Get window title bar component
     * 
     * Returns the title bar component currently used by the window. NMainWindow 
     * automatically creates a default NWindowBar that includes window icon, title, 
     * theme button, pin button, and standard minimize/maximize/close buttons.
     * 
     * @return Current NWindowBar, or nullptr when using another title bar widget
     * @see setTitleBarWidget(), NWindowBar
     */
    NWindowBar* windowBar() const;

    /**
     * @brief Set custom system button implementation
     * 
     * Replaces the specified type of system button with a custom button component. 
     * This allows complete customization of button appearance and behavior while 
     * maintaining integration with QWindowKit to ensure correct window operation functionality.
     * 
     * For WindowIcon, Minimize, Maximize, Close types, buttons are registered with
     * QWindowKit as system buttons, gaining native window operation behavior 
     * (such as Windows 11 Snap Layout support).
     * 
     * For Theme, Pin types, buttons are set as clickable areas but don't interfere 
     * with window dragging.
     * 
     * With NWindowBar, replaces the owned button in its layout and deletes the old
     * button. With another title bar, the caller adds the button to that title
     * bar's layout; this method registers and connects it without taking ownership.
     * Minimize, Maximize, Close, Pin and Theme receive their window operations.
     *
     * @param type System button role
     * @param button Replacement button, or nullptr to remove the role
     * @note Buttons cannot be shared between windows or assigned multiple roles.
     * @see SystemButtonType, systemButton()
     */
    void setSystemButton(SystemButtonType type, QAbstractButton* button);

    /**
     * @brief Get system button component of specified type
     * 
     * Returns the actual button currently registered for the role, including
     * caller-supplied buttons in a custom title bar.
     * 
     * @param type Button type
     * @return Button component pointer, returns nullptr if button doesn't exist
     * @see setSystemButton(), NWindowButton
     */
    QAbstractButton* systemButton(SystemButtonType type) const;
    /**
     * @brief Set widget hit test visibility
     * 
     * Controls whether the specified widget participates in window hit testing. 
     * Widgets set to visible can receive mouse events, while widgets set to invisible 
     * are ignored by hit testing and mouse events are passed to the window for dragging.
     * 
     * This functionality is implemented through QWindowKit to ensure custom widgets 
     * integrate correctly with frameless window dragging behavior.
     * 
     * @param widget Widget to configure
     * @param visible true for widget to receive mouse events, false to ignore in hit testing
     * @see QWK::WidgetWindowAgent::setHitTestVisible()
     */
    void setHitTestVisible(QWidget* widget, bool visible = true);

    /**
     * @brief Set title bar widget
     * 
     * Sets a custom widget as the window's title bar. This widget is registered with 
     * QWindowKit as the title bar area and set as the window's menu widget to properly 
     * integrate with QMainWindow's layout.
     * 
     * The window takes ownership of the widget and deletes the previous title bar.
     * Passing the current widget is a no-op. Passing nullptr creates a default
     * NWindowBar. Hide titleBarWidget() to hide the title bar.
     * An NWindowBar's buttons, menu and added widgets are registered automatically.
     * Other title bars use setSystemButton() and setHitTestVisible().
     *
     * @param widget Title bar widget, or nullptr to restore the default
     * @note A title bar already installed in another window cannot be shared.
     * @see titleBarWidget(), windowBar()
     */
    void setTitleBarWidget(QWidget* widget);

    /**
     * @brief Get current title bar widget
     * @return Current title bar widget, equivalent to menuWidget()
     * @see setTitleBarWidget()
     */
    QWidget* titleBarWidget() const;

    /**
     * @brief Get QWindowKit window agent object
     * 
     * Returns the underlying QWindowKit window agent object, providing direct access 
     * to all QWindowKit functionality. This is an advanced API for scenarios that 
     * require direct manipulation of QWindowKit features.
     * 
     * @return QWindowKit window agent object pointer
     * @see QWK::WidgetWindowAgent
     */
    QWK::WidgetWindowAgent* windowAgent() const;

    /**
     * @brief Set menu bar for the window
     * 
     * Sets a menu bar for the window, which will be embedded into the title bar 
     * between the title and system buttons. This is a convenience method that 
     * automatically handles the menu bar integration with QWindowKit.
     * 
     * The menu bar will be automatically configured for hit testing, allowing 
     * proper mouse interaction while maintaining window dragging functionality 
     * in empty areas of the title bar.
     * 
     * @param menuBar Menu bar to set, if nullptr the current menu bar is removed
     * @see menuBar(), QMenuBar
     */
    void setMenuBar(QMenuBar* menuBar);

    /**
     * @brief Get current menu bar
     * 
     * Returns the menu bar currently embedded in the title bar.
     * 
     * @return Current menu bar, returns nullptr if no menu bar is set
     * @see setMenuBar()
     */
    QMenuBar* menuBar() const;

  Q_SIGNALS:
    /**
     * @brief Window effect type changed signal
     * @param type New window effect type
     * @see setWindowEffect()
     */
    void windowEffectChanged(WindowEffectType type);

    /**
     * @brief Theme toggle signal
     * 
     * Emitted when the user clicks the theme button to switch themes. 
     * The signal parameter indicates the theme state after switching.
     * 
     * @param isDark true indicates switch to dark theme, false indicates switch to light theme
     * @see systemButton(), NTheme
     */
    void themeToggled(bool isDark);

    /**
     * @brief Window pin state toggle signal
     * 
     * Emitted when the user clicks the pin button to change the window's stay-on-top state.
     * 
     * @param pinned true indicates window is pinned, false indicates pin is cancelled
     * @see Qt::WindowStaysOnTopHint
     */
    void pinButtonToggled(bool pinned);

    /**
     * @brief Window maximize state toggle signal
     * 
     * Emitted when the user clicks the maximize button to change the window's maximize state.
     * 
     * @param maximized true indicates window is maximized, false indicates window is restored
     * @see showMaximized(), showNormal()
     */
    void maximizeButtonToggled(bool maximized);

    /**
     * @brief Window close signal
     * 
     * Emitted when the user clicks the close button to close the window. 
     * This signal is emitted after the close() call.
     * 
     * @see close()
     */
    void windowClosed();

  protected:
    void paintEvent(QPaintEvent* event) override;

  private:
    using QMainWindow::setMenuWidget;

    NMainWindowPrivate* d_ptr;
    Q_DECLARE_PRIVATE(NMainWindow)
};

#endif // QTNATIVEUI_NMAINWINDOW_H
