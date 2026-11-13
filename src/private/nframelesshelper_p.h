/**
 * @brief Frameless window helper for QWindowKit integration
 *
 * This is a private implementation class that encapsulates QWindowKit operations
 * for frameless windows. It can be used by NMainWindow, NDialog, or any QWidget
 * that needs frameless window functionality.
 */

#ifndef QTNATIVEUI_NFRAMELESSHELPER_P_H
#define QTNATIVEUI_NFRAMELESSHELPER_P_H

#include <QColor>
#include <QMargins>
#include <QObject>
#include <QVariant>

class QWidget;
class QAbstractButton;

namespace QWK {
class WidgetWindowAgent;
}

class NFramelessHelper : public QObject {
    Q_OBJECT

  public:
    enum WindowEffectType { None = 0, Blur, Acrylic, Mica, MicaAlt, GlassRegular, GlassClear };

    enum SystemButtonType { WindowIcon, Minimize, Maximize, Close };

    explicit NFramelessHelper(QWidget* host, QObject* parent = nullptr);
    ~NFramelessHelper() override;

    void setup();

    void         setWindowEffect(WindowEffectType type);
    WindowEffectType windowEffect() const;

#ifdef Q_OS_WIN
    static bool applyWindowsBackdrop(quintptr windowId, WindowEffectType type, const QMargins& defaultMargins);
#endif

    template <typename TryApply>
    static WindowEffectType resolveWindowEffect(WindowEffectType requested, TryApply&& tryApply) {
#ifdef Q_OS_WIN
        if (requested < Blur || requested > MicaAlt)
            return None;
#elif defined(Q_OS_MAC)
        if (requested != Blur && requested != GlassRegular && requested != GlassClear)
            return None;
#else
        Q_UNUSED(requested)
        Q_UNUSED(tryApply)
        return None;
#endif
        while (requested != None) {
            if (tryApply(requested))
                return requested;
#ifdef Q_OS_WIN
            if (requested == MicaAlt)
                requested = Mica;
            else if (requested == Mica || requested == Acrylic)
                requested = Blur;
            else
                requested = None;
#else
            requested = requested == Blur ? None : Blur;
#endif
        }
        return None;
    }

    void  setGlassCornerRadius(qreal radius);
    qreal glassCornerRadius() const;
    void  setGlassTintColor(const QColor& color);
    QColor glassTintColor() const;

    int borderThickness() const;
    int titleBarHeight() const;

    void setTitleBar(QWidget* titleBar);
    void setHitTestVisible(QWidget* widget, bool visible);
    void setSystemButton(SystemButtonType type, QAbstractButton* button);

    bool     setWindowAttribute(const QString& key, const QVariant& value);
    QVariant windowAttribute(const QString& key) const;

    QWK::WidgetWindowAgent* windowAgent() const;
    QWidget*                hostWidget() const;
    QColor                  backgroundColor() const;

#ifdef Q_OS_MAC
    void setSystemButtonAreaCallback(const std::function<QRect(const QSize&)>& callback);
    void setNativeSystemButtonsVisible(bool visible);
#endif

    static constexpr bool useNativeSystemButtons() {
#ifdef Q_OS_MAC
        return true;
#else
        return false;
#endif
    }

    static constexpr bool supportsMica() {
#ifdef Q_OS_WIN
        return true;
#else
        return false;
#endif
    }

    static constexpr bool supportsAcrylic() {
#ifdef Q_OS_WIN
        return true;
#else
        return false;
#endif
    }

    static bool isGlassEffectSupported();

  Q_SIGNALS:
    void windowEffectChanged(WindowEffectType type);

  protected:
    bool eventFilter(QObject* object, QEvent* event) override;

  private:
    void setupThemeConnection();
    WindowEffectType applyBackdropEffect(WindowEffectType type);
    void updateBackgroundColor();
    bool isGlassEffect(WindowEffectType type) const;

    QWidget*                m_host         = nullptr;
    QWK::WidgetWindowAgent* m_windowAgent  = nullptr;
    WindowEffectType        m_windowEffect = None;
    quint64                 m_effectRevision = 0;
    quintptr                m_effectWindowId = 0;
    QColor                  m_backgroundColor;
    qreal                   m_glassCornerRadius = 0;
    QColor                  m_glassTintColor;
};

#endif // QTNATIVEUI_NFRAMELESSHELPER_P_H
