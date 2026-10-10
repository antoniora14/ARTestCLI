#include "TestPlanDialog.h"
#include "RegistrationStore.h"
#include "DiagnosticMenu.h"
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QFileDialog>
#include <QLabel>
#include <QJsonDocument>
#include <QJsonArray>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QtConcurrentRun>
namespace ARTestDev {
TestPlanDialog::TestPlanDialog(const Project &project, const QString &python, QWidget *parent)
    : QDialog(parent), project_(project), python_(python), root_(Registration::configurationRoot()) {
    setWindowTitle("Run Test plan"); resize(850, 650);
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel("Project: " + project.root));
    auto *row = new QHBoxLayout;
    plan_ = new QLineEdit(project.plan); plan_->setObjectName("testPlanPath"); plan_->setReadOnly(true);
    pick_ = new QPushButton("Select Test plan…"); pick_->setObjectName("selectTestPlan");
    row->addWidget(plan_); row->addWidget(pick_); layout->addLayout(row);
    targets_ = new QComboBox; targets_->setObjectName("testPlanTarget"); layout->addWidget(targets_);
    mode_ = new QComboBox; mode_->setObjectName("testPlanMode"); mode_->addItems({"Integrated revision", "Local sources (isolated catalog)"}); layout->addWidget(mode_);
    configuration_ = new QComboBox(this); configuration_->setObjectName("testPlanConfiguration"); configuration_->addItems({"Release", "Debug"}); configuration_->setVisible(project.language == "cpp"); layout->addWidget(configuration_);
    timeout_ = new QSpinBox; timeout_->setRange(1, 30); timeout_->setValue(5); timeout_->setPrefix("Supervisor limit: "); timeout_->setSuffix(" min"); layout->addWidget(timeout_);
    auto *explanation = new QLabel("An exact copy of the selected Test plan is validated. The revision identifies the extension code.\n"
        "Validation does not execute steps. Local sources prepares Python or checks the existing C++ build.\n"
        "Cancelling execution terminates processes; it does not confirm cleanup or external effects.");
    explanation->setWordWrap(true); layout->addWidget(explanation);
    status_ = new QLabel("Select a destination and Test plan."); status_->setObjectName("testPlanStatus"); status_->setWordWrap(true); status_->setTextInteractionFlags(Qt::TextSelectableByMouse); layout->addWidget(status_);
    log_ = new QPlainTextEdit; log_->setObjectName("testPlanDiagnostics"); log_->setReadOnly(true); log_->document()->setMaximumBlockCount(1500); enableDiagnosticClear(log_); layout->addWidget(log_);
    row = new QHBoxLayout;
    validate_ = new QPushButton("Validate offline"); validate_->setObjectName("validateTestPlan");
    execute_ = new QPushButton("Execute validated Test plan"); execute_->setObjectName("executeTestPlan");
    cancel_ = new QPushButton("Close"); cancel_->setObjectName("cancelTestPlan");
    for (auto *button : {validate_, execute_, cancel_}) row->addWidget(button); layout->addLayout(row);
    connect(pick_, &QPushButton::clicked, this, [this] { const auto p = QFileDialog::getOpenFileName(this, "Test plan", plan_->text(), "Test plans (*.json)"); if (!p.isEmpty()) plan_->setText(p); refresh(); });
    connect(targets_, &QComboBox::currentIndexChanged, this, [this] {
        const auto p = targets_->currentData().toJsonObject();
        status_->setText("Destination: " + p.value("cli").toString() + "\nCatalog: " + p.value("catalog").toString() + "\nRevision: checked during offline validation."); refresh();
    });
    connect(mode_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(validate_, &QPushButton::clicked, this, [this] {
        TestPlanRequest r; r.project = project_; r.python = python_; r.registryRoot = root_;
        r.target = targets_->currentData().toJsonObject(); r.configuration = configuration_->currentText(); r.sources = mode_->currentIndex() == 1; r.plan = plan_->text();
        r.executionTimeoutMs = timeout_->value() * 60000;
        if (service_.start(r)) { status_->setText("Validating offline…"); refresh(); }
    });
    connect(execute_, &QPushButton::clicked, this, [this] { service_.execute(); status_->setText("Execution explicitly requested…"); refresh(); });
    connect(cancel_, &QPushButton::clicked, this, &TestPlanDialog::reject);
    connect(&service_, &TestPlanService::progress, log_, &QPlainTextEdit::appendPlainText);
    connect(&service_, &TestPlanService::validated, this, [this](const TestPlanResult &r) {
        status_->setText("VALIDATED OFFLINE; not executed yet.\nMode: " + mode_->currentText() + "\nDestination: " + targets_->currentData().toJsonObject().value("cli").toString() + "\nRevision: " + r.revision + "\nEvidence: " + r.evidence);
        log_->appendPlainText("Validation successful. Click Execute or Cancel. Authorization expires in 10 minutes."); refresh();
    });
    connect(&service_, &TestPlanService::completed, this, [this](const TestPlanResult &r) {
        const auto processState = r.process.status;
        QString outcome = r.executed ? "Execution finished" : "Not executed";
        if (r.executed && (processState == ProcessResult::Status::Cancelled || processState == ProcessResult::Status::Timeout || processState == ProcessResult::Status::OutputLimit || processState == ProcessResult::Status::TerminationUnconfirmed)) outcome = "Execution interrupted; effects/cleanup NOT confirmed";
        bool uncertain = false;
        for (const auto &step : r.report.value("steps").toArray()) uncertain |= step.toObject().value("outcome").toObject().value("indeterminate").toBool();
        status_->setText(outcome + "\nEngine status: " + r.report.value("status").toString("no result") +
            (uncertain ? "\nINDETERMINATE EFFECT: inspect before another execution." : QString()) +
            "\nEngine summary: " + QString::fromUtf8(QJsonDocument(r.report.value("summary").toObject()).toJson(QJsonDocument::Compact)) +
            "\nRevision: " + r.revision + "\nCLI exit: " + QString::number(r.process.exitCode) + "\nEvidence: " + r.evidence);
        log_->appendPlainText(r.diagnostic); refresh();
    });
    connect(&discovery_, &QFutureWatcher<QJsonObject>::finished, this, [this] {
        try {
            const auto registry = discovery_.result(); const auto profiles = registry.value("profiles").toObject();
            int selected = -1;
            for (auto it = profiles.begin(); it != profiles.end(); ++it) { auto p = it.value().toObject(); p["name"] = it.key(); targets_->addItem(it.key() + " — " + p.value("cli").toString(), p); if (registry.value("selected") == it.key()) selected = targets_->count() - 1; }
            targets_->setCurrentIndex(selected);
            if (profiles.isEmpty()) log_->appendPlainText("No installation profile found. Use Integrate → To ARTestCLI to select and register a destination.");
        } catch (const std::exception &e) { log_->appendPlainText(QString::fromUtf8(e.what())); }
        refresh();
    });
    const auto root = root_; discovery_.setFuture(QtConcurrent::run([root] { return Registration::registry(root); })); refresh();
}
void TestPlanDialog::refresh() {
    const bool busy = service_.busy() || discovery_.isRunning();
    targets_->setEnabled(!busy); mode_->setEnabled(!busy); configuration_->setEnabled(!busy);
    timeout_->setEnabled(!busy);
    pick_->setEnabled(!busy); validate_->setEnabled(!busy && targets_->currentIndex() >= 0 && !plan_->text().isEmpty());
    execute_->setEnabled(service_.ready()); cancel_->setText(service_.busy() ? "Cancel and wait" : "Close");
}
void TestPlanDialog::reject() {
    if (service_.busy()) { service_.cancel(); log_->appendPlainText("Cancellation requested. Wait for confirmed exit; there is no automatic retry."); refresh(); return; }
    if (!discovery_.isRunning()) QDialog::reject();
}
}
