#include "TestPlanService.h"
#include "RegistrationStore.h"
#include "PreparationService.h"
#include "NativeService.h"
#include "SdkLocation.h"
#include "TreeProcess.h"
#include <QtConcurrentRun>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonArray>
#include <QElapsedTimer>
#include <QUuid>
#include <QSet>
#include <QMap>
#include <functional>
#include <vector>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace ARTestDev {
namespace {
using namespace Registration;
using Notice = std::function<void(const QString &)>;
QString extendedPath(const QString &path) { return QStringLiteral("\\\\?\\") + QDir::toNativeSeparators(absolute(path)); }
// Deny ordinary writes/renames to pinned files across both CLI invocations.
// Catalog topology is checked again before execution; this is not a sandbox.
struct Pins {
    std::vector<HANDLE> handles;
    QSet<QString> paths;
    ~Pins() { for (auto handle : handles) CloseHandle(handle); }
    void file(const QString &path) {
        const auto key = absolute(path).toCaseFolded(); if (paths.contains(key)) return;
        ordinary(path); require(handles.size() < 32768, "Too many inputs; not executed");
        for (QString p = absolute(path);;) {
            const auto attrs = GetFileAttributesW(reinterpret_cast<LPCWSTR>(extendedPath(p).utf16()));
            require(attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_REPARSE_POINT), "Input missing/reparse point; preserve and inspect: " + p);
            const auto parent = QFileInfo(p).absolutePath(); if (parent == p) break; p = parent;
        }
        const auto h = CreateFileW(reinterpret_cast<LPCWSTR>(extendedPath(path).utf16()), GENERIC_READ,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        const auto error = GetLastError();
        require(h != INVALID_HANDLE_VALUE, "Input busy or inaccessible (Windows " + QString::number(error) + "); close the writer and validate again: " + path);
        handles.push_back(h); paths.insert(key);
    }
    QJsonObject tree(const QString &root) {
        const auto before = inventory(root);
        for (auto it = before.begin(); it != before.end(); ++it) file(root + '/' + it.key());
        require(inventory(root) == before, "Inputs changed during capture; validate again"); return before;
    }
};
struct Operation {
    std::shared_ptr<std::atomic_int> decision;
    Notice notice;
    TestPlanService::ProcessFactory factory;
    void checkpoint() { require(decision->load() != -1, "Cancelled. Another execution is not started."); }
    ProcessResult cli(const QString &program, const QStringList &args, int bound, bool *attempted = nullptr) {
        checkpoint(); auto owned = factory ? factory() : std::make_unique<TreeProcess>(); auto &process = *owned;
        QEventLoop loop; ProcessResult result;
        QObject::connect(&process, &TreeProcess::completed, &loop, [&](const ProcessResult &p) {
            result = p;
            if (p.status == ProcessResult::Status::TerminationUnconfirmed)
                notice("TERMINATION UNCONFIRMED. Operation and destination remain locked until exit is observed. Cleanup and external effects are not confirmed.");
            if (!process.busy()) loop.quit();
        });
        QObject::connect(&process, &TreeProcess::settled, &loop, &QEventLoop::quit);
        QTimer timer; QObject::connect(&timer, &QTimer::timeout, &loop, [&] { if (decision->load() == -1) process.cancel(); }); timer.start(50);
        require(process.start(program, args, QFileInfo(program).absolutePath(), bound, 1024 * 1024), "Could not start CLI; check installation and permissions");
        if (attempted) *attempted = true;
        loop.exec(); return result;
    }
    QString localPackage(const TestPlanRequest &r, QString &receipt, QString &revision) {
        checkpoint(); QEventLoop loop; QTimer timer;
        if (r.project.language == "python") {
            PreparationService service(r.stagedExecutable); PreparationResult result; bool received = false;
            QObject::connect(&service, &PreparationService::completed, &loop, [&](const PreparationResult &p) {
                result = p; received = true;
                if (p.status == PreparationResult::Status::TerminationUnconfirmed) notice(p.diagnostic + "\nPreparation is still active; wait.");
                if (!service.busy()) loop.quit();
            });
            QObject::connect(&service, &PreparationService::settled, &loop, [&] { if (received) loop.quit(); });
            QObject::connect(&timer, &QTimer::timeout, &loop, [&] { if (decision->load() == -1) service.cancel(); }); timer.start(50);
            require(service.start(r.project.root, r.python), "Cannot prepare Python; select a compatible interpreter"); loop.exec();
            require(received && (result.status == PreparationResult::Status::Prepared || result.status == PreparationResult::Status::Reused), result.diagnostic + '\n' + QString::fromUtf8(result.output));
            checkpoint(); receipt = result.receipt; revision = result.identity; return result.package;
        }
        NativeService service; service.setExecutable(QFileInfo(r.stagedExecutable).absolutePath() + "/ARTestDevNative.exe");
        QJsonObject report; ProcessResult result;
        QObject::connect(&service, &NativeService::completed, &loop, [&](const QJsonObject &j, const ProcessResult &p) {
            report = j; result = p;
            if (p.status == ProcessResult::Status::TerminationUnconfirmed) notice(p.detail);
            if (!service.busy()) loop.quit();
        });
        QObject::connect(&service, &NativeService::settled, &loop, &QEventLoop::quit);
        QObject::connect(&timer, &QTimer::timeout, &loop, [&] { if (decision->load() == -1) service.cancel(); }); timer.start(50);
        // check-project verifies IDE provenance without loading native components.
        require(service.start(r.project.projectFile, r.configuration), "Select Debug/Release configuration"); loop.exec();
        require(result.status == ProcessResult::Status::Success && report.value("status") == "compiled", "Build required: build the selected configuration in Visual Studio and validate again.\n" + report.value("diagnostic").toString() + result.detail);
        checkpoint(); const auto package = r.project.root + "/.artest/native/" + r.configuration + "/current/package";
        revision = hash(QJsonDocument(inventory(package)).toJson(QJsonDocument::Compact)); return package;
    }
};
QJsonObject finalReport(const QByteArray &output) {
    // extension-run appends one result object after lifecycle text. Never infer a verdict from exit 0.
    int candidates = 0;
    for (qsizetype pos = output.lastIndexOf('\n'); pos >= 0; pos = output.lastIndexOf('\n', pos - 1)) {
        if (pos + 1 < output.size() && output.at(pos + 1) == '{') {
            if (++candidates > 64) return {};
            const auto doc = QJsonDocument::fromJson(output.mid(pos + 1));
            if (doc.isObject() && doc.object().value("schema") == "artest.schema.run-result.v2") return doc.object();
        }
        if (pos == 0) break;
    }
    const auto doc = QJsonDocument::fromJson(output); return doc.isObject() && doc.object().value("schema") == "artest.schema.run-result.v2" ? doc.object() : QJsonObject{};
}
TestPlanResult run(TestPlanRequest r, Operation &op, const std::function<void(const TestPlanResult &)> &ready) {
    TestPlanResult result;
    try {
        op.checkpoint(); checkProfile(r.target);
        require(r.project.valid && QDir::isAbsolutePath(r.project.root) && !r.project.extensionId.isEmpty(), "Open a valid project");
        require(r.executionTimeoutMs > 0 && r.executionTimeoutMs <= 1800000, "Invalid execution limit");
        const auto config = absolute(r.target.value("configuration").toString()), catalog = absolute(r.target.value("catalog").toString());
        Lock selection(r.registryRoot + "/.artest-installations.lock");
        Lock target(QFileInfo(config).absolutePath() + "/." + QFileInfo(config).fileName() + ".artest-register.lock");
        require(!QFileInfo::exists(config + "/.artest-register-transaction.json") && !QFileInfo::exists(config + "/.artest-register-transaction.json.recovery"), "Registration recovery pending; return to Integrate before executing");
        const auto state = load(config + "/registrations.json");
        require(state.value("schema") == "artest.schema.sdk-registration-state.v1" && state.value("schemaVersion") == 1, "Incompatible registration state; inspect destination");
        const auto registered = state.value("registrations").toObject().value(r.project.extensionId).toObject();
        require(r.sources || !registered.isEmpty(), "This project has no integrated revision. Use Integrate or explicitly select Local sources.");
        const auto work = r.project.root + "/.artest/test-runs/" + QUuid::createUuid().toString(QUuid::Id128);
        ordinary(work); require(!QFileInfo::exists(work), "Evidence folder occupied"); result.evidence = work;
        const auto plan = work + "/test-plan.json", mappingPath = work + "/python-environments.json";
        write(plan, read(r.plan));
        auto mapping = load(config + "/python-environments.json");
        QString executionCatalog = catalog;
        Pins pins; const auto installed = pins.tree(catalog);
        pins.file(config + "/registrations.json"); pins.file(config + "/python-environments.json");
        pins.file(r.registryRoot + "/installations.json");
        if (r.sources) {
            const auto sdk = inspectStagingExecutable(r.stagedExecutable); require(sdk.valid, sdk.diagnostics.join('\n'));
            QString receipt; const auto package = op.localPackage(r, receipt, result.revision);
            const auto localFiles = pins.tree(package);
            if (r.project.language == "cpp") require(result.revision == hash(QJsonDocument(localFiles).toJson(QJsonDocument::Compact)), "C++ output changed after Build check; validate again");
            require(load(package + "/artest-extension.json").value("extensionId") == r.project.extensionId, "Sources have a different identity; open the correct project");
            executionCatalog = work + "/catalog"; require(QDir().mkpath(executionCatalog), "Cannot create local catalog");
            QSet<QString> ids;
            for (const auto &dir : QDir(catalog).entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden)) {
                const auto manifest = catalog + '/' + dir + "/artest-extension.json";
                const auto id = QFileInfo::exists(manifest) ? load(manifest).value("extensionId").toString() : QString();
                require(id.isEmpty() || !ids.contains(id), "Installed catalog has duplicate IDs"); ids.insert(id);
                if (id != r.project.extensionId) copy(catalog + '/' + dir, executionCatalog + '/' + dir);
            }
            copy(package, executionCatalog + "/project-local-" + hash(r.project.extensionId.toUtf8()).left(16));
            if (receipt.isEmpty()) mapping.remove(r.project.extensionId); else mapping[r.project.extensionId] = receipt;
        } else {
            const auto name = registered.value("packageName").toString();
            require(!name.isEmpty() && name != "." && name != ".." && QFileInfo(name).fileName() == name && !name.contains('\\'), "Invalid registered package name");
            require(inventory(catalog + '/' + name) == registered.value("inventory").toObject(), "Registered revision changed; inspect or integrate again");
            require(load(catalog + '/' + name + "/artest-extension.json").value("extensionId") == r.project.extensionId, "Incorrect registered identity");
            result.revision = registered.value("revisionId").toString(); require(!result.revision.isEmpty(), "Registered revision missing");
        }
        save(mappingPath, mapping); pins.file(plan); pins.file(mappingPath);
        const auto executionInventory = pins.tree(executionCatalog);
        QMap<QString, QJsonObject> environments;
        for (auto it = mapping.begin(); it != mapping.end(); ++it) {
            require(it.value().isString() && QDir::isAbsolutePath(it.value().toString()), "Invalid Python association");
            const auto root = QFileInfo(it.value().toString()).absolutePath();
            if (!environments.contains(root)) environments[root] = pins.tree(root);
            const auto receipt = load(it.value().toString());
            pins.file(receipt.value("interpreter").toString());
            for (const auto &v : receipt.value("runtimeFiles").toArray()) pins.file(v.toObject().value("path").toString());
        }
        const auto cli = absolute(r.target.value("cli").toString());
        for (const auto &name : QDir(QFileInfo(cli).absolutePath()).entryList({"*.exe", "*.dll"}, QDir::Files)) pins.file(QFileInfo(cli).absolutePath() + '/' + name);
        const auto planHash = digest(plan);
        save(work + "/inputs.json", {{"mode", r.sources ? "sources" : "registered"}, {"target", r.target}, {"revision", result.revision}, {"selectedPlan", r.plan}, {"planSha256", planHash}, {"catalog", executionCatalog}, {"inventory", executionInventory}, {"mapping", mapping}, {"cliSha256", digest(cli)}, {"engineSha256", digest(r.target.value("engine").toString())}});
        op.notice("Destination: " + cli + "\nMode: " + (r.sources ? "Local sources" : "Integrated revision") + "\nRevision: " + result.revision + "\nTest plan SHA-256: " + planHash + "\nValidating offline…");
        const auto discovered = op.cli(cli, {"extensions", "validate", executionCatalog}, 120000);
        write(work + "/catalog.txt", discovered.output);
        require(discovered.status == ProcessResult::Status::Success, "Incompatible catalog/CLI; not executed.\n" + discovered.detail + '\n' + QString::fromUtf8(discovered.output));
        const auto catalogReport = object(discovered.output);
        require(catalogReport.value("schema") == "artest.schema.extension-catalog.v2" && catalogReport.value("valid").toBool() && catalogReport.value("abi").toObject() == QJsonObject{{"major", 0}, {"minor", 2}}, "Incompatible CLI/Engine; select a compatible installation through Integrate");
        result.process = op.cli(cli, {"compile", plan, "--extensions", executionCatalog, "--python-environments", mappingPath}, 120000);
        write(work + "/compile.txt", result.process.output);
        require(result.process.status == ProcessResult::Status::Success, "Offline validation rejected; not executed. Correct the Test plan/CLI diagnostic and validate again.\n" + result.process.detail + '\n' + QString::fromUtf8(result.process.output));
        op.checkpoint(); result.validated = true; ready(result);
        QEventLoop waiting; QTimer poll; QElapsedTimer elapsed; elapsed.start();
        QObject::connect(&poll, &QTimer::timeout, &waiting, [&] { if (op.decision->load() != 0 || elapsed.elapsed() >= 600000) waiting.quit(); }); poll.start(50); waiting.exec();
        op.checkpoint(); require(op.decision->load() == 1, "Validation expired after 10 minutes; validate again. Not executed.");
        require(inventory(catalog) == installed && inventory(executionCatalog) == executionInventory && digest(plan) == planHash, "Inputs changed after validation; not executed. Validate again.");
        for (auto it = environments.begin(); it != environments.end(); ++it) require(inventory(it.key()) == it.value(), "Python environment changed; validate again");
        op.checkpoint(); op.notice("Explicitly executing the validated revision…");
        result.process = op.cli(cli, {"extension-run", plan, executionCatalog, "--python-environments", mappingPath}, r.executionTimeoutMs, &result.executed);
        write(work + "/execution.txt", result.process.output); result.report = finalReport(result.process.output);
        const QStringList statuses{"Success", "Failed", "StartFailed", "Cancelled", "Timeout", "OutputLimit", "TerminationUnconfirmed"};
        result.diagnostic = "Supervisor: " + statuses.at(int(result.process.status)) + "\nCLI exit: " + QString::number(result.process.exitCode) + '\n' + result.process.detail;
        if (result.process.status != ProcessResult::Status::Success && result.process.status != ProcessResult::Status::Failed) {
            result.diagnostic += "\nSupervisor interruption (cancellation, timeout or output limit). Effects and cleanup NOT confirmed. No retry; inspect before another execution.";
        }
        if (result.report.isEmpty()) result.diagnostic += "\nNo final Engine result; neither PASS nor confirmed cleanup is inferred.\n" + QString::fromUtf8(result.process.output);
        else result.diagnostic += '\n' + QString::fromUtf8(QJsonDocument(result.report).toJson(QJsonDocument::Indented));
    } catch (const std::exception &e) { result.diagnostic = QString::fromUtf8(e.what()); }
    if (!result.evidence.isEmpty()) {
        try { save(result.evidence + "/result.json", {{"validated", result.validated}, {"executed", result.executed}, {"revision", result.revision}, {"processStatus", int(result.process.status)}, {"exitCode", result.process.exitCode}, {"report", result.report}, {"diagnostic", result.diagnostic}}); }
        catch (const std::exception &e) { result.diagnostic += "\nCould not save evidence: " + QString::fromUtf8(e.what()); }
    }
    return result;
}
}
TestPlanService::TestPlanService(QObject *parent, ProcessFactory factory) : QObject(parent), factory_(std::move(factory)) {
    connect(&worker_, &QFutureWatcher<TestPlanResult>::finished, this, [this] { running_ = ready_ = false; emit completed(worker_.result()); });
}
TestPlanService::~TestPlanService() { cancel(); worker_.waitForFinished(); }
bool TestPlanService::start(const TestPlanRequest &request) {
    if (running_) return false;
    running_ = true; ready_ = false; decision_ = std::make_shared<std::atomic_int>(0);
    auto r = request; if (r.registryRoot.isEmpty()) r.registryRoot = configurationRoot();
    if (r.stagedExecutable.isEmpty()) r.stagedExecutable = QCoreApplication::applicationFilePath();
    auto decision = decision_; auto factory = factory_;
    worker_.setFuture(QtConcurrent::run([this, r, decision, factory] {
        Operation op{decision, [this](const QString &s) { QMetaObject::invokeMethod(this, [this, s] { emit progress(s); }, Qt::QueuedConnection); }, factory};
        return run(r, op, [this, decision](const TestPlanResult &v) { QMetaObject::invokeMethod(this, [this, decision, v] { if (decision->load() == 0) { ready_ = true; emit validated(v); } }, Qt::QueuedConnection); });
    })); return true;
}
void TestPlanService::execute() { if (running_ && ready_) { ready_ = false; int expected = 0; decision_->compare_exchange_strong(expected, 1); } }
void TestPlanService::cancel() { ready_ = false; if (decision_) decision_->store(-1); }
}
