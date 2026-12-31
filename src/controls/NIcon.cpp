#include <QPixmapCache>
#include <QPointer>
#include <QThread>
#include <array>

#include "QtNativeUI/NIcon.h"
#include <QFontDatabase>
#include <QPainter>
#include <QPixmapCache>
#include <QPointer>
#include <QThread>
#include <QtGui/qguiapplication.h>
#include <array>
#include <typeinfo>

#include "QtNativeUI/NTheme.h"

namespace {

// Keep only lookup keys here. Qt owns the pixels and can evict them at any
// time. Regular and filled glyphs can share a code. Keep a small number
// of displaced keys without taking a slot from an unrelated glyph.
struct IconPixmaps : QObject {
    struct Entry {
        QPixmapCache::Key   key;
        QSize               size;
        QColor              color;
        uint32_t            code{};
        bool                regular{};
        Qt::LayoutDirection direction{};
    };

    static constexpr size_t primaryCount = 128;
    static constexpr size_t spareCount   = 8;
    static bool isSmall(const QSize& size) { return size.width() <= 64 && size.height() <= 64; }
    std::array<Entry, primaryCount + spareCount> entries;
    QFont                  font = QGuiApplication::font();

    IconPixmaps() : QObject(qGuiApp) {
        connect(qGuiApp, &QGuiApplication::fontDatabaseChanged, this, [this] { entries = {}; });
    }

    static Entry& lookup(uint32_t code, bool regular, const QSize& size, const QColor& color, QPixmap& pixmap) {
        static QPointer<IconPixmaps> cache;
        if (!cache)
            cache = new IconPixmaps;
        // QFont inherits unresolved properties from the application.
        const auto current = QGuiApplication::font();
        if (cache->font != current) {
            cache->font = current;
            cache->entries = {};
        }
        const auto hash = code ^ qHash(size) ^ qHash(color.rgba());
        auto& primary = cache->entries[hash % primaryCount];
        const auto find = [&](Entry& slot) {
            return slot.code == code && slot.regular == regular && slot.size == size && slot.color == color
                   && slot.direction == QGuiApplication::layoutDirection() && QPixmapCache::find(slot.key, &pixmap);
        };
        if (find(primary))
            return primary;

        // Only retain small displaced pixmaps (at most 128 KiB at 32 bpp).
        if (isSmall(size)) {
            auto& spare = cache->entries[primaryCount + hash % spareCount];
            if (find(spare))
                return spare;
            if (primary.key.isValid() && isSmall(primary.size))
                std::swap(primary, spare);
        }
        return primary;
    }
};

} // namespace

NFluentIconEngine::NFluentIconEngine(bool isRegular, uint32_t iconCode, int size, const QColor& customColor)
    : isRegular(isRegular), iconCode(iconCode), iconSize(size), customColor(customColor) {}

NFluentIconEngine::~NFluentIconEngine() = default;

QColor NFluentIconEngine::getEffectiveColor(QIcon::Mode mode) const {
    if (customColor.isValid()) {
        if (mode == QIcon::Disabled) {
            QColor disabledColor = customColor;
            disabledColor.setAlpha(128);
            return disabledColor;
        }
        return customColor;
    }

    QColor themeColor = NThemeColor(NFluentColorKey::TextFillColorPrimary, nTheme->themeMode());

    if (mode == QIcon::Disabled) {
        themeColor.setAlpha(128);
    }

    return themeColor;
}

void NFluentIconEngine::paint(QPainter* painter, const QRect& rect, QIcon::Mode mode, QIcon::State state) {
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    QColor iconColor = getEffectiveColor(mode);
    painter->setPen(iconColor);

    QString fontFamily;
    if (isRegular) {
        fontFamily = nIcon->getRegularFontFamily();
    } else {
        fontFamily = nIcon->getFilledFontFamily();
    }

    QFont iconFont(fontFamily);

    int effectiveSize = qMin(rect.width(), rect.height());
    if (effectiveSize > 0) {
        iconFont.setPixelSize(effectiveSize * 0.9);
    } else {
        iconFont.setPixelSize(iconSize);
    }

    painter->setFont(iconFont);

    QString iconText = nIcon->getIconText(iconCode);
    painter->drawText(rect, Qt::AlignCenter, iconText);

    painter->restore();
}

QIconEngine* NFluentIconEngine::clone() const {
    return new NFluentIconEngine(isRegular, iconCode, iconSize, customColor);
}

QSize NFluentIconEngine::actualSize(const QSize& size, QIcon::Mode mode, QIcon::State state) {
    if (size.isValid() && !size.isNull()) {
        return size;
    }
    return QSize(iconSize, iconSize);
}

