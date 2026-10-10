#include "AuthoringWidget.h"
#include <QMessageBox>
#include "DiagnosticMenu.h"
#include "SdkLocation.h"
#include <QCoreApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QDir>
#include <QRegularExpression>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent>

namespace ARTestDev {
AuthoringWidget::AuthoringWidget(QWidget *parent, QSettings::Format settingsFormat
#ifdef ARTESTDEV_TESTING
    , const QString &testExecutable
#endif
)
    : QWidget(parent), settings_(settingsFormat, QSettings::UserScope, QStringLiteral("ARTest"), QStringLiteral("ARTestDev")) {
    sdkExecutable_ = QCoreApplication::applicationFilePath();
#ifdef ARTESTDEV_TESTING
    if (!testExecutable.isEmpty()) sdkExecutable_ = testExecutable;
#endif
    auto *layout = new QVBoxLayout(this);
    inputs_ = new QWidget;
    auto *form = new QFormLayout(inputs_);
    name_ = new QLineEdit; name_->setObjectName(QStringLiteral("projectName"));
    language_ = new QComboBox; language_->setObjectName(QStringLiteral("language"));
    language_->addItem(QStringLiteral("Python"), QStringLiteral("python"));
    language_->addItem(QStringLiteral("C++"), QStringLiteral("cpp"));
    variant_ = new QComboBox; variant_->setObjectName(QStringLiteral("variant"));
    variant_->addItem(QStringLiteral("Driver and Command"), QStringLiteral("driver-command"));
    variant_->addItem(QStringLiteral("Driver"), QStringLiteral("driver-only"));
    variant_->addItem(QStringLiteral("Command"), QStringLiteral("command-only"));
    workspace_ = new QLineEdit(settings_.value(QStringLiteral("workspace"), defaultWorkspace()).toString());
    workspace_->setObjectName(QStringLiteral("workspace"));
    auto addFolder = [this, form](const QString &label, QLineEdit *field) {
        auto *row = new QHBoxLayout; auto *button = new QPushButton(QStringLiteral("Choose folder…"));
        row->addWidget(field); row->addWidget(button); form->addRow(label, row);
        connect(button, &QPushButton::clicked, this, [this, field] {
            const QString path = QFileDialog::getExistingDirectory(this, QStringLiteral("Select folder"), field->text());
            if (!path.isEmpty()) field->setText(path);
        });
    };
    form->addRow(QStringLiteral("Name"), name_); form->addRow(QStringLiteral("Language"), language_);
    form->addRow(QStringLiteral("Components"), variant_);
    driverName_ = new QLineEdit(QStringLiteral("Simulated Source")); driverName_->setObjectName(QStringLiteral("driverName"));
    commandName_ = new QLineEdit(QStringLiteral("Measure Value")); commandName_->setObjectName(QStringLiteral("commandName"));
    form->addRow(QStringLiteral("Driver name"), driverName_);
    form->addRow(QStringLiteral("Command name"), commandName_);
    extensionId_ = new QLineEdit; extensionId_->setObjectName(QStringLiteral("extensionId"));
    driverId_ = new QLineEdit; driverId_->setObjectName(QStringLiteral("driverId"));
    commandId_ = new QLineEdit; commandId_->setObjectName(QStringLiteral("commandId"));
    for (auto *field : {extensionId_, driverId_, commandId_}) field->setReadOnly(true);
    form->addRow(QStringLiteral("Extension ID"), extensionId_);
    form->addRow(QStringLiteral("Driver ID"), driverId_);
    form->addRow(QStringLiteral("Command ID"), commandId_);
    auto *advanced = new QCheckBox(QStringLiteral("Advanced options: edit IDs")); advanced->setObjectName(QStringLiteral("advancedIds"));
    auto *resetIds = new QPushButton(QStringLiteral("Restore suggested IDs")); resetIds->setObjectName(QStringLiteral("resetIds"));
    form->addRow(advanced, resetIds);
    connect(advanced, &QCheckBox::toggled, this, [this](bool enabled) {
        for (auto *field : {extensionId_, driverId_, commandId_}) field->setReadOnly(!enabled);
    });
    connect(resetIds, &QPushButton::clicked, this, [this] {
        for (auto *field : {extensionId_, driverId_, commandId_}) field->setModified(false);
        refresh();
    });
    auto *semantics = new QLabel(QStringLiteral("Names do not change behavior: the template simulates/reads values; it does not power on equipment. IDs are fixed at generation."));
    semantics->setWordWrap(true); form->addRow(semantics);
    addFolder(QStringLiteral("Workspace"), workspace_);
    python_ = new QComboBox; python_->setObjectName(QStringLiteral("python"));
    const QString savedPython = settings_.value(QStringLiteral("python")).toString();
    if (!savedPython.isEmpty()) python_->addItem(savedPython);
    manualPython_ = new QPushButton(QStringLiteral("Select python.exe…"));
    auto *pythonRow = new QHBoxLayout; pythonRow->addWidget(python_, 1); pythonRow->addWidget(manualPython_);
    form->addRow(QStringLiteral("Interpreter (Python only)"), pythonRow);
    layout->addWidget(inputs_);
    validation_ = new QLabel; validation_->setWordWrap(true); layout->addWidget(validation_);
    generate_ = new QPushButton(QStringLiteral("Generate")); generate_->setObjectName(QStringLiteral("generate")); layout->addWidget(generate_);
    behavior_ = new QLabel; behavior_->setWordWrap(true); behavior_->setTextInteractionFlags(Qt::TextSelectableByMouse); layout->addWidget(behavior_);
    auto *editRow = new QHBoxLayout;
    editor_ = new QComboBox; editor_->setObjectName(QStringLiteral("editor")); editor_->setMinimumContentsLength(25); editor_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    manualEditor_ = new QPushButton(QStringLiteral("Select IDE .exe…"));
    edit_ = new QPushButton(QStringLiteral("Edit")); edit_->setObjectName(QStringLiteral("edit"));
    editRow->addWidget(editor_, 1); editRow->addWidget(manualEditor_); editRow->addWidget(edit_); layout->addLayout(editRow);
    changeSdk_ = new QPushButton(QStringLiteral("Change project SDK…")); changeSdk_->setObjectName(QStringLiteral("changeProjectSdk")); layout->addWidget(changeSdk_);
    connect(changeSdk_, &QPushButton::clicked, this, &AuthoringWidget::changeSdk);
    connect(&associationWatcher_, &QFutureWatcher<SdkAssociation>::finished, this, [this] {
        const auto association = associationWatcher_.result();
        log(association.diagnostic);
        if (!association.valid || association.same) { refresh(); return; }
        confirmingSdk_ = true; refresh();
        QMessageBox dialog(QMessageBox::Question, QStringLiteral("Change project SDK"),
            association.recovery ? association.diagnostic : QStringLiteral("Change the local C++ SDK association?\n\nFrom: %1\nTo: %2\n\nThe previous SDK and integrated catalog are preserved. Reload the project in Visual Studio and build afterward. Nothing will be built or integrated automatically.").arg(association.projectSdk, association.destination),
            QMessageBox::Yes | QMessageBox::Cancel, this);
        dialog.setTextFormat(Qt::PlainText); dialog.setDefaultButton(QMessageBox::Cancel);
        const bool accepted = dialog.exec() == QMessageBox::Yes;
        confirmingSdk_ = false;
        if (accepted) {
            const auto executable = sdkExecutable_;
            changeSdkWatcher_.setFuture(QtConcurrent::run([association, executable] { return changeProjectSdk(association, executable); }));
        } else log(QStringLiteral("SDK change cancelled; association unchanged."));
        refresh();
    });
    connect(&changeSdkWatcher_, &QFutureWatcher<QString>::finished, this, [this] {
        log(changeSdkWatcher_.result()); refresh();
    });
    recheck_ = new QPushButton(QStringLiteral("Check again")); recheck_->setObjectName(QStringLiteral("recheck")); layout->addWidget(recheck_);
    diagnostics_ = new QPlainTextEdit; diagnostics_->setReadOnly(true); diagnostics_->setMaximumBlockCount(2000); enableDiagnosticClear(diagnostics_); layout->addWidget(diagnostics_, 1);
    connect(name_, &QLineEdit::textChanged, this, &AuthoringWidget::refresh);
    for (auto *field : {driverName_, commandName_}) connect(field, &QLineEdit::textChanged, this, &AuthoringWidget::refresh);
    for (auto *field : {extensionId_, driverId_, commandId_}) connect(field, &QLineEdit::textEdited, this, &AuthoringWidget::refresh);
    connect(workspace_, &QLineEdit::textChanged, this, [this] { settings_.setValue(QStringLiteral("workspace"), workspace_->text()); refresh(); });
    connect(language_, &QComboBox::currentIndexChanged, this, [this] { invalidatePython(); populateEditors(); refresh(); });
    connect(variant_, &QComboBox::currentIndexChanged, this, &AuthoringWidget::refresh);
    connect(python_, &QComboBox::currentIndexChanged, this, [this] {
        invalidatePython();
        if (!python_->currentText().isEmpty()) settings_.setValue(QStringLiteral("python"), python_->currentText());
        refresh();
    });
    connect(editor_, &QComboBox::currentIndexChanged, this, [this] { savePreferences(); refresh(); });
    connect(manualPython_, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("CPython 3.13 Windows x64 with GIL"), {}, QStringLiteral("Executable (*.exe)"));
        if (!path.isEmpty()) { python_->addItem(path); python_->setCurrentIndex(python_->count() - 1); settings_.setValue(QStringLiteral("python"), path); probePython(); }
    });
    connect(manualEditor_, &QPushButton::clicked, this, [this] {
        const QString lang = project_.valid ? project_.language : language_->currentData().toString();
        const QString path = QFileDialog::getOpenFileName(this, lang == QStringLiteral("cpp") ? QStringLiteral("Visual Studio: select devenv.exe") : QStringLiteral("Select your Python editor"), {}, QStringLiteral("Executable (*.exe)"));
        if (!path.isEmpty()) {
            if (lang == QStringLiteral("cpp") && QFileInfo(path).fileName().compare(QStringLiteral("devenv.exe"), Qt::CaseInsensitive) != 0) {
                log(QStringLiteral("C++ requires Visual Studio: select devenv.exe. MSBuild is a build tool, not an IDE.")); return;
            }
            editor_->addItem(path, path); editor_->setCurrentIndex(editor_->count() - 1);
        }
    });
    connect(recheck_, &QPushButton::clicked, this, &AuthoringWidget::recheck);
    connect(generate_, &QPushButton::clicked, this, &AuthoringWidget::generate);
    connect(edit_, &QPushButton::clicked, this, [this] {
        if (busy()) return;
        if (editor_->currentData().toString().isEmpty()) {
            log(QStringLiteral("Select a detected IDE or choose its executable manually."));
            if (editor_->count() <= 1) manualEditor_->click();
            if (editor_->currentData().toString().isEmpty()) return;
        }
        savePreferences();
        const QString executable = editor_->currentData().toString(); const Project project = project_;
        editorWatcher_.setFuture(QtConcurrent::run([executable, project] { return launchEditor(executable, project); })); refresh();
    });
    connect(&editorWatcher_, &QFutureWatcher<QString>::finished, this, [this] {
        const QString error = editorWatcher_.result();
        log(error.isEmpty() ? QStringLiteral("Open request sent to the IDE. Edit:\n%1\nThe IDE stays open when ARTestDev closes.").arg(behaviorFiles(project_).join('\n')) : error); refresh();
    });
    connect(&kitWatcher_, &QFutureWatcher<Kit>::finished, this, [this] {
        kit_ = kitWatcher_.result();
        if (project_.language == QStringLiteral("cpp")) log(QStringLiteral("Project SDK: %1\nARTestDev SDK: %2\nIf these locations differ, use Change project SDK… before building.").arg(project_.nativeSdk, QFileInfo(sdkExecutable_).absolutePath() + "/native-sdk"));
        log(kit_.valid ? QStringLiteral("Local resource inventory verified. Authoring resources: %1").arg(kit_.root) : kit_.diagnostics.join('\n'));
        refresh();
    });
    connect(&projectWatcher_, &QFutureWatcher<Project>::finished, this, [this] {
        project_ = projectWatcher_.result();
        log(project_.diagnostics.join('\n'));
        log(project_.presentation.join('\n'));
        refresh();
    });
    connect(&toolsWatcher_, &QFutureWatcher<Tools>::finished, this, [this] {
        tools_ = toolsWatcher_.result();
        const QString selected = python_->currentText();
        {
            // Repopulating candidates is not a user selection and must not save an intermediate index.
            const QSignalBlocker blocker(python_);
            python_->clear(); python_->addItems(tools_.python);
            if (!selected.isEmpty() && python_->findText(selected) < 0) python_->addItem(selected);
            if (!selected.isEmpty()) python_->setCurrentText(selected);
        }
        invalidatePython();
        if (!python_->currentText().isEmpty()) settings_.setValue(QStringLiteral("python"), python_->currentText());
        populateEditors();
        if (language_->currentData() == QStringLiteral("cpp")) log(tools_.diagnostics.join('\n'));
        probePython(); refresh();
    });
    connect(&createWatcher_, &QFutureWatcher<Creation>::finished, this, [this] {
        creation_ = createWatcher_.result();
        if (!creation_.success) { generating_ = false; showCreation(); return; }
        if (creation_.request.language == QStringLiteral("python")) {
            processUse_ = ProcessUse::Create;
            if (!process_.start(python_->currentText(), pythonCreateArguments(creation_), 30000)) {
                creation_.success = false; creation_.diagnostics << QStringLiteral("Could not start project.py; check again."); generating_ = false; showCreation();
            }
        } else finalize();
        refresh();
    });
    connect(&process_, &ProcessAdapter::completed, this, [this](const ProcessResult &result) {
        if (processUse_ == ProcessUse::Probe) {
            if (activeProbeRevision_ != pythonSelectionRevision_ || activeProbePath_ != python_->currentText()) {
                pythonReady_ = false;
                createAfterProbe_ = false;
                log(QStringLiteral("Stale Python check discarded; check the current selection again."));
                refresh(); return;
            }
            pythonReady_ = compatiblePython(result);
            log(pythonReady_ ? QStringLiteral("Compatible CPython 3.13 Windows x64 with GIL, venv and ensurepip.") :
                QStringLiteral("Python is missing, incompatible, or its check failed. Python generation requires CPython 3.13 Windows x64 with GIL, venv and pip. Install it manually from https://www.python.org/downloads/windows/ and check again.\n%1\n%2").arg(result.detail, QString::fromUtf8(result.output)));
            if (createAfterProbe_) {
                createAfterProbe_ = false;
                if (pythonReady_) startCreation();
            }
        } else if (result.status == ProcessResult::Status::Success && result.exitCode == 0) finalize();
        else {
            generating_ = false; creation_.success = false;
            creation_.diagnostics << QStringLiteral("project.py create failed: %1\n%2\nTemporary files preserved: %3").arg(result.detail, QString::fromUtf8(result.output), creation_.staging);
            showCreation();
        }
        refresh();
    });
    connect(&process_, &ProcessAdapter::settled, this, &AuthoringWidget::refresh);
    log(QStringLiteral("Generate and Edit do not require ARTestCLI or a compiler. Build C++ projects in Visual Studio before integrating them into a separate ARTestCLI installation."));
    refresh();
}
QString AuthoringWidget::selectedPython() const { return python_->currentText(); }
bool AuthoringWidget::busy() const {
    return confirmingSdk_ || associationWatcher_.isRunning() || changeSdkWatcher_.isRunning() || generating_ || process_.busy() || projectWatcher_.isRunning() || kitWatcher_.isRunning() || toolsWatcher_.isRunning() || createWatcher_.isRunning() || editorWatcher_.isRunning();
}
bool AuthoringWidget::canClose() const {
    // File workers must finish; read-only probes retain ProcessAdapter's bounded teardown.
    // An unconfirmed create child only owns its unpublished staging directory.
    return !confirmingSdk_ && !associationWatcher_.isRunning() && !changeSdkWatcher_.isRunning() && !generating_ && !projectWatcher_.isRunning() && !kitWatcher_.isRunning() && !toolsWatcher_.isRunning() &&
           !createWatcher_.isRunning() && !editorWatcher_.isRunning();
}
void AuthoringWidget::log(const QString &text) { if (!text.isEmpty()) diagnostics_->appendPlainText(text); }
CreateRequest AuthoringWidget::request() const {
    CreateRequest r{name_->text(), language_->currentData().toString(), variant_->currentData().toString(), workspace_->text(), kit_};
    r.driverName = driverName_->text(); r.commandName = commandName_->text();
    if (extensionId_->isModified()) r.extensionId = extensionId_->text();
    if (driverId_->isModified()) r.driverId = driverId_->text();
    if (commandId_->isModified()) r.commandId = commandId_->text();
    return r;
}
void AuthoringWidget::refresh() {
    const auto suggested = suggestedIds(request());
    if (!extensionId_->isModified()) extensionId_->setText(suggested.extensionId);
    if (!driverId_->isModified()) driverId_->setText(suggested.driverId);
    if (!commandId_->isModified()) commandId_->setText(suggested.commandId);
    const bool driver = variant_->currentData() != QStringLiteral("command-only");
    const bool command = variant_->currentData() != QStringLiteral("driver-only");
    driverName_->setEnabled(driver); driverId_->setEnabled(driver);
    commandName_->setEnabled(command); commandId_->setEnabled(command);
    const bool active = busy();
    inputs_->setEnabled(!active); recheck_->setEnabled(!active); manualEditor_->setEnabled(!active); editor_->setEnabled(!active);
    python_->setEnabled(!active && language_->currentData() == QStringLiteral("python")); manualPython_->setEnabled(python_->isEnabled());
    QStringList errors = validateForm(request());
    if (language_->currentData() == QStringLiteral("python") && !pythonReady_) errors << QStringLiteral("Python interpreter pending or incompatible: click Check again.");
    validation_->setText(active ? QStringLiteral("Operation in progress; please wait. Your data is preserved.") : errors.isEmpty() ? QStringLiteral("Destination: %1/%2").arg(workspace_->text(), name_->text()) : errors.join('\n'));
    generate_->setEnabled(!active && errors.isEmpty());
    edit_->setEnabled(!active && project_.valid);
    changeSdk_->setVisible(project_.valid && project_.language == QStringLiteral("cpp"));
    changeSdk_->setEnabled(!active && project_.valid && project_.language == QStringLiteral("cpp"));
    emit busyChanged(active);
}
void AuthoringWidget::savePreferences() {
    const QString lang = project_.valid ? project_.language : language_->currentData().toString();
    if (!editor_->currentData().toString().isEmpty()) settings_.setValue(QStringLiteral("editor/") + lang, editor_->currentData());
}
void AuthoringWidget::populateEditors() {
    const QString lang = project_.valid ? project_.language : language_->currentData().toString();
    const QString saved = settings_.value(QStringLiteral("editor/") + lang).toString();
    const QSignalBlocker blocker(editor_);
    editor_->clear(); editor_->addItem(QStringLiteral("Select IDE/editor…"), QString());
    QStringList candidates = lang == QStringLiteral("cpp") ? tools_.visualStudios : tools_.pythonEditors;
    if (!saved.isEmpty() && !candidates.contains(saved, Qt::CaseInsensitive)) candidates << saved;
    for (const QString &path : candidates) editor_->addItem(path, path);
    if (!saved.isEmpty()) editor_->setCurrentIndex(editor_->findData(saved));
    else if (candidates.size() == 1) editor_->setCurrentIndex(1);
    if (candidates.isEmpty()) log(QStringLiteral("IDE/editor missing: select an installed executable or install your IDE manually. You can still generate and open projects."));
}
void AuthoringWidget::recheck() {
    if (busy()) return;
    invalidatePython();
    const QString executable = sdkExecutable_;
    if (!project_.root.isEmpty()) {
        const QString path = project_.root;
        projectWatcher_.setFuture(QtConcurrent::run([path] { return inspectProject(path); }));
    }
    kitWatcher_.setFuture(QtConcurrent::run([executable] { return inspectStagingExecutable(executable); }));
    const QString visualStudio = settings_.value(QStringLiteral("editor/cpp")).toString();
    toolsWatcher_.setFuture(QtConcurrent::run([visualStudio] { return discoverTools(visualStudio); })); refresh();
}
void AuthoringWidget::invalidatePython() {
    ++pythonSelectionRevision_;
    pythonReady_ = false;
    createAfterProbe_ = false;
}
void AuthoringWidget::probePython() {
    pythonReady_ = false;
    if (language_->currentData() != QStringLiteral("python")) return;
    if (python_->currentText().isEmpty()) { log(QStringLiteral("CPython 3.13 Windows x64 with GIL, venv and pip is missing. Install it manually from https://www.python.org/downloads/windows/ and check again.")); return; }
    if (!QRegularExpression(QStringLiteral("^python(?:3(?:\\.?13)?)?\\.exe$"), QRegularExpression::CaseInsensitiveOption)
             .match(QFileInfo(python_->currentText()).fileName()).hasMatch()) {
        createAfterProbe_ = false;
        log(QStringLiteral("Select CPython 3.13 python.exe directly; a launcher, shell or IDE is not the interpreter."));
        refresh(); return;
    }
    const QString interpreter = QFileInfo(python_->currentText()).canonicalFilePath();
    const QString sdk = QFileInfo(sdkExecutable_).absolutePath();
    if (!sdk.isEmpty() && interpreter.startsWith(sdk + '/', Qt::CaseInsensitive)) {
        createAfterProbe_ = false;
        log(QStringLiteral("Select a machine-installed CPython outside the SDK. The interpreter bundled in the historical kit is not used."));
        refresh(); return;
    }
    processUse_ = ProcessUse::Probe;
    activeProbeRevision_ = pythonSelectionRevision_;
    activeProbePath_ = python_->currentText();
    process_.start(python_->currentText(), {QStringLiteral("-I"), QStringLiteral("-B"), QStringLiteral("-c"), pythonProbeCode()}, 10000); refresh();
}
void AuthoringWidget::generate() {
    if (busy() || !generate_->isEnabled()) return;
    if (language_->currentData() == QStringLiteral("python")) {
        createAfterProbe_ = true;
        probePython();
    } else startCreation();
}
void AuthoringWidget::startCreation() {
    const CreateRequest r = request();
    generating_ = true;
    log(QStringLiteral("Generating %1 / %2 in %3/%4…").arg(r.language, r.variant, r.workspace, r.name));
    createWatcher_.setFuture(QtConcurrent::run([r] { return beginCreation(r); })); refresh();
}
void AuthoringWidget::finalize() {
    // A separate watcher avoids interpreting the publication result as another create request.
    const Creation c = creation_;
    auto *watcher = new QFutureWatcher<Creation>(this);
    connect(watcher, &QFutureWatcher<Creation>::finished, this, [this, watcher] {
        creation_ = watcher->result(); generating_ = false; watcher->deleteLater(); showCreation();
    });
    watcher->setFuture(QtConcurrent::run([c] { return finishCreation(c); }));
}
void AuthoringWidget::showCreation() {
    if (creation_.success) {
        project_ = inspectProject(creation_.destination);
        behavior_->setText(QStringLiteral("Project: %1\nEdit behavior in:\n%2").arg(project_.root, behaviorFiles(project_).join('\n')));
        log(QStringLiteral("Generation complete: %1. Test plan created; not executed.").arg(project_.root));
        log(creation_.diagnostics.join('\n'));
        log(project_.presentation.join('\n'));
        populateEditors();
    } else log(creation_.diagnostics.join('\n'));
    refresh();
}
void AuthoringWidget::open(const Project &project) {
    if (busy()) return;
    project_ = project;
    log(project_.presentation.join('\n'));
    language_->setCurrentIndex(project.language == QStringLiteral("cpp") ? 1 : 0);
    behavior_->setText(QStringLiteral("Project: %1\nEdit behavior in:\n%2").arg(project_.root, behaviorFiles(project_).join('\n')));
    populateEditors(); refresh();
}
void AuthoringWidget::newProject() {
    if (busy()) return;
    project_ = {};
    creation_ = {};
    for (auto *field : {extensionId_, driverId_, commandId_}) field->setModified(false);
    driverName_->setText(QStringLiteral("Simulated Source"));
    commandName_->setText(QStringLiteral("Measure Value"));
    name_->clear();
    behavior_->clear();
    diagnostics_->clear();
    populateEditors();
    refresh();
}
void AuthoringWidget::activate() { recheck(); }
void AuthoringWidget::changeSdk() {
    if (busy() || !project_.valid || project_.language != QStringLiteral("cpp")) return;
    const auto project = project_.projectFile, executable = sdkExecutable_;
    associationWatcher_.setFuture(QtConcurrent::run([project, executable] { return inspectSdkAssociation(project, executable); }));
    refresh();
}
}
