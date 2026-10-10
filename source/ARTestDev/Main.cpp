#include "Inspection.h"
#include "DiagnosticMenu.h"
#include <QSignalBlocker>
#include <QSet>
#include "SdkLocation.h"
#include "ProcessAdapter.h"
#include "Readiness.h"
#include "AuthoringWidget.h"
#include "IntegrationDialog.h"
#include "TestPlanDialog.h"

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QCloseEvent>
#include <QStatusBar>
#include <QtConcurrent>

using namespace ARTestDev;

class Window final : public QMainWindow {
#ifdef ARTESTDEV_WINDOW_TESTING
    friend class MainUiTests;
#endif
public:
    explicit Window(QSettings::Format settingsFormat = QSettings::NativeFormat) {
        setWindowTitle(QStringLiteral("ARTestDev"));
        resize(960, 760);
        auto *body = new QWidget(this);
        auto *layout = new QVBoxLayout(body);
        auto *form = new QFormLayout;
        auto *projectRow = new QHBoxLayout;
        projectPath_ = new QLineEdit; projectPath_->setObjectName("inspectionProjectPath");
        projectPath_->setReadOnly(true);
        auto *chooseProject = new QPushButton(QStringLiteral("Open project…"));
        projectRow->addWidget(projectPath_);
        projectRow->addWidget(chooseProject);
        form->addRow(QStringLiteral("Project"), projectRow);
        layout->addLayout(form);
        summary_ = new QLabel(QStringLiteral("Select an existing project. SDK resources are located relative to ARTestDev."));
        summary_->setObjectName("inspectionSummary");
        summary_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(summary_);
        diagnostics_ = new QPlainTextEdit;
        diagnostics_->setReadOnly(true);
        diagnostics_->setObjectName("inspectionDiagnostics");
        enableDiagnosticClear(diagnostics_);
        connect(diagnostics_, &QPlainTextEdit::textChanged, this, [this] {
            if (diagnostics_->toPlainText().isEmpty())
                for (const auto &message : diagnosticSnapshot_) clearedDiagnostics_.insert(message);
        });
        layout->addWidget(diagnostics_);
        status_ = new QLabel(QStringLiteral("Ready to inspect."));
        status_->setObjectName("inspectionStatus");
        layout->addWidget(status_);
        recheck_ = new QPushButton(QStringLiteral("Check again"));
        recheck_->setObjectName("inspectionRecheck");
        recheck_->setEnabled(false);
        layout->addWidget(recheck_);
        auto *shell = new QWidget;
        auto *shellLayout = new QVBoxLayout(shell);
        pages_ = new QStackedWidget;
        auto *welcome = new QWidget;
        auto *welcomeLayout = new QVBoxLayout(welcome);
        welcomeLayout->addStretch();
        welcomeLayout->addWidget(new QLabel(QStringLiteral("Welcome to ARTestDev")));
        welcomeLayout->addWidget(new QLabel(QStringLiteral("The Art of Testing")));
        welcomeCreate_ = new QPushButton(QStringLiteral("Create your own Driver, Command or both"));
        welcomeLayout->addWidget(welcomeCreate_); welcomeLayout->addStretch();
        authoring_ = new AuthoringWidget(nullptr, settingsFormat);
        pages_->addWidget(welcome); pages_->addWidget(authoring_); pages_->addWidget(body);
        shellLayout->addWidget(pages_); setCentralWidget(shell);
        auto *projectMenu = menuBar()->addMenu(QStringLiteral("Project"));
        newProject_ = projectMenu->addAction(QStringLiteral("New"));
        loadProject_ = projectMenu->addAction(QStringLiteral("Load"));
        auto *integrateMenu = menuBar()->addMenu(QStringLiteral("Integrate"));
        cliAction_ = integrateMenu->addAction(QStringLiteral("To ARTestCLI"));
        cliAction_->setEnabled(false);
        cliAction_->setStatusTip(QStringLiteral("Prepare, validate and register in a selected ARTestCLI installation."));
        connect(cliAction_, &QAction::triggered, this, [this] {
            if (integrationActive_ || authoring_->busy() || !authoring_->currentProject().valid) return;
            IntegrationDialog dialog(authoring_->currentProject(), authoring_->selectedPython(), this);
            integrationActive_ = true;
            updateNavigation();
            dialog.exec();
            integrationActive_ = false;
            updateNavigation();
        });
        auto *studioAction = integrateMenu->addAction(QStringLiteral("To ARTestStudio"));
        studioAction->setEnabled(false);
        studioAction->setStatusTip(QStringLiteral("Future integration; no actions available."));
        runAction_ = projectMenu->addAction(QStringLiteral("Run Test plan"));
        runAction_->setEnabled(false);
        connect(runAction_, &QAction::triggered, this, [this] {
            if (integrationActive_ || authoring_->busy() || !authoring_->currentProject().valid) return;
            integrationActive_ = true;
            updateNavigation();
            TestPlanDialog dialog(authoring_->currentProject(), authoring_->selectedPython(), this);
            dialog.exec();
            integrationActive_ = false;
            updateNavigation();
        });
        auto *helpMenu = menuBar()->addMenu(QStringLiteral("Help"));
        auto *about = helpMenu->addAction(QStringLiteral("About ARTestDev"));
        connect(about, &QAction::triggered, this, [this] {
            QMessageBox::about(this, QStringLiteral("About ARTestDev"),
                QStringLiteral("ARTestDev\nThe Art of Testing\n\n"
                               "Tool for creating and editing Python/C++ driver and command projects.\n"
                               "Integrate → To ARTestCLI prepares, validates and registers without executing Test plans."));
        });
        menuBar()->hide();
        connect(pages_, &QStackedWidget::currentChanged, this, [this](int page) {
            menuBar()->setVisible(page != 0);
        });
        const auto showNewProject = [this] {
            authoring_->newProject();
            pages_->setCurrentIndex(1);
            authoring_->activate();
        };
        connect(newProject_, &QAction::triggered, this, showNewProject);
        connect(welcomeCreate_, &QPushButton::clicked, this, showNewProject);
        connect(loadProject_, &QAction::triggered, this, [this] {
            const QString folder = QFileDialog::getExistingDirectory(this, QStringLiteral("Load project"));
            if (!folder.isEmpty()) {
                pages_->setCurrentIndex(2);
                openProject(folder);
            }
        });
        connect(authoring_, &AuthoringWidget::busyChanged, this, [this] { updateNavigation(); });
        connect(chooseProject, &QPushButton::clicked, this, [this] {
            const QString folder = QFileDialog::getExistingDirectory(this, QStringLiteral("Open existing project"));
            if (!folder.isEmpty()) openProject(folder);
        });
        connect(recheck_, &QPushButton::clicked, this, [this] {
            if (process_.busy() || projectWatcher_.isRunning() || kitWatcher_.isRunning()) return;
            const QString projectPath = projectPath_->text();

            if (!projectPath.isEmpty()) openProject(projectPath);
            openSdk();
        });
        connect(&projectWatcher_, &QFutureWatcher<Project>::finished, this, [this] {
            project_ = projectWatcher_.result();
            if (project_.valid) {
                authoring_->open(project_);
                authoring_->activate();
                pages_->setCurrentIndex(1);
            }
            updateView();
            checkPython();
        });
        connect(&kitWatcher_, &QFutureWatcher<Kit>::finished, this, [this] {
            kit_ = kitWatcher_.result();
            updateView();
            checkPython();
        });
        connect(&process_, &ProcessAdapter::completed, this, [this](const ProcessResult &result) {
            check_.accept(activeRun_, result);
            updateView();
        });
        connect(&process_, &ProcessAdapter::settled, this, [this] { updateView(); });
    }

