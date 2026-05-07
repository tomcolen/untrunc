#pragma once

#include <QObject>
#include <QString>
#include "../mp4.h"
#include "../log.h"

enum class WorkerOp { Repair, Info, Analyze };

struct WorkerParams {
    QString             okFile;
    QString             corruptFile;
    QString             outputFile;
    Mp4::MdatStrategy   mdatStrategy = Mp4::FIRST;
    bool                skipZeros    = true;
    bool                drifting     = false;
    WorkerOp            operation    = WorkerOp::Repair;
    Logger::Level       logLevel     = Logger::INFO;
};

class RepairWorker : public QObject {
    Q_OBJECT
public:
    explicit RepairWorker(QObject *parent = nullptr);

    void setParams(const WorkerParams &p);

public slots:
    void run();

signals:
    void finished(bool success, const QString &message);
    void logLine(const QString &line);

private:
    WorkerParams m_params;
};
