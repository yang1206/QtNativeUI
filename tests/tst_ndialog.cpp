#include <QApplication>
#include <QLabel>
#include <QLayout>
#include <QPointer>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>
#include <QWKWidgets/widgetwindowagent.h>

#include <QtNativeUI/NContentDialog.h>
#include <QtNativeUI/NDialog.h>
#include <QtNativeUI/NOverlay.h>
#include <QtNativeUI/NPushButton.h>
#include <QtNativeUI/NWindowBar.h>
#include <QtNativeUI/NWindowButton.h>

class TestNDialog : public QObject {
    Q_OBJECT

  private slots:
    void replaceContent();
    void restoreTitleBar();
    void replaceCustomContent();
    void closePaths_data();
    void closePaths();
    void overlayStaysWithOwnerOnQuickReopen();
    void buttonCallbackCanClose();
    void buttonCallbackCanReopen();
    void callbacksCanDeleteDialog();
    void modalResultSurvivesDeleteOnClose();
};

void TestNDialog::replaceContent() {
    NDialog dialog;
    auto* first = new QLabel("First");
    auto* second = new QLabel("Second");
    dialog.setContentWidget(first);
    dialog.show();
    dialog.setContentWidget(second);
    QVERIFY(first->isHidden());
    QTRY_VERIFY(second->isVisible());
    dialog.setContentWidget(nullptr);
    QVERIFY(second->isHidden());
    QCOMPARE(dialog.contentWidget(), nullptr);
    dialog.setContentWidget(first);
    dialog.setContentWidget(first);
    QTRY_VERIFY(first->isVisible());
    QCOMPARE(dialog.layout()->count(), 2);
    delete first;
    QCOMPARE(dialog.contentWidget(), nullptr);
    dialog.setContentWidget(second);
    QTRY_VERIFY(second->isVisible());
}

void TestNDialog::restoreTitleBar() {
    NDialog dialog;
    auto* original = dialog.windowBar();
    auto* first = new QLabel("First");
    auto* second = new QLabel("Second");
    dialog.setContentWidget(new QWidget);
    dialog.show();
    dialog.setTitleBar(first);
    dialog.setTitleBar(second);
    QVERIFY(first->isHidden());
    QVERIFY(!dialog.windowBarVisible());
    QCOMPARE(dialog.windowAgent()->titleBar(), second);
    dialog.setTitleBar(nullptr);
    QVERIFY(second->isHidden());
    QCOMPARE(dialog.titleBar(), original);
    QCOMPARE(dialog.windowAgent()->titleBar(), original);
    QCOMPARE(dialog.layout()->itemAt(0)->widget(), original);
    QVERIFY(dialog.windowBarVisible());
    dialog.setWindowBarVisible(false);
    dialog.setTitleBar(first);
    dialog.setTitleBar(nullptr);
    QVERIFY(!dialog.windowBarVisible());
    dialog.setWindowBarVisible(true);
    dialog.setTitleBar(second);
    delete second;
    QCOMPARE(dialog.titleBar(), original);
    QCOMPARE(dialog.windowAgent()->titleBar(), original);
    QVERIFY(dialog.windowBarVisible());
#ifndef Q_OS_MAC
    auto* close = original->systemButton(NWindowButton::Close);
    QVERIFY(close);
    QCOMPARE(dialog.windowAgent()->systemButton(QWK::WindowAgentBase::Close), close);
    QSignalSpy rejected(&dialog, &QDialog::rejected);
    close->click();
    QCOMPARE(rejected.count(), 1);
#endif
}

void TestNDialog::replaceCustomContent() {
    NContentDialog dialog;
    dialog.setTitle("Example");
    dialog.setContent("Text");
    auto* header = dialog.layout()->itemAt(0)->widget();
    auto* footer = dialog.layout()->itemAt(2)->widget();
    auto* first = new QLabel("First");
    auto* second = new QLabel("Second");
    dialog.setContentWidget(first);
    QCOMPARE(dialog.layout()->count(), 3);
    dialog.show();
    dialog.setContentWidget(second);
    dialog.setContentWidget(second);
    QVERIFY(first->isHidden());
    QTRY_VERIFY(second->isVisible());
    QCOMPARE(dialog.layout()->count(), 3);
    QCOMPARE(dialog.layout()->itemAt(0)->widget(), header);
    QCOMPARE(dialog.layout()->itemAt(1)->widget(), second);
    QCOMPARE(dialog.layout()->itemAt(2)->widget(), footer);
    dialog.layout()->activate();
    QVERIFY(header->isVisible());
    QVERIFY(header->geometry().bottom() < second->y());
    QVERIFY(second->geometry().bottom() < footer->y());
    QCOMPARE(footer->height(), 60);
    delete second;
    dialog.setContentWidget(first);
    QTRY_VERIFY(first->isVisible());
}

