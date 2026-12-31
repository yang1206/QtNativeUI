// SPDX-License-Identifier: GPL-3.0-only

#include <QApplication>
#include <QPixmapCache>
#include <QTest>
#include <QtNativeUI/NIcon.h>
#include <QtNativeUI/NTheme.h>

class tst_NIconSize : public QObject {
    Q_OBJECT

  private slots:
    void separateIconsShareOnlyPixels() {
        auto make = [] { return nIcon->fromRegular(NRegularIconType::Home24Regular, 19, 32, 32); };
        const auto first = make();
        const auto next = make();
        QVERIFY(first.cacheKey() != next.cacheKey());
        const auto original = first.pixmap(32);
        auto copy = next.pixmap(32);
        QVERIFY(!copy.isNull());
        QCOMPARE(copy.toImage(), original.toImage());
        copy.fill(Qt::red);
        QCOMPARE(make().pixmap(32).toImage(), original.toImage());
        QPixmapCache::clear();
        QCOMPARE(make().pixmap(32).toImage(), original.toImage());
    }

    void rotatesSmallIconsWithinThePixelBudget() {
        const auto make = [](int shade, int side) {
            return nIcon->fromRegular(NRegularIconType::Home24Regular, 19, side, side, QColor(shade, 80, 110))
                .pixmap(side);
        };
        QPixmapCache::clear();
        QList<QPixmap> originals;
        for (int i = 0; i < 16; ++i)
            originals.append(make(i, 32));
        for (int i = 0; i < originals.size(); ++i) {
            const auto next = make(i, 32);
            QVERIFY(!next.isNull());
            QCOMPARE(next.toImage(), originals.at(i).toImage());
            if (qApp->devicePixelRatio() == 1 && QPixmapCache::cacheLimit() >= 256)
                QCOMPARE(next.cacheKey(), originals.at(i).cacheKey());
        }

        // Nine full-size entries still exceed the original pixel budget.
        const auto first = make(0, 256);
        for (int i = 1; i < 9; ++i)
            make(i, 256);
        const auto refreshed = make(0, 256);
        QVERIFY(!refreshed.isNull());
        QCOMPARE(refreshed.toImage(), first.toImage());
        if (qApp->devicePixelRatio() == 1)
            QVERIFY(refreshed.cacheKey() != first.cacheKey());
    }

    void matchesUncachedPixels() {
        const auto font = qApp->font();
        const auto direction = qApp->layoutDirection();
        for (auto theme : {NThemeType::Light, NThemeType::Dark}) {
            nTheme->setThemeMode(theme);
            for (auto layout : {Qt::LeftToRight, Qt::RightToLeft}) {
                qApp->setLayoutDirection(layout);
                auto current = font;
                current.setItalic(layout == Qt::RightToLeft);
                qApp->setFont(current);
                for (int i = 0; i < 18; ++i) {
                    const auto color = i % 3 ? QColor(21, 75, 126, i * 14) : QColor();
                    const int size = 14 + i % 4;
                    const QSize box(29 + i % 2, 31);
                    const auto make = [&] {
                        return i % 2
                            ? nIcon->fromRegular(NRegularIconType::Home24Regular, size, box.width(), box.height(), color)
                            : nIcon->fromFilled(NFilledIconType::Home24Filled, size, box.width(), box.height(), color);
                    };
                    const auto image = make().pixmap(box).toImage();
                    QCOMPARE(make().pixmap(box).toImage(), image);
                    if (i % 9 == 8) {
                        QPixmapCache::clear();
                        QCOMPARE(make().pixmap(box).toImage(), image);
                    }
                }
            }
        }
        qApp->setLayoutDirection(direction);
        qApp->setFont(font);
    }
};

QTEST_MAIN(tst_NIconSize)
#include "tst_niconsize.moc"
