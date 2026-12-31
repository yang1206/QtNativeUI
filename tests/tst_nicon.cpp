// SPDX-License-Identifier: GPL-3.0-only

#include <QApplication>
#include <QPixmapCache>
#include <QTest>

#include <QtNativeUI/NIcon.h>
#include <QtNativeUI/NTheme.h>

class tst_NIcon : public QObject {
    Q_OBJECT

  private slots:
    void alternatingGlyphsShareCache() {
        const auto regular = nIcon->fromRegular(NRegularIconType::Add24Regular);
        const auto filled  = nIcon->fromFilled(NFilledIconType::Add24Filled);
        QPixmapCache::clear();
        const auto first  = regular.pixmap(24);
        const auto second = filled.pixmap(24);
        QVERIFY(!first.isNull());
        QVERIFY(!second.isNull());
        const auto again = regular.pixmap(24);
        const auto other = filled.pixmap(24);
        QCOMPARE(again.toImage(), first.toImage());
        QCOMPARE(other.toImage(), second.toImage());
        if (first.devicePixelRatio() == 1 && QPixmapCache::cacheLimit() >= 64) {
            QCOMPARE(again.cacheKey(), first.cacheKey());
            QCOMPARE(other.cacheKey(), second.cacheKey());
        }
        QPixmapCache::clear();
        QCOMPARE(filled.pixmap(24).toImage(), second.toImage());
        QCOMPARE(regular.pixmap(24).toImage(), first.toImage());
    }

    void reusesPixmapUntilEvicted() {
        const auto icon = nIcon->fromRegular(NRegularIconType::Home24Regular, QColor(Qt::red));
        const auto first = icon.pixmap(24);
        QVERIFY(!first.isNull());
        auto next = icon.pixmap(24);
        if (first.devicePixelRatio() == 1 && QPixmapCache::cacheLimit() >= 16)
            QCOMPARE(next.cacheKey(), first.cacheKey());
        next.fill(Qt::green);
        QCOMPARE(icon.pixmap(24).toImage(), first.toImage());
        QPixmapCache::clear();
        QCOMPARE(icon.pixmap(24).toImage(), first.toImage());
    }

    void refreshesColorsAndFontsAtSameSize() {
        const auto icon = nIcon->fromRegular(NRegularIconType::Home24Regular);
        const auto originalFont = qApp->font();
        for (auto theme : {NThemeType::Light, NThemeType::Dark}) {
            nTheme->setThemeMode(theme);
            for (bool italic : {false, true}) {
                auto font = originalFont;
                font.setItalic(italic);
                qApp->setFont(font);
                const auto image = icon.pixmap(24).toImage();
                QPixmapCache::clear();
                QCOMPARE(icon.pixmap(24).toImage(), image);
            }
        }
        qApp->setFont(originalFont);
    }

    void matchesFreshRasterization() {
        auto icon = nIcon->fromRegular(NRegularIconType::Home24Regular);
        auto custom = nIcon->fromRegular(NRegularIconType::Home24Regular, QColor(13, 101, 208, 173));
        auto filled = nIcon->fromFilled(NFilledIconType::Home24Filled);
        const auto originalFont = qApp->font();
        for (auto theme : {NThemeType::Light, NThemeType::Dark}) {
            nTheme->setThemeMode(theme);
            for (bool italic : {false, true}) {
                auto font = originalFont;
                font.setItalic(italic);
                qApp->setFont(font);
                for (const auto& current : {icon, custom, filled}) {
                    for (auto mode : {QIcon::Normal, QIcon::Disabled, QIcon::Active}) {
                        for (QSize size : {QSize(24, 24), QSize(46, 29), QSize(48, 48)}) {
                            const auto image = current.pixmap(size, mode).toImage();
                            QCOMPARE(current.pixmap(size, mode).toImage(), image);
                            QPixmapCache::clear();
                            QCOMPARE(current.pixmap(size, mode).toImage(), image);
                        }
                    }
                }
            }
        }
        qApp->setFont(originalFont);
    }
};

QTEST_MAIN(tst_NIcon)
#include "tst_nicon.moc"
