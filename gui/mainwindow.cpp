#include "mainwindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QSplitter>
#include <QTextEdit>
#include <QThread>
#include <QVBoxLayout>

// ─────────────────────────────────────────────────────────────────────────────
//  Construction / destruction
// ─────────────────────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_thread(nullptr)
    , m_worker(nullptr)
{
    setupUi();
    setWindowTitle("Untrunc — MP4 Repair Tool");
    resize(780, 680);
}

MainWindow::~MainWindow() {
    forceStopThread();
}

// ─────────────────────────────────────────────────────────────────────────────
//  UI setup
// ─────────────────────────────────────────────────────────────────────────────

static QGroupBox *makeGroup(const QString &title) {
    auto *g = new QGroupBox(title);
    g->setStyleSheet("QGroupBox { font-weight: bold; }");
    return g;
}

void MainWindow::setupUi() {
    auto *central  = new QWidget(this);
    auto *mainVBox = new QVBoxLayout(central);
    mainVBox->setSpacing(8);
    mainVBox->setContentsMargins(12, 12, 12, 12);
    setCentralWidget(central);

    // ── Files group ──────────────────────────────────────────────────────────
    auto *filesGroup = makeGroup("Source Files");
    auto *filesGrid  = new QGridLayout(filesGroup);
    filesGrid->setColumnStretch(1, 1);

    auto makeBrowse = [&](const QString &label, QLineEdit *&edit, QPushButton *&btn, int row) {
        filesGrid->addWidget(new QLabel(label), row, 0, Qt::AlignRight);
        edit = new QLineEdit;
        edit->setPlaceholderText("Click Browse… to select");
        filesGrid->addWidget(edit, row, 1);
        btn = new QPushButton("Browse…");
        btn->setFixedWidth(80);
        filesGrid->addWidget(btn, row, 2);
    };

    makeBrowse("Reference (ok) MP4:", m_okEdit,      m_okBrowse,      0);
    makeBrowse("Corrupt MP4:",         m_corruptEdit, m_corruptBrowse, 1);
    makeBrowse("Output file:",         m_outputEdit,  m_outputBrowse,  2);
    m_outputEdit->setPlaceholderText("Auto-generated if left empty");

    connect(m_okBrowse,      &QPushButton::clicked, this, &MainWindow::browseOkFile);
    connect(m_corruptBrowse, &QPushButton::clicked, this, &MainWindow::browseCorruptFile);
    connect(m_outputBrowse,  &QPushButton::clicked, this, &MainWindow::browseOutputFile);

    // When corrupt changes, auto-fill output
    connect(m_corruptEdit, &QLineEdit::textChanged, this, [this](const QString &path) {
        if (m_outputEdit->text().isEmpty() || m_outputEdit->property("autoFilled").toBool()) {
            m_outputEdit->setText(autoOutputPath(path));
            m_outputEdit->setProperty("autoFilled", true);
        }
    });
    connect(m_outputEdit, &QLineEdit::textEdited, this, [this]() {
        m_outputEdit->setProperty("autoFilled", false);
    });

    mainVBox->addWidget(filesGroup);

    // ── Options group ────────────────────────────────────────────────────────
    auto *optGroup = makeGroup("Options");
    auto *optHBox  = new QHBoxLayout(optGroup);

    optHBox->addWidget(new QLabel("mdat strategy:"));
    m_mdatCombo = new QComboBox;
    m_mdatCombo->addItem("First mdat (default)",           QVariant(int(Mp4::FIRST)));
    m_mdatCombo->addItem("Same offset as reference",       QVariant(int(Mp4::SAME)));
    m_mdatCombo->addItem("Search for packet signatures",   QVariant(int(Mp4::SEARCH)));
    m_mdatCombo->addItem("Last mdat in file",              QVariant(int(Mp4::LAST)));
    optHBox->addWidget(m_mdatCombo);

    optHBox->addSpacing(20);
    optHBox->addWidget(new QLabel("Log level:"));
    m_logLevelCombo = new QComboBox;
    m_logLevelCombo->addItem("Silent",  QVariant(int(Logger::SILENT)));
    m_logLevelCombo->addItem("Error",   QVariant(int(Logger::ERROR)));
    m_logLevelCombo->addItem("Info",    QVariant(int(Logger::INFO)));
    m_logLevelCombo->addItem("Debug",   QVariant(int(Logger::DEBUG)));
    m_logLevelCombo->setCurrentIndex(2); // Info
    optHBox->addWidget(m_logLevelCombo);

    optHBox->addSpacing(20);
    m_skipZerosCheck = new QCheckBox("Skip zeros");
    m_skipZerosCheck->setChecked(true);
    optHBox->addWidget(m_skipZerosCheck);

    m_driftingCheck = new QCheckBox("Fix A/V drift");
    optHBox->addWidget(m_driftingCheck);

    optHBox->addStretch();
    mainVBox->addWidget(optGroup);

    // ── Action buttons ───────────────────────────────────────────────────────
    auto *btnRow = new QHBoxLayout;
    m_repairBtn  = new QPushButton("Repair");
    m_infoBtn    = new QPushButton("Info");
    m_analyzeBtn = new QPushButton("Analyze");
    m_clearLogBtn = new QPushButton("Clear Log");

    m_repairBtn->setMinimumWidth(110);
    m_repairBtn->setDefault(true);

    QString btnStyle =
        "QPushButton { padding: 6px 16px; border-radius: 4px; }"
        "QPushButton:disabled { color: gray; }";
    m_repairBtn->setStyleSheet(btnStyle +
        "QPushButton { background: #0078d4; color: white; font-weight: bold; }"
        "QPushButton:hover { background: #106ebe; }");
    m_infoBtn->setStyleSheet(btnStyle);
    m_analyzeBtn->setStyleSheet(btnStyle);
    m_clearLogBtn->setStyleSheet(btnStyle);

    m_stopBtn = new QPushButton("Stop");
    m_stopBtn->setEnabled(false);
    m_stopBtn->setStyleSheet(btnStyle +
        "QPushButton:enabled { background: #c42b1c; color: white; font-weight: bold; }"
        "QPushButton:enabled:hover { background: #a32012; }");

    btnRow->addWidget(m_repairBtn);
    btnRow->addWidget(m_infoBtn);
    btnRow->addWidget(m_analyzeBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addStretch();
    btnRow->addWidget(m_clearLogBtn);
    mainVBox->addLayout(btnRow);

    connect(m_repairBtn,  &QPushButton::clicked, this, &MainWindow::startRepair);
    connect(m_infoBtn,    &QPushButton::clicked, this, &MainWindow::startInfo);
    connect(m_analyzeBtn, &QPushButton::clicked, this, &MainWindow::startAnalyze);
    connect(m_stopBtn,    &QPushButton::clicked, this, &MainWindow::stopOperation);
    connect(m_clearLogBtn,&QPushButton::clicked, this, &MainWindow::clearLog);

    // ── Progress / status ────────────────────────────────────────────────────
    m_progressBar = new QProgressBar;
    m_progressBar->setRange(0, 1);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setFixedHeight(6);
    mainVBox->addWidget(m_progressBar);

    m_statusLabel = new QLabel("Ready.");
    m_statusLabel->setStyleSheet("color: gray; font-style: italic;");
    mainVBox->addWidget(m_statusLabel);

    // ── Log output ───────────────────────────────────────────────────────────
    auto *logGroup = makeGroup("Output Log");
    auto *logVBox  = new QVBoxLayout(logGroup);
    m_logEdit = new QTextEdit;
    m_logEdit->setReadOnly(true);
    m_logEdit->setFont(QFont("Menlo", 11));
    m_logEdit->setStyleSheet(
        "QTextEdit { background: #1e1e1e; color: #d4d4d4; border: 1px solid #444; }");
    logVBox->addWidget(m_logEdit);
    mainVBox->addWidget(logGroup, 1 /*stretch*/);
}

// ─────────────────────────────────────────────────────────────────────────────
//  File browser slots
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::browseOkFile() {
    QString path = QFileDialog::getOpenFileName(
        this, "Select reference (ok) MP4", QString(),
        "MP4 Files (*.mp4 *.mov *.m4v);;All Files (*)");
    if (!path.isEmpty())
        m_okEdit->setText(path);
}

void MainWindow::browseCorruptFile() {
    QString path = QFileDialog::getOpenFileName(
        this, "Select corrupt MP4", QString(),
        "MP4 Files (*.mp4 *.mov *.m4v);;All Files (*)");
    if (!path.isEmpty())
        m_corruptEdit->setText(path);
}

void MainWindow::browseOutputFile() {
    QString path = QFileDialog::getSaveFileName(
        this, "Save repaired file as", QString(),
        "MP4 Files (*.mp4);;All Files (*)");
    if (!path.isEmpty()) {
        m_outputEdit->setText(path);
        m_outputEdit->setProperty("autoFilled", false);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Action slots
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::startRepair() {
    if (m_corruptEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Missing input", "Please select a corrupt MP4 file.");
        return;
    }
    startOperation(WorkerOp::Repair);
}

void MainWindow::startInfo() {
    startOperation(WorkerOp::Info);
}

void MainWindow::startAnalyze() {
    startOperation(WorkerOp::Analyze);
}

void MainWindow::stopOperation() {
    if (!m_thread || !m_thread->isRunning())
        return;
    appendLog("─── Stop requested — terminating worker… ───\n");
    m_statusLabel->setText("Stopping…");
    m_statusLabel->setStyleSheet("color: orange; font-style: italic;");
    m_stopBtn->setEnabled(false);
    forceStopThread();
    m_progressBar->setRange(0, 1);
    m_progressBar->setValue(0);
    setControlsEnabled(true);
    m_statusLabel->setText("Stopped.");
    m_statusLabel->setStyleSheet("color: gray; font-style: italic;");
    appendLog("─── Stopped. ───\n");
}

void MainWindow::clearLog() {
    m_logEdit->clear();
}

void MainWindow::startOperation(WorkerOp op) {
    if (m_okEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Missing input", "Please select a reference (ok) MP4 file.");
        return;
    }

    setControlsEnabled(false);
    m_stopBtn->setEnabled(true);
    m_progressBar->setRange(0, 0); // indeterminate / pulsing
    m_statusLabel->setText("Working…");
    m_statusLabel->setStyleSheet("color: #0078d4; font-style: italic;");

    WorkerParams params = buildParams(op);

    // Clean up any previous worker (no-op if already null)
    forceStopThread();

    // QThread has no parent — we manage its lifetime explicitly in forceStopThread()
    m_thread = new QThread;
    m_thread->setStackSize(16 * 1024 * 1024); // 16 MB — Mp4::save() needs more than the 512 KB default
    m_worker = new RepairWorker;
    m_worker->setParams(params);
    m_worker->moveToThread(m_thread);

    connect(m_thread, &QThread::started,      m_worker, &RepairWorker::run);
    connect(m_worker, &RepairWorker::logLine,  this,     &MainWindow::appendLog,
            Qt::QueuedConnection);
    connect(m_worker, &RepairWorker::finished, this,     &MainWindow::onWorkerFinished,
            Qt::QueuedConnection);
    // NOTE: we do NOT connect finished→quit here.
    // onWorkerFinished calls m_thread->quit() explicitly, avoiding a queued
    // signal that can fire on an already-deleted QThread object.

    QString opName;
    switch (op) {
    case WorkerOp::Repair:  opName = "Repair";  break;
    case WorkerOp::Info:    opName = "Info";    break;
    case WorkerOp::Analyze: opName = "Analyze"; break;
    }
    appendLog(QString("─── %1 started at %2 ───\n")
              .arg(opName, QDateTime::currentDateTime().toString("hh:mm:ss")));

    m_thread->start();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Worker result
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::onWorkerFinished(bool success, const QString &message) {
    // Tell the thread's event loop to exit now that run() has returned.
    // Done here (not via a queued signal) so the QThread object is never
    // accessed after it has been deleted.
    if (m_thread && m_thread->isRunning())
        m_thread->quit();

    m_progressBar->setRange(0, 1);
    m_progressBar->setValue(success ? 1 : 0);
    setControlsEnabled(true);
    m_stopBtn->setEnabled(false);

    const bool cancelled = (message == "Cancelled.");
    appendLog(QString("─── Finished: %1 ───\n").arg(message));

    if (cancelled) {
        m_statusLabel->setText("Stopped.");
        m_statusLabel->setStyleSheet("color: gray; font-style: italic;");
    } else if (success) {
        m_statusLabel->setText("Done: " + message.section('\n', 0, 0));
        m_statusLabel->setStyleSheet("color: green; font-style: italic;");
    } else {
        m_statusLabel->setText("Failed: " + message.section('\n', 0, 0));
        m_statusLabel->setStyleSheet("color: red; font-style: italic;");
        QMessageBox::critical(this, "Operation failed", message);
    }
}

void MainWindow::appendLog(const QString &line) {
    // Colour-code error lines
    QString html;
    if (line.startsWith("Error") || line.contains("error", Qt::CaseInsensitive)
            || line.contains("failed", Qt::CaseInsensitive)) {
        html = "<span style='color:#f48771;'>" + line.toHtmlEscaped() + "</span>";
    } else if (line.startsWith("───")) {
        html = "<span style='color:#569cd6; font-weight:bold;'>"
               + line.toHtmlEscaped() + "</span>";
    } else {
        html = "<span style='color:#d4d4d4;'>" + line.toHtmlEscaped() + "</span>";
    }
    m_logEdit->append(html);
    // Auto-scroll
    m_logEdit->verticalScrollBar()->setValue(
        m_logEdit->verticalScrollBar()->maximum());
}

// ─────────────────────────────────────────────────────────────────────────────
//  Helpers
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setControlsEnabled(bool enabled) {
    m_okEdit->setEnabled(enabled);
    m_corruptEdit->setEnabled(enabled);
    m_outputEdit->setEnabled(enabled);
    m_okBrowse->setEnabled(enabled);
    m_corruptBrowse->setEnabled(enabled);
    m_outputBrowse->setEnabled(enabled);
    m_mdatCombo->setEnabled(enabled);
    m_logLevelCombo->setEnabled(enabled);
    m_skipZerosCheck->setEnabled(enabled);
    m_driftingCheck->setEnabled(enabled);
    m_repairBtn->setEnabled(enabled);
    m_infoBtn->setEnabled(enabled);
    m_analyzeBtn->setEnabled(enabled);
    // Stop button has the inverse state — managed separately.
}

void MainWindow::forceStopThread() {
    if (!m_thread)
        return;

    // Disconnect the finished→onWorkerFinished signal first so that if the
    // worker manages to emit finished during/after termination, our slot won't
    // run against half-destroyed state.
    if (m_worker)
        QObject::disconnect(m_worker, &RepairWorker::finished,
                            this, &MainWindow::onWorkerFinished);

    if (m_thread->isRunning()) {
        if (m_worker)
            m_worker->cancel();
        m_thread->quit();
        if (!m_thread->wait(500)) {
            m_thread->terminate();
            m_thread->wait();
        }
    }

    // Thread is no longer running — safe to delete both objects.
    // Move worker back to the main thread before deleting so Qt doesn't
    // complain about cross-thread deletion.
    if (m_worker) {
        m_worker->moveToThread(QThread::currentThread());
        delete m_worker;
        m_worker = nullptr;
    }
    delete m_thread;
    m_thread = nullptr;
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (m_thread && m_thread->isRunning()) {
        auto btn = QMessageBox::question(
            this, "Operation in progress",
            "A repair/analysis is still running.\nStop it and quit?",
            QMessageBox::Yes | QMessageBox::No);
        if (btn != QMessageBox::Yes) {
            event->ignore();
            return;
        }
        forceStopThread();
    }
    event->accept();
}

WorkerParams MainWindow::buildParams(WorkerOp op) const {
    WorkerParams p;
    p.okFile      = m_okEdit->text().trimmed();
    p.corruptFile = m_corruptEdit->text().trimmed();
    p.outputFile  = m_outputEdit->text().trimmed();
    if (p.outputFile.isEmpty())
        p.outputFile = autoOutputPath(p.corruptFile);
    p.mdatStrategy = static_cast<Mp4::MdatStrategy>(
        m_mdatCombo->currentData().toInt());
    p.skipZeros    = m_skipZerosCheck->isChecked();
    p.drifting     = m_driftingCheck->isChecked();
    p.operation    = op;
    p.logLevel     = static_cast<Logger::Level>(
        m_logLevelCombo->currentData().toInt());
    return p;
}

QString MainWindow::autoOutputPath(const QString &corruptPath) const {
    if (corruptPath.isEmpty())
        return {};
    QFileInfo fi(corruptPath);
    return fi.dir().filePath(fi.completeBaseName() + "_fixed.mp4");
}
