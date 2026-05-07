#pragma once

#include <QMainWindow>
#include <QThread>
#include <QCloseEvent>
#include "worker.h"

class QLineEdit;
class QPushButton;
class QTextEdit;
class QComboBox;
class QCheckBox;
class QProgressBar;
class QLabel;
class QGroupBox;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void browseOkFile();
    void browseCorruptFile();
    void browseOutputFile();
    void startRepair();
    void startInfo();
    void startAnalyze();
    void stopOperation();
    void clearLog();
    void onWorkerFinished(bool success, const QString &message);
    void appendLog(const QString &line);

private:
    // ---- File inputs ----
    QLineEdit    *m_okEdit;
    QLineEdit    *m_corruptEdit;
    QLineEdit    *m_outputEdit;
    QPushButton  *m_okBrowse;
    QPushButton  *m_corruptBrowse;
    QPushButton  *m_outputBrowse;

    // ---- Options ----
    QComboBox    *m_mdatCombo;
    QComboBox    *m_logLevelCombo;
    QCheckBox    *m_skipZerosCheck;
    QCheckBox    *m_driftingCheck;

    // ---- Actions ----
    QPushButton  *m_repairBtn;
    QPushButton  *m_infoBtn;
    QPushButton  *m_analyzeBtn;
    QPushButton  *m_stopBtn;
    QPushButton  *m_clearLogBtn;

    // ---- Status ----
    QProgressBar *m_progressBar;
    QLabel       *m_statusLabel;

    // ---- Log output ----
    QTextEdit    *m_logEdit;

    // ---- Worker ----
    QThread      *m_thread;
    RepairWorker *m_worker;

    void setupUi();
    void startOperation(WorkerOp op);
    void forceStopThread();   // terminates thread and waits; safe to call from any state
    void setControlsEnabled(bool enabled);
    WorkerParams buildParams(WorkerOp op) const;
    QString      autoOutputPath(const QString &corruptPath) const;

protected:
    void closeEvent(QCloseEvent *event) override;
};
