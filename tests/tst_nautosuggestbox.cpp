#include <QLineEdit>
#include <QListView>
#include <QPointer>
#include <QSignalBlocker>
#include <QSignalSpy>
#include <QTest>
#include <QtNativeUI/NAutoSuggestBox.h>

class TestNAutoSuggestBox : public QObject {
    Q_OBJECT

  private slots:
    void reverseRemovalPreservesFirstMatch_data() {
        QTest::addColumn<bool>("detached");
        QTest::newRow("owned") << false;
        QTest::newRow("detached") << true;
    }

    void reverseRemovalPreservesFirstMatch() {
        QFETCH(bool, detached);
        NAutoSuggestBox box;
        QStringList keys;
        for (int i = 0; i < 6; ++i)
            keys << box.addSuggestion(QString::number(i));
        const auto item = [&](int index) -> QObject* {
            for (auto* child : box.findChildren<QObject*>())
                if (child->property("pKey").toString() == keys.at(index))
                    return child;
            return nullptr;
        };
        QPointer<QObject> first = item(0);
        QPointer<QObject> third = item(2);
        QVERIFY(first && third);
        box.removeSuggestion(keys.at(5));
        box.removeSuggestion(keys.at(4));
        box.removeSuggestion(keys.at(3));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!item(5) && !item(4) && !item(3));

