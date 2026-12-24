#include <QApplication>
#include <QMainWindow>
#include <QOpenGLContext>
#include <QOpenGLWidget>
#include <QSignalSpy>
#include <QTest>
#include <QtCore/qt_windows.h>

#include <QtNativeUI/NConfig.h>
#include <QtNativeUI/NDialog.h>

class TestNDialogOpenGL : public QObject {
    Q_OBJECT

  private slots:
    void reopenWithOpenGL();
};

void TestNDialogOpenGL::reopenWithOpenGL() {
    if (QGuiApplication::platformName() != QStringLiteral("windows"))
        QSKIP("Requires the Windows platform plugin.");
    if (!QOpenGLContext::globalShareContext() || !QOpenGLContext::globalShareContext()->isValid())
        QSKIP("OpenGL is unavailable.");

    // Keep the first QWindowKit-managed HWND on the OpenGL path.
    QMainWindow owner;
    owner.show();
    NDialog dialog(&owner);
    auto* gl = new QOpenGLWidget(&dialog);
    dialog.setContentWidget(gl);
    dialog.resize(800, 600);
    QSignalSpy swaps(gl, &QOpenGLWidget::frameSwapped);

    dialog.show();
    QVERIFY(QTest::qWaitForWindowExposed(&dialog));
    QTRY_VERIFY(!swaps.isEmpty());
    dialog.reject();
    QVERIFY(!dialog.isVisible());

    swaps.clear();
    dialog.show();
    const auto hwnd = reinterpret_cast<HWND>(dialog.internalWinId());
    QVERIFY(IsWindow(hwnd));
    // Check synchronously before pumping events. A stuck WM_PAINT can starve Qt timers.
    QVERIFY(InvalidateRect(hwnd, nullptr, FALSE));
    QVERIFY(UpdateWindow(hwnd));
    QVERIFY(!GetUpdateRect(hwnd, nullptr, FALSE));
    QTRY_VERIFY(!swaps.isEmpty());

    // A non-GL dialog must also work while the OpenGL dialog is still open.
    NDialog plain(&owner);
    plain.show();
    QVERIFY(QTest::qWaitForWindowExposed(&plain));
    plain.reject();
    QVERIFY(PostMessageW(hwnd, WM_CLOSE, 0, 0));
    QTRY_VERIFY(!dialog.isVisible());
}

int main(int argc, char** argv) {
    QApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings);
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);
    NConfig::prepareQtEnvironment();
    QApplication app(argc, argv);
    nConfig->initialize();
    TestNDialogOpenGL test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_ndialog_opengl.moc"
