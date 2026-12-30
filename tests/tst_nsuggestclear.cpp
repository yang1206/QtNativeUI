#include <QLineEdit>
#include <QListView>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>

#include "QtNativeUI/NAutoSuggestBox.h"

class TestNSuggestClear : public QObject {
    Q_OBJECT

    static QObject* item(NAutoSuggestBox& box, const QString& key) {
        for (auto* object : box.findChildren<QObject*>()) {
            if (object->inherits("NAutoSuggestion") && object->property("pKey").toString() == key)
                return object;
        }
        return nullptr;
    }

  private slots:
    void preservesDeletionOrderAndDeferredRemovals() {
        QList<int> order;
        NAutoSuggestBox box;
        const QStringList keys{box.addSuggestion("first"), box.addSuggestion(NRegularIconType::Search16Regular, "second"),
                               box.addSuggestion(NFilledIconType::None, "third"), box.addSuggestion("fourth")};
        QList<QPointer<QObject>> objects;
        for (int i = 0; i < keys.size(); ++i) {
            auto* object = item(box, keys.at(i));
            QVERIFY(object);
            objects.append(object);
            connect(object, &QObject::destroyed, this, [&, i] { order.append(i); });
        }
        box.removeSuggestion(0);
        box.removeSuggestion(keys.at(2));
        box.clearSuggestions();
        QCOMPARE(order, QList<int>({1, 3}));
        QVERIFY(objects.at(0) && objects.at(2));
        QCOMPARE(item(box, keys.at(0)), objects.at(0).data());
        QCOMPARE(item(box, keys.at(2)), objects.at(2).data());
        QPointer<QObject> next = item(box, box.addSuggestion("again"));
        QVERIFY(next);
        box.clearSuggestions();
        QVERIFY(!next);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!objects.at(0) && !objects.at(2));
        QCOMPARE(order, QList<int>({1, 3, 0, 2}));
    }

    void nestedClearDoesNotMoveOuterEntries() {
        NAutoSuggestBox box;
        auto add = [&](const QString& text) { return item(box, box.addSuggestion(text)); };
        auto* first = add("first");
        QPointer<QObject> pending = add("pending");
        QPointer<QObject> last = add("last");
        QVERIFY(first && pending && last);
        auto* owner = last->parent();
        box.removeSuggestion(1);
        QPointer<QObject> replacement;
        connect(first, &QObject::destroyed, &box, [&] {
            QPointer<QObject> nested = add("nested");
            QVERIFY(nested);
            box.clearSuggestions();
            QVERIFY(!nested && last);
            QCOMPARE(last->parent(), owner);
            replacement = add("replacement");
        });
        box.clearSuggestions();
        QVERIFY(!last && pending && replacement);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!pending && replacement);
        box.clearSuggestions();
        QVERIFY(!replacement);
    }

    void destroyedHandlerCanDeleteBox() {
        QPointer<NAutoSuggestBox> box = new NAutoSuggestBox;
        auto* first = item(*box, box->addSuggestion("first"));
        QPointer<QObject> last = item(*box, box->addSuggestion("last"));
        QVERIFY(first && last);
        connect(first, &QObject::destroyed, this, [&] { delete box.data(); });
        box->clearSuggestions();
        QVERIFY(!box && !last);
    }

    void resetAndRefillDuringFiltering() {
        QWidget window;
        NAutoSuggestBox box(&window);
        box.addSuggestion("Account");
        box.addSuggestion("other");
        auto* view = window.findChild<QListView*>();
        auto* edit = box.findChild<QLineEdit*>();
        QVERIFY(view);
        QVERIFY(edit);
        window.show();
        window.activateWindow();
        box.setFocus();
        QTRY_VERIFY(edit->hasFocus());
        box.setText("Acc");
        auto* model = view->model();
        QTRY_COMPARE(model->rowCount(), 1);
        QSignalSpy resets(model, &QAbstractItemModel::modelReset);
        QSignalSpy clicks(&box, &NAutoSuggestBox::suggestionClicked);
        QString replacement;
        connect(model, &QAbstractItemModel::modelReset, &box, [&] {
            if (resets.count() == 1)
                replacement = box.addSuggestion("Account 2");
        });
        box.clearSuggestions();
        QCOMPARE(resets.count(), 2);
        QCOMPARE(model->rowCount(), 1);
        QVERIFY(item(box, replacement));
        QCOMPARE(box.text(), QStringLiteral("Acc"));
        box.clearSuggestions();
        box.clearSuggestions();
        QCOMPARE(resets.count(), 4);
        QCOMPARE(model->rowCount(), 0);
        QCOMPARE(clicks.count(), 0);
    }
};

QTEST_MAIN(TestNSuggestClear)
#include "tst_nsuggestclear.moc"