        // The previous slot now holds the requested key, but a blocked
        // property write made an earlier item the first match.
        {
            auto* owner = first->parent();
            if (detached)
                first->setParent(nullptr);
            const QSignalBlocker block(first.data());
            QVERIFY(first->setProperty("pKey", keys.at(2)));
            if (detached)
                first->setParent(owner);
        }
        box.removeSuggestion(keys.at(2));
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!first && third);
    }

    void reverseRemovalDuringReset() {
        QWidget host;
        NAutoSuggestBox box(&host);
        host.show();
        host.activateWindow();
        box.setFocus();
        auto* edit = box.findChild<QLineEdit*>();
        auto* list = host.findChild<QListView*>();
        QVERIFY(edit && list);
        QTRY_VERIFY(edit->hasFocus());
        box.setText("item");
        QStringList keys;
        for (int i = 0; i < 7; ++i)
            keys << box.addSuggestion(QStringLiteral("item %1").arg(i));
        auto* model = list->model();
        QSignalSpy resets(model, &QAbstractItemModel::modelReset);
        connect(model, &QAbstractItemModel::modelReset, &box, [&] {
            box.removeSuggestion(keys.at(4));
        }, Qt::SingleShotConnection);
        box.removeSuggestion(keys.at(5));
        QCOMPARE(resets.size(), 2);
        QCOMPARE(model->rowCount(), 5);
        box.removeSuggestion(0);
        box.removeSuggestion(0);
        box.removeSuggestion(keys.at(3)); // old removal slot is beyond the new end
        box.removeSuggestion("missing");
        QCOMPARE(model->rowCount(), 2);
        QTest::keyClick(edit, Qt::Key_Up);
        QCOMPARE(box.text(), QStringLiteral("item 6"));
        QTest::keyClick(edit, Qt::Key_Up);
        QCOMPARE(box.text(), QStringLiteral("item 2"));
    }

    void appendDuringQuery() {
        QWidget host;
        NAutoSuggestBox box(&host);
        host.resize(400, 320);
        box.resize(300, 36);
        host.show();
        host.activateWindow();
        box.setFocus();
        auto* edit = box.findChild<QLineEdit*>();
        auto* list = host.findChild<QListView*>();
        QVERIFY(edit && list);
        QTRY_VERIFY(edit->hasFocus());
        box.setText("Account 3");
        QSignalSpy resets(list->model(), &QAbstractItemModel::modelReset);
        QSignalSpy clicked(&box, &NAutoSuggestBox::suggestionClicked);
        for (int i = 0; i < 1000; ++i)
            box.addSuggestion(QStringLiteral("Account %1").arg(i), {{"id", i}});
        QCOMPARE(resets.size(), 1000);
        QCOMPARE(list->model()->rowCount(), 111);
        QTest::keyClick(edit, Qt::Key_Up);
        QCOMPARE(box.text(), QStringLiteral("Account 399"));

        // Keyboard preview changes the query without emitting a filter request.
        box.addSuggestion("Account 3999", {{"id", 3999}});
        QCOMPARE(list->model()->rowCount(), 2);
        QTest::keyClick(edit, Qt::Key_Up);
        QTest::keyClick(edit, Qt::Key_Return);
        QCOMPARE(clicked.size(), 1);
        QCOMPARE(clicked.first().at(1).toMap().value("id").toInt(), 3999);
        QTRY_VERIFY(!list->isVisible());
        QCOMPARE(list->model()->rowCount(), 0);

        // Reopen the same query after the close animation cleared the results.
        box.addSuggestion("unrelated");
        QCOMPARE(list->model()->rowCount(), 1);
        QVERIFY(list->isVisible());
        QTest::keyClick(edit, Qt::Key_Escape);
        box.addSuggestion("Account 39990");
        QTest::qWait(350);
        QVERIFY(list->isVisible());
        QCOMPARE(list->model()->rowCount(), 2);
    }

    void replaceResultsDuringReset() {
        QWidget host;
        NAutoSuggestBox box(&host);
        host.show();
        host.activateWindow();
        box.setFocus();
        auto* edit = box.findChild<QLineEdit*>();
        auto* list = host.findChild<QListView*>();
        QVERIFY(edit && list);
        QTRY_VERIFY(edit->hasFocus());
        auto* model = list->model();
        box.setText("cat");
        QString replacement;
        connect(model, &QAbstractItemModel::modelReset, &box, [&] {
            box.clearSuggestions();
            replacement = box.addSuggestion(NFilledIconType::Home24Filled, "cat replacement");
        }, Qt::SingleShotConnection);
        const auto original = box.addSuggestion("cat original");
        QVERIFY(!original.isEmpty() && !replacement.isEmpty() && original != replacement);
        QCOMPARE(model->rowCount(), 1);

        // New results arriving from the final close reset must survive that animation.
        connect(model, &QAbstractItemModel::modelReset, &box, [&] {
            box.addSuggestion(NRegularIconType::Home24Regular, "cat extra");
        }, Qt::SingleShotConnection);
        QTest::keyClick(edit, Qt::Key_Escape);
        QTRY_COMPARE(model->rowCount(), 2);
        QVERIFY(list->isVisible());
        box.removeSuggestion(replacement);
        QCOMPARE(model->rowCount(), 1);
        QTest::keyClick(edit, Qt::Key_Down);
        QCOMPARE(box.text(), QStringLiteral("cat extra"));
    }

    void filterAndSourceChanges() {
        QWidget host;
        NAutoSuggestBox box(&host);
        host.show();
        host.activateWindow();
        box.setFocus();
        auto* edit = box.findChild<QLineEdit*>();
        auto* list = host.findChild<QListView*>();
        QVERIFY(edit && list);
        QTRY_VERIFY(edit->hasFocus());
        auto* model = list->model();
        box.setText("cat");
        box.addSuggestion("CAT");
        const auto key = box.addSuggestion(NRegularIconType::Home24Regular, "catalog");
        box.addSuggestion(NFilledIconType::Home24Filled, "wildcat");
        QCOMPARE(model->rowCount(), 3);
        box.setFilterMode(NAutoSuggestBox::StartsWith);
        box.addSuggestion("dog");
        QCOMPARE(model->rowCount(), 2);
        box.setCaseSensitivity(Qt::CaseSensitive);
        box.addSuggestion("DOG");
        QCOMPARE(model->rowCount(), 1);
        box.removeSuggestion(key);
        QCOMPARE(model->rowCount(), 0);
        box.setFilterMode(NAutoSuggestBox::EndsWith);
        box.addSuggestion("cat");
        QCOMPARE(model->rowCount(), 2);
        box.setFilterMode(NAutoSuggestBox::Equals);
        box.addSuggestion("bobcat");
        QCOMPARE(model->rowCount(), 1);
        box.removeSuggestion(4);
        QCOMPARE(model->rowCount(), 0);
        box.clearSuggestions();
        box.addSuggestion("cat");
        QCOMPARE(model->rowCount(), 1);
        box.clear();
        box.addSuggestion("cat");
        QCOMPARE(model->rowCount(), 0);
        box.setText("cat");
        QCOMPARE(model->rowCount(), 2);
    }
};

QTEST_MAIN(TestNAutoSuggestBox)
#include "tst_nautosuggestbox.moc"