void TestNDialog::closePaths_data() {
    QTest::addColumn<QString>("method");
    for (const char* name : {"reject", "accept", "close", "done", "closeDialog", "hide"})
        QTest::newRow(name) << QString::fromLatin1(name);
}

void TestNDialog::closePaths() {
    QFETCH(QString, method);
    QWidget owner;
    owner.show();
    NContentDialog dialog(&owner);
    int closed = 0;
    connect(&dialog, &NContentDialog::dialogClosed, &dialog, [&] { ++closed; });
    dialog.show();
    auto* overlay = owner.findChild<NOverlay*>();
    QVERIFY(overlay && overlay->isVisible());
    if (method == "reject")
        dialog.reject();
    else if (method == "accept")
        dialog.accept();
    else if (method == "close")
        dialog.close();
    else if (method == "done")
        dialog.done(42);
    else if (method == "closeDialog")
        dialog.closeDialog();
    else
        dialog.hide();

    QVERIFY(!dialog.isVisible());
    const int expected = method == "hide" ? 0 : 1;
    QCOMPARE(closed, expected);
    QTRY_VERIFY(!overlay->isVisible());
    dialog.show();
    QVERIFY(overlay->isVisible());
    dialog.closeDialog();
    QCOMPARE(closed, expected + 1);
    QTRY_VERIFY(!overlay->isVisible());
}

void TestNDialog::overlayStaysWithOwnerOnQuickReopen() {
    QWidget owner;
    QWidget page(&owner);
    QWidget other;
    owner.show();
    other.show();
    QApplication::setActiveWindow(&other);
    NContentDialog dialog(&page);
    dialog.show();
    auto* overlay = owner.findChild<NOverlay*>(QString(), Qt::FindDirectChildrenOnly);
    QVERIFY(overlay && overlay->isVisible());
    QVERIFY(!other.findChild<NOverlay*>());
    dialog.reject();
    dialog.show();
    QTRY_VERIFY(!overlay->isAnimating());
    QVERIFY(overlay->isVisible());
    dialog.reject();
    QTRY_VERIFY(!overlay->isVisible());
}

static NPushButton* primaryButton(NContentDialog& dialog) {
    for (auto* button : dialog.findChildren<NPushButton*>()) {
        if (button->text() == dialog.getPrimaryButtonText())
            return button;
    }
    return nullptr;
}

void TestNDialog::buttonCallbackCanClose() {
    NContentDialog dialog;
    int closed = 0;
    connect(&dialog, &NContentDialog::primaryButtonClicked, &dialog, &QDialog::accept);
    connect(&dialog, &NContentDialog::dialogClosed, &dialog, [&] { ++closed; });
    dialog.show();
    auto* button = primaryButton(dialog);
    QVERIFY(button);
    button->click();
    QCOMPARE(closed, 1);
    QCOMPARE(dialog.result(), NContentDialog::ResultPrimary);
    QCOMPARE(dialog.QDialog::result(), int(QDialog::Accepted));
    dialog.show();
    QCOMPARE(dialog.result(), NContentDialog::ResultNone);
}

void TestNDialog::buttonCallbackCanReopen() {
    NContentDialog dialog;
    dialog.show();
    auto* button = primaryButton(dialog);
    QVERIFY(button);
    connect(&dialog, &NContentDialog::primaryButtonClicked, &dialog, [&] {
        dialog.reject();
        dialog.show();
    });
    button->click();
    QVERIFY(dialog.isVisible());
    QCOMPARE(dialog.result(), NContentDialog::ResultNone);
}

void TestNDialog::callbacksCanDeleteDialog() {
    QPointer<NContentDialog> dialog = new NContentDialog;
    connect(dialog, &NContentDialog::dialogClosed, this, [&] { delete dialog.data(); });
    dialog->show();
    dialog->closeDialog();
    QVERIFY(!dialog);

    dialog = new NContentDialog;
    connect(dialog, &NContentDialog::primaryButtonClicked, this, [&] { delete dialog.data(); });
    dialog->show();
    auto* button = primaryButton(*dialog);
    QVERIFY(button);
    button->click();
    QVERIFY(!dialog);
}

void TestNDialog::modalResultSurvivesDeleteOnClose() {
    QPointer<NContentDialog> dialog = new NContentDialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto* button = primaryButton(*dialog);
    QVERIFY(button);
    QTimer::singleShot(0, button, &QAbstractButton::click);
    QCOMPARE(dialog->showDialog(), NContentDialog::ResultPrimary);
    QVERIFY(!dialog);
}

QTEST_MAIN(TestNDialog)
#include "tst_ndialog.moc"
