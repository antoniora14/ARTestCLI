#include "SdkAssociation.h"
#include "SdkLocation.h"
#include "Authoring.h"
#include "RegistrationStore.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QProcess>
#include <QTest>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QThread>
#include <iostream>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
using namespace ARTestDev;
namespace R = ARTestDev::Registration;
class SdkAssociationTests : public QObject {
    Q_OBJECT
    QString root_, sdk_; int count_ = 0;
    QString project() {
        CreateRequest r{"association" + QString::number(++count_), "cpp", "driver-command", root_, inspectStagingExecutable(sdk_ + "/ARTestDev.exe")};
        auto c = finishCreation(beginCreation(r));
        if (!c.success) qFatal("%s", qPrintable(c.diagnostics.join('\n')));
        const auto props = c.destination + "/ARTestSDK.local.props";
        R::write(props, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\r\n<Project><!-- preserve -->\r\n<PropertyGroup><Custom> untouched &amp; safe </Custom><ARTestSDKRoot>../SDK A with spaces/native-sdk</ARTestSDKRoot></PropertyGroup>\r\n</Project>\r\n");
        return c.destination + '/' + c.projectFile;
    }
private slots:
    void initTestCase() {
        sdk_ = QDir::fromNativeSeparators(qEnvironmentVariable("ARTESTDEV_TEST_STAGING"));
        QVERIFY2(inspectStagingExecutable(sdk_ + "/ARTestDev.exe").valid, "Verified staging required");
        QTemporaryDir dir(qEnvironmentVariable("ARTESTDEV_ASSOCIATION_EVIDENCE", QDir::tempPath()) + "/SDK association spaces-XXXXXX");
        QVERIFY(dir.isValid()); dir.setAutoRemove(false); root_ = dir.path(); qInfo().noquote() << "Evidence:" << root_;
    }
    void preserveAndNoop() {
        const auto file = project(), root = QFileInfo(file).absolutePath(), props = root + "/ARTestSDK.local.props";
        const auto original = R::inventory(root); auto before = R::read(props);
        const auto preview = inspectSdkAssociation(file, sdk_ + "/ARTestDev.exe"); QVERIFY2(preview.valid, qPrintable(preview.diagnostic)); QVERIFY(!preview.same);
        QVERIFY(preview.diagnostic.contains("Project SDK:")); QVERIFY(preview.diagnostic.contains("ARTestDev SDK:"));
        QVERIFY_THROWS_EXCEPTION(std::exception, requireProjectSdk(file, sdk_ + "/native-sdk"));
        const auto result = changeProjectSdk(preview, sdk_ + "/ARTestDev.exe"); QVERIFY2(result.startsWith("Project SDK changed"), qPrintable(result));
        auto expected = before; expected.replace("../SDK A with spaces/native-sdk", (sdk_ + "/native-sdk").toUtf8()); QCOMPARE(R::read(props), expected);
        const auto after = R::inventory(root);
        for (auto it = original.begin(); it != original.end(); ++it) if (it.key() != "ARTestSDK.local.props") QCOMPARE(after.value(it.key()), it.value());
        const auto same = inspectSdkAssociation(file, sdk_ + "/ARTestDev.exe"); QVERIFY(same.valid && same.same);
        QVERIFY(changeProjectSdk(same, sdk_ + "/ARTestDev.exe").contains("no files changed")); QCOMPARE(R::inventory(root), after);
        requireProjectSdk(file, sdk_ + "/native-sdk");
    }
    void ambiguous_data() {
        QTest::addColumn<QByteArray>("xml");
        QTest::newRow("duplicate") << QByteArray("<Project><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot><ARTestSDKRoot>B</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("case-alias") << QByteArray("<Project><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot><artestsdkroot>B</artestsdkroot></PropertyGroup></Project>");
        QTest::newRow("namespace") << QByteArray("<Project xmlns=\"urn:other\"><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("encoding-mismatch") << QByteArray("<?xml version=\"1.0\" encoding=\"utf-16\"?><Project><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("unsupported-encoding") << QByteArray("<?xml version=\"1.0\" encoding=\"iso-8859-1\"?><Project><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("condition") << QByteArray("<Project><PropertyGroup Condition=\"x\"><ARTestSDKRoot>A</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("expression") << QByteArray("<Project><PropertyGroup><ARTestSDKRoot>$(Other)</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("import") << QByteArray("<Project><Import Project=\"other.props\"/><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot></PropertyGroup></Project>");
        QTest::newRow("malformed") << QByteArray("<Project><PropertyGroup><ARTestSDKRoot>A</ARTestSDKRoot>");
    }
    void ambiguous() {
        QFETCH(QByteArray, xml); const auto file = project(), props = QFileInfo(file).absolutePath() + "/ARTestSDK.local.props";
        R::write(props, xml); const auto p = inspectSdkAssociation(file, sdk_ + "/ARTestDev.exe"); QVERIFY(!p.valid);
        changeProjectSdk(p, sdk_ + "/ARTestDev.exe"); QCOMPARE(R::read(props), xml);
    }
    void projectLayout_data() {
        QTest::addColumn<QByteArray>("from"); QTest::addColumn<QByteArray>("to");
        QTest::newRow("old-sdk-props") << QByteArray("$([System.IO.Path]::Combine('$(ARTestSDKRoot)', 'build\\native\\ARTestSDK.props'))") << QByteArray("C:\\SDK A with spaces\\build\\native\\ARTestSDK.props");
        QTest::newRow("props-condition") << QByteArray("<ARTestSDKPropsPath>") << QByteArray("<ARTestSDKPropsPath Condition=\"false\">");
        QTest::newRow("props-casing") << QByteArray("ARTestSDKPropsPath>") << QByteArray("artestsdkpropspath>");
        QTest::newRow("native-disabled") << QByteArray("Condition=\"'$(ARTestDevInner)'!='true'\"") << QByteArray("Condition=\"false\"");
        QTest::newRow("native-unconditional") << QByteArray("Condition=\"'$(ARTestDevInner)'!='true'\"") << QByteArray("");
        QTest::newRow("props-import-disabled") << QByteArray("Exists('$(ARTestSDKPropsPath)')") << QByteArray("false");
        QTest::newRow("conditional-globals") << QByteArray("Label=\"Globals\"") << QByteArray("Label=\"Globals\" Condition=\"false\"");
        QTest::newRow("fallback-value") << QByteArray("$(MSBuildThisFileDirectory)..\\..\\") << QByteArray("C:\\SDK A\\");
        QTest::newRow("import-location") << QByteArray("<Import Project=\"ARTestSDK.local.props\" Condition=\"Exists('ARTestSDK.local.props')\" />") << QByteArray("<Target Name=\"Hidden\"><Import Project=\"ARTestSDK.local.props\" Condition=\"Exists('ARTestSDK.local.props')\" /></Target>");
        QTest::newRow("late-redefinition") << QByteArray("</Project>") << QByteArray("<PropertyGroup><ARTestSDKPropsPath>old.props</ARTestSDKPropsPath></PropertyGroup></Project>");
        QTest::newRow("import-order") << QByteArray("Microsoft.Cpp.Default.props") << QByteArray("Microsoft.Cpp.props");
        QTest::newRow("inner-override") << QByteArray("</Project>") << QByteArray("<PropertyGroup><ARTestDevInner>true</ARTestDevInner></PropertyGroup></Project>");
    }
    void projectLayout() {
        QFETCH(QByteArray, from); QFETCH(QByteArray, to);
        const auto file = project(), root = QFileInfo(file).absolutePath();
        auto bytes = R::read(file); QVERIFY(bytes.contains(from)); bytes.replace(from, to); R::write(file, bytes);
        const auto before = R::inventory(root);
        const auto preview = inspectSdkAssociation(file, sdk_ + "/ARTestDev.exe");
        QVERIFY(!preview.valid); QVERIFY(preview.diagnostic.contains("Unsupported project SDK selection layout"));
        const auto result = changeProjectSdk(preview, sdk_ + "/ARTestDev.exe");
        QVERIFY(!result.contains("Project SDK changed")); QCOMPARE(R::inventory(root), before);
        for (const auto &name : {"sdk-association.json", "sdk-association.next", "sdk-association.previous", "sdk-association.lock"})
            QVERIFY(!QFileInfo::exists(root + "/.artest/" + name));
    }
    void concurrentAndLocked() {
        const auto file = project(), root = QFileInfo(file).absolutePath(), props = root + "/ARTestSDK.local.props";
        const auto p = inspectSdkAssociation(file, sdk_ + "/ARTestDev.exe"); QVERIFY(p.valid);
        R::write(props, p.props + "<!-- concurrent -->");
        QVERIFY(changeProjectSdk(p, sdk_ + "/ARTestDev.exe").contains("changed after confirmation")); QCOMPARE(R::read(props), p.props + "<!-- concurrent -->");
        R::write(props, p.props);
        HANDLE locked = CreateFileW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(props).utf16()), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY(locked != INVALID_HANDLE_VALUE);
        const auto result = changeProjectSdk(p, sdk_ + "/ARTestDev.exe"); CloseHandle(locked);
        QVERIFY(result.contains("locked")); QCOMPARE(R::read(props), p.props);
        { R::Lock active(root + "/.artest/native/Release/operation.lock"); QVERIFY(changeProjectSdk(p, sdk_ + "/ARTestDev.exe").contains("occupied")); }
        QCOMPARE(R::read(props), p.props);
        { R::Lock active(root + "/.artest/sdk-association.lock"); QVERIFY(changeProjectSdk(p, sdk_ + "/ARTestDev.exe").contains("occupied")); }
        QCOMPARE(R::read(props), p.props);
    }
    void invalidDestination_data() {
        QTest::addColumn<QString>("mode");
        for (const auto &m : {"missing", "corrupt", "incompatible"}) QTest::newRow(m) << QString(m);
    }
    void invalidDestination() {
        QFETCH(QString, mode); const auto file = project(), props = QFileInfo(file).absolutePath() + "/ARTestSDK.local.props", other = root_ + '/' + mode;
        if (mode != "missing") {
            R::copy(sdk_, other);
            if (mode == "corrupt") R::write(other + "/native-sdk/sdk-version.json", "corrupt");
            else {
                const auto path = other + (QFile::exists(other + "/artest-authoring-sdk.json")
                    ? "/artest-authoring-sdk.json" : "/artestdev-staging.json");
                QVERIFY(QFile::exists(path));
                auto descriptor = R::load(path);
                descriptor["platform"] = "incompatible";
                R::save(path, descriptor);
            }
        }
        const auto before = R::read(props); const auto p = inspectSdkAssociation(file, other + "/ARTestDev.exe"); QVERIFY(!p.valid);
        changeProjectSdk(p, other + "/ARTestDev.exe"); QCOMPARE(R::read(props), before);
    }
    void interruption_data() {
        QTest::addColumn<QString>("phase");
        for (const auto &p : {"journal", "candidate", "backup", "promoted"}) QTest::newRow(p) << QString(p);
    }
    void interruption() {
        QFETCH(QString, phase); const auto file = project(), root = QFileInfo(file).absolutePath(), props = root + "/ARTestSDK.local.props";
        const auto before = R::read(props);
        QProcess child; child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QCoreApplication::applicationFilePath(), {"--interrupt", file, sdk_ + "/ARTestDev.exe", phase}); QVERIFY(child.waitForStarted());
        QByteArray output; QElapsedTimer timer; timer.start();
        while (!output.contains("PAUSED") && timer.elapsed() < 30000 && child.state() != QProcess::NotRunning) { child.waitForReadyRead(100); output += child.readAll(); }
        QVERIFY2(output.contains("PAUSED"), output.constData());
        child.kill(); QVERIFY(child.waitForFinished());
        QVERIFY_THROWS_EXCEPTION(std::exception, requireProjectSdk(file, sdk_ + "/native-sdk"));
        const auto p = inspectSdkAssociation(file, sdk_ + "/ARTestDev.exe"); QVERIFY(p.valid && p.recovery);
        const auto result = changeProjectSdk(p, sdk_ + "/ARTestDev.exe"); QVERIFY2(result.startsWith("SDK association recovered"), qPrintable(result));
        if (phase == "promoted") QCOMPARE(projectSdkPath(root), sdk_ + "/native-sdk"); else QCOMPARE(R::read(props), before);
        QVERIFY(!QFileInfo::exists(root + "/.artest/sdk-association.json"));
    }
};
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv); const auto a = app.arguments();
    if (a.size() == 5 && a[1] == "--interrupt") {
        const auto p = inspectSdkAssociation(a[2], a[3]);
        const auto result = changeProjectSdk(p, a[3], [&](const QString &phase) {
            if (phase == a[4]) { std::cout << "PAUSED" << std::endl; for (;;) QThread::msleep(100); }
        }); std::cout << result.toStdString() << std::endl; return 1;
    }
    SdkAssociationTests test; return QTest::qExec(&test, argc, argv);
}
#include "SdkAssociationTests.moc"