QPixmap NFluentIconEngine::pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) {
    QSize effectiveSize = actualSize(size, mode, state);

    // Subclasses may override paint(). Cache only small rasterizations of
    // this exact engine on the GUI thread. The size is in physical pixels.
    IconPixmaps::Entry* entry = nullptr;
    QColor color;
    if (qGuiApp && QThread::currentThread() == qGuiApp->thread() && typeid(*this) == typeid(NFluentIconEngine)
        && !effectiveSize.isEmpty() && effectiveSize.width() <= 256 && effectiveSize.height() <= 256) {
        color = getEffectiveColor(mode);
        if (color.spec() == QColor::Rgb) {
            QPixmap cached;
            entry = &IconPixmaps::lookup(iconCode, isRegular, effectiveSize, color, cached);
            if (!cached.isNull())
                return cached;
        }
    }

    QPixmap pix(effectiveSize);
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    paint(&painter, QRect(QPoint(0, 0), effectiveSize), mode, state);
    painter.end();
    if (entry && !pix.isNull()) {
        if (entry->key.isValid())
            QPixmapCache::remove(entry->key);
        *entry = {QPixmapCache::insert(pix), effectiveSize, color, iconCode, isRegular,
                  QGuiApplication::layoutDirection()};
    }

    return pix;
}

Q_SINGLETON_CREATE_CPP(NIcon)

NIcon::NIcon() { initFontConfigs(); }

NIcon::~NIcon() = default;

void NIcon::initFontConfigs() {
    fontConfigs["Regular"] = FontConfig("FluentSystemIcons-Regular", 24);
    fontConfigs["Filled"]  = FontConfig("FluentSystemIcons-Filled", 24);

    QStringList fontFiles = {":/fonts/fonts/FluentSystemIcons-Regular.ttf",
                             ":/fonts/fonts/FluentSystemIcons-Filled.ttf"};

    for (const QString& fontFile : fontFiles) {
        int fontId = QFontDatabase::addApplicationFont(fontFile);
        if (fontId < 0) {
            qWarning() << "Failed to load font file:" << fontFile;
        } else {
            QString family = QFontDatabase::applicationFontFamilies(fontId).at(0);
            if (fontFile.contains("Regular")) {
                fontConfigs["Regular"].fontFamily = family;
            } else {
                fontConfigs["Filled"].fontFamily = family;
            }
        }
    }
}

QColor NIcon::getThemeBasedColor() const {
    bool isDark = nTheme->isDarkMode();
    if (isDark) {
        return NThemeColor(NFluentColorKey::TextFillColorPrimary, NThemeType::ThemeMode::Dark);
    } else {
        return NThemeColor(NFluentColorKey::TextFillColorPrimary, NThemeType::ThemeMode::Light);
    }
}

QString NIcon::getIconText(uint32_t unicode) {
    QString iconText;
    if (unicode <= 0xFFFF) {
        iconText = QChar(unicode);
    } else {
        char32_t ucs4Char = unicode;
        iconText          = QString::fromUcs4(&ucs4Char, 1).toUpper();
    }
    return iconText;
}

QIcon NIcon::createThemeAwareIcon(bool isRegular, uint32_t unicode, int size, const QColor& customColor) {
    return QIcon(new NFluentIconEngine(isRegular, unicode, size, customColor));
}

namespace {

// Only retain lookup keys. Qt can evict the rendered pixels at any time.
struct SizedIconPixmaps : QObject {
    struct Entry {
        QPixmapCache::Key   key;
        QString             family;
        uint32_t            code{};
        int                 fontSize{};
        QSize               pixels;
        qreal               dpr{};
        QColor              color;
        Qt::LayoutDirection direction{};
    };

    // Let small glyphs share the old budget of eight 256 x 256 pixmaps.
    // Limit the key scan even when all glyphs are tiny.
    static constexpr int pixelBudget = 8 * 256 * 256;
    std::array<Entry, 32> entries;
    size_t                first{};
    size_t                count{};
    int                   usedPixels{};
    QFont                 font = QGuiApplication::font();

    SizedIconPixmaps() : QObject(qGuiApp) {
        connect(qGuiApp, &QGuiApplication::fontDatabaseChanged, this, [this] { clear(); });
    }

    Entry& reserve(const QSize& pixels) {
        const int area = pixels.width() * pixels.height();
        while (count == entries.size() || usedPixels + area > pixelBudget) {
            auto& oldest = entries[first];
            if (oldest.key.isValid())
                QPixmapCache::remove(oldest.key);
            usedPixels -= oldest.pixels.width() * oldest.pixels.height();
            oldest = {};
            first = (first + 1) % entries.size();
            --count;
        }
        usedPixels += area;
        return entries[(first + count++) % entries.size()];
    }

    void clear() {
        for (const auto& entry : entries) {
            if (entry.key.isValid())
                QPixmapCache::remove(entry.key);
        }
        entries = {};
        first = count = 0;
        usedPixels = 0;
    }

    static SizedIconPixmaps* instance() {
        static QPointer<SizedIconPixmaps> cache;
        if (!cache)
            cache = new SizedIconPixmaps;
        const auto current = QGuiApplication::font();
        if (cache->font != current) {
            cache->font = current;
            cache->clear();
        }
        return cache;
    }
};

} // namespace

