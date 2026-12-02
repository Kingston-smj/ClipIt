#include <QtTest>
#include <QProcess>
#include <QSignalSpy>
#include "platform/macos_bridge.h"

class MacBridgeTest : public QObject {
    Q_OBJECT
    QString helper() const {
        return QCoreApplication::applicationDirPath() + QStringLiteral("/macos_clipboard_helper");
    }
    int copy(const QString& mode) { return QProcess::execute(helper(), {mode}); }
private slots:
    void backgroundCaptureAndLifecycle() {
        platform::MacOSBridge bridge;
        QSignalSpy text(&bridge, &platform::DesktopBridge::textCaptured);
        QSignalSpy image(&bridge, &platform::DesktopBridge::pngCaptured);
        bridge.start();
        bridge.start();
        QVERIFY(bridge.isAvailable());
        QCOMPARE(copy("text"), 0);
        QTRY_COMPARE_WITH_TIMEOUT(text.size(), 1, 3000);
        QCOMPARE(text.at(0).at(0).toString(), QString::fromUtf8("ClipIt native test 🐧"));
        QTest::qWait(600);
        QCOMPARE(text.size(), 1);
        QCOMPARE(copy("image"), 0);
        QTRY_COMPARE_WITH_TIMEOUT(image.size(), 1, 3000);
        QVERIFY(image.at(0).at(0).toByteArray().startsWith("\x89PNG"));
        bridge.stop();
        QVERIFY(!bridge.isAvailable());
        QCOMPARE(copy("text"), 0);
        QTest::qWait(600);
        QCOMPARE(text.size(), 1);
        bridge.start();
        QTest::qWait(600); // Existing clipboard is not imported at startup.
        QCOMPARE(text.size(), 1);
        QCOMPARE(copy("text"), 0);
        QTRY_COMPARE_WITH_TIMEOUT(text.size(), 2, 3000);
    }
    void limitsAndOwnWrites() {
        platform::MacOSBridge bridge;
        QSignalSpy text(&bridge, &platform::DesktopBridge::textCaptured);
        QSignalSpy image(&bridge, &platform::DesktopBridge::pngCaptured);
        bridge.start();
        for (const QString& mode : {QStringLiteral("oversize"), QStringLiteral("concealed"), QStringLiteral("large-image")}) {
            QCOMPARE(copy(mode), 0);
            QTest::qWait(600);
            QCOMPARE(text.size(), 0);
            QCOMPARE(image.size(), 0);
        }
        QCOMPARE(copy("text"), 0);
        bridge.clipboardWritten(); // Same marker used after ClipIt restores clipboard data.
        QTest::qWait(600);
        QCOMPARE(text.size(), 0);
        QCOMPARE(copy("text"), 0);
        QTRY_COMPARE_WITH_TIMEOUT(text.size(), 1, 3000);
    }
};
QTEST_GUILESS_MAIN(MacBridgeTest)
#include "test_macos_bridge.moc"