    void openProject(const QString &path) {
        if (projectWatcher_.isRunning()) return;
        // Explicit Load/recheck starts a new inspection, including repeated diagnostics.
        clearedDiagnostics_.clear();
        diagnosticSnapshot_.clear();
        openSdk();
        check_.selectionChanged();
        process_.cancel();
        project_ = {};
        projectPath_->setText(path);
        status_->setText(QStringLiteral("Inspecting project…"));
        recheck_->setEnabled(false);
        projectWatcher_.setFuture(QtConcurrent::run([path] { return inspectProject(path); }));
        updateNavigation();
    }
    void openSdk() {
        if (kitWatcher_.isRunning()) return;
        check_.selectionChanged();
        process_.cancel();
        kit_ = {};

        status_->setText(QStringLiteral("Verifying kit inventory…"));
        recheck_->setEnabled(false);
        kitWatcher_.setFuture(QtConcurrent::run([] { return installedSdk(); }));
        updateNavigation();
    }
protected:
    void closeEvent(QCloseEvent *event) override {
        if (integrationActive_ || !authoring_->canClose() || projectWatcher_.isRunning() || kitWatcher_.isRunning()) {
            statusBar()->showMessage(QStringLiteral("Wait for the operation to finish before closing ARTestDev."));
            event->ignore();
        } else event->accept();
    }
private:
    void updateNavigation() {
        const bool busy = integrationActive_ || authoring_->busy() || projectWatcher_.isRunning() || kitWatcher_.isRunning() || process_.busy();
        cliAction_->setEnabled(!busy && authoring_->currentProject().valid);
        runAction_->setEnabled(!busy && !integrationActive_ && authoring_->currentProject().valid);
        newProject_->setEnabled(!busy);
        loadProject_->setEnabled(!busy);
        welcomeCreate_->setEnabled(!busy);
    }
    void updateView() {
        updateNavigation();
        const QString tool = project_.language == QStringLiteral("cpp") ? project_.msbuild : project_.python;
        QStringList summary;
        if (projectPath_->text().isEmpty()) summary << QStringLiteral("Project: not selected.");
        else if (project_.name.isEmpty()) summary << QStringLiteral("Project: not recognized.");
        else summary << QStringLiteral("%1 | %2 | %3 | extension %4")
            .arg(project_.name, project_.language, project_.variant, project_.extensionId);

        if (kit_.version.isEmpty()) summary << QStringLiteral("Kit: not recognized.");
        else summary << QStringLiteral("Kit %1 | native SDK %2").arg(kit_.version, kit_.nativeSdk);
        if (!tool.isEmpty()) summary << QStringLiteral("Local tool: %1").arg(tool);
        summary_->setText(summary.join('\n'));
        QStringList lines = project_.diagnostics;
        lines.append(project_.presentation);
        lines.append(kit_.diagnostics);
        for (const QString &item : project_.prerequisites)
            lines << QStringLiteral("Authoring prerequisite: %1").arg(item);
        for (const QString &item : project_.targetDiagnostics)
            lines << QStringLiteral("ARTestCLI (separate installation): %1").arg(item);
        if (project_.valid)
            lines << QStringLiteral("ARTestCLI: opening a project does not validate or require the destination installation.");
        if (project_.valid && kit_.valid)
            lines << QStringLiteral("Portable configuration and local inventory are valid; tools and destination are checked separately.");
        const CheckResult &check = check_.result();
        if (project_.language == QStringLiteral("python")) {
            switch (check.status) {
            case CheckStatus::Pending: lines << QStringLiteral("Python check: pending; the environment has not been prepared."); break;
            case CheckStatus::Ready: lines << QStringLiteral("Python check: successful (read-only). The environment has not been prepared."); break;
            case CheckStatus::Missing: lines << QStringLiteral("Python check: missing or incompatible prerequisite."); break;
            case CheckStatus::Failed: lines << QStringLiteral("Python check: failed; not ready."); break;
            case CheckStatus::Blocked: lines << QStringLiteral("Python check: blocked; wait or check again manually."); break;
            case CheckStatus::NotRequired: lines << QStringLiteral("Python check: not checked yet."); break;
            }
            lines.append(check.diagnostics);
            for (const QString &item : check.targetDiagnostics)
                lines << QStringLiteral("ARTestCLI (separate installation): %1").arg(item);
        } else if (project_.language == QStringLiteral("cpp")) {
            lines << QStringLiteral("Python is not required to inspect this C++ project.");
            if (project_.prerequisites.isEmpty() && !project_.msbuild.isEmpty())
                lines << QStringLiteral("MSBuild found; the C++ compiler, toolset and Windows SDK have not yet been verified for building.");
        }
        if (lines.isEmpty()) {
            if (projectPath_->text().isEmpty()) lines << QStringLiteral("Valid kit. Select an existing project to continue.");

            else if (project_.valid && kit_.valid) lines << QStringLiteral("Configuration and inventory are valid for inspection.");
        }
        diagnosticSnapshot_ = lines;
        QStringList visible;
        for (const auto &message : lines) if (!clearedDiagnostics_.contains(message)) visible.append(message);
        // Inspection refreshes are snapshots; a repaint must not undo the user's Clear.
        {
            const QSignalBlocker rendering(diagnostics_);
            diagnostics_->setPlainText(visible.join(QStringLiteral("\n\n")));
        }
        if (process_.terminationUnconfirmed()) status_->setText(QStringLiteral("Termination unconfirmed; another check is blocked."));
        else if (process_.busy()) status_->setText(QStringLiteral("Check in progress; the interface remains available."));
        else status_->setText(QStringLiteral("Inspection finished."));
        recheck_->setEnabled(!process_.busy() && !projectWatcher_.isRunning() && !kitWatcher_.isRunning() &&
                             !projectPath_->text().isEmpty());
    }
    void checkPython() {
        if (project_.language != QStringLiteral("python") || project_.root.isEmpty()) return;
        if (!project_.valid || !kit_.valid) {
            check_.set(CheckStatus::Blocked, {QStringLiteral("Open a valid portable project. If SDK resources are missing, repair or reinstall ARTestDev and check again.")});
        } else if (!QFileInfo(project_.python).isExecutable()) {
            check_.set(CheckStatus::Missing, {QStringLiteral("Compatible Python is missing: install CPython 3.13 Windows x64 with GIL and configure its local path, then click Check again.")});
        } else if (process_.busy()) {
            check_.set(CheckStatus::Blocked, {QStringLiteral("The previous process has not exited yet; wait and click Check again.")});
        } else {
            const quint64 token = check_.begin();
            if (process_.start(project_.python, {QStringLiteral("-I"), QStringLiteral("-B"), kit_.projectTool,
                                                 QStringLiteral("check"), project_.root}, 30000)) activeRun_ = token;
            else check_.set(CheckStatus::Blocked, {QStringLiteral("Could not start another check. Click Check again later.")});
        }
        updateView();
    }
    QLineEdit *projectPath_ = nullptr;

    QLabel *summary_ = nullptr;
    QLabel *status_ = nullptr;
    QPushButton *recheck_ = nullptr;
    QPlainTextEdit *diagnostics_ = nullptr;
    QStringList diagnosticSnapshot_;
    QSet<QString> clearedDiagnostics_;
    QFutureWatcher<Project> projectWatcher_;
    QFutureWatcher<Kit> kitWatcher_;
    Project project_;
    Kit kit_;
    CheckTracker check_;
    quint64 activeRun_ = 0;
    ProcessAdapter process_;
    AuthoringWidget *authoring_ = nullptr;
    QStackedWidget *pages_ = nullptr;
    QAction *newProject_ = nullptr, *loadProject_ = nullptr, *cliAction_ = nullptr, *runAction_ = nullptr;
    QPushButton *welcomeCreate_ = nullptr;
    bool integrationActive_ = false;
};

#ifndef ARTESTDEV_WINDOW_TESTING
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Window window;
    window.show();
    const QStringList args = app.arguments();
    if (args.size() > 1 && args.at(1) == QStringLiteral("--smoke-ui"))
        QTimer::singleShot(500, &app, [&app] { app.exit(installedSdk().valid ? 0 : 2); });
    return app.exec();
}

#endif