QIcon NIcon::createIcon(const QString& fontFamily,
                        uint32_t       unicode,
                        int            size,
                        const QColor&  color,
                        int            width,
                        int            height) {
    bool isRegular = fontFamily == fontConfigs["Regular"].fontFamily;

    if (!color.isValid() && width == 0 && height == 0) {
        return createThemeAwareIcon(isRegular, unicode, size);
    }

    qreal dpr          = qApp->devicePixelRatio();
    int   actualWidth  = (width > 0 ? width : size) * dpr;
    int   actualHeight = (height > 0 ? height : size) * dpr;
    const QSize pixels(actualWidth, actualHeight);
    const QColor iconColor = color.isValid() ? color : getThemeBasedColor();
    SizedIconPixmaps* cache = nullptr;
    if (QThread::currentThread() == qGuiApp->thread() && !QCoreApplication::closingDown() && size > 0
        && !pixels.isEmpty() && actualWidth <= 256 && actualHeight <= 256 && iconColor.spec() == QColor::Rgb) {
        cache = SizedIconPixmaps::instance();
        for (const auto& entry : cache->entries) {
            if (entry.code == unicode && entry.fontSize == size && entry.pixels == pixels && entry.dpr == dpr
                && entry.color == iconColor && entry.family == fontFamily
                && entry.direction == QGuiApplication::layoutDirection()) {
                QPixmap cached;
                if (QPixmapCache::find(entry.key, &cached))
                    return QIcon(cached);
            }
        }
    }

    QFont iconFont(fontFamily);
    QPixmap pix(actualWidth, actualHeight);
    pix.setDevicePixelRatio(dpr);
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

    painter.setPen(iconColor);
    iconFont.setPixelSize(size);
    painter.setFont(iconFont);

    QString iconText = getIconText(unicode);
    painter.drawText(0, 0, actualWidth / dpr, actualHeight / dpr, Qt::AlignCenter, iconText);

    if (cache && !pix.isNull()) {
        painter.end();
        auto& entry = cache->reserve(pixels);
        entry = {QPixmapCache::insert(pix), fontFamily, unicode, size, pixels, dpr, iconColor,
                 QGuiApplication::layoutDirection()};
    }
    return QIcon(pix);
}

QIcon NIcon::fromRegular(NRegularIconType::Icon icon) {
    return createThemeAwareIcon(true, static_cast<unsigned int>(icon), fontConfigs["Regular"].defaultSize);
}

QIcon NIcon::fromRegular(NRegularIconType::Icon icon, const QColor& color) {
    return createThemeAwareIcon(true, static_cast<unsigned int>(icon), fontConfigs["Regular"].defaultSize, color);
}

QIcon NIcon::fromRegular(NRegularIconType::Icon icon, int size) {
    return createThemeAwareIcon(true, static_cast<unsigned int>(icon), size);
}

QIcon NIcon::fromRegular(NRegularIconType::Icon icon, int size, const QColor& color) {
    return createThemeAwareIcon(true, static_cast<unsigned int>(icon), size, color);
}

QIcon NIcon::fromRegular(NRegularIconType::Icon icon, int size, int width, int height) {
    return createIcon(
        fontConfigs["Regular"].fontFamily, static_cast<unsigned int>(icon), size, Qt::black, width, height);
}

QIcon NIcon::fromRegular(NRegularIconType::Icon icon, int size, int width, int height, const QColor& color) {
    return createIcon(fontConfigs["Regular"].fontFamily, static_cast<unsigned int>(icon), size, color, width, height);
}

QIcon NIcon::fromFilled(NFilledIconType::Icon icon) {
    return createThemeAwareIcon(false, static_cast<unsigned int>(icon), fontConfigs["Filled"].defaultSize);
}

QIcon NIcon::fromFilled(NFilledIconType::Icon icon, const QColor& color) {
    return createThemeAwareIcon(false, static_cast<unsigned int>(icon), fontConfigs["Filled"].defaultSize, color);
}

QIcon NIcon::fromFilled(NFilledIconType::Icon icon, int size) {
    return createThemeAwareIcon(false, static_cast<unsigned int>(icon), size);
}

QIcon NIcon::fromFilled(NFilledIconType::Icon icon, int size, const QColor& color) {
    return createThemeAwareIcon(false, static_cast<unsigned int>(icon), size, color);
}

QIcon NIcon::fromFilled(NFilledIconType::Icon icon, int size, int width, int height) {
    return createIcon(
        fontConfigs["Filled"].fontFamily, static_cast<unsigned int>(icon), size, Qt::black, width, height);
}

QIcon NIcon::fromFilled(NFilledIconType::Icon icon, int size, int width, int height, const QColor& color) {
    return createIcon(fontConfigs["Filled"].fontFamily, static_cast<unsigned int>(icon), size, color, width, height);
}
