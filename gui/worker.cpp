#include "worker.h"
#include "logstreambuf.h"
#include "../mp4.h"
#include "../log.h"

#include <iostream>
#include <vector>

RepairWorker::RepairWorker(QObject *parent) : QObject(parent) {}

void RepairWorker::setParams(const WorkerParams &p) {
    m_params = p;
    m_cancelled.store(false);
}

void RepairWorker::cancel() {
    m_cancelled.store(true);
}

void RepairWorker::run() {
    // Redirect std::cout and std::cerr through our Qt signal so all
    // Logger output (which writes to std::cout) appears in the GUI log.
    auto callback = [this](const QString &line) {
        emit logLine(line);
    };
    LogStreamBuf logBuf(callback);
    std::streambuf *oldCout = std::cout.rdbuf(&logBuf);
    std::streambuf *oldCerr = std::cerr.rdbuf(&logBuf);

    Logger::log_level = m_params.logLevel;

    bool    success   = false;
    QString resultMsg;

    try {
        Mp4 mp4;
        mp4.open(m_params.okFile.toStdString());

        if (m_cancelled.load()) {
            resultMsg = "Cancelled.";
            goto done;
        }

        switch (m_params.operation) {

        case WorkerOp::Info:
            mp4.printMediaInfo();
            mp4.printAtoms();
            success   = true;
            resultMsg = "Info retrieved successfully.";
            break;

        case WorkerOp::Analyze:
            mp4.analyze(-1, false);
            success   = true;
            resultMsg = "Analysis complete.";
            break;

        case WorkerOp::Repair:
        default: {
            success = mp4.repair(
                m_params.corruptFile.toStdString(),
                m_params.mdatStrategy,
                /*begin=*/-1,
                m_params.skipZeros,
                m_params.drifting
            );

            // If auto strategy failed, try alternates
            if (!success && !m_cancelled.load() && m_params.mdatStrategy == Mp4::FIRST) {
                const std::vector<Mp4::MdatStrategy> strategies = {
                    Mp4::SAME, Mp4::SEARCH, Mp4::LAST
                };
                for (auto strategy : strategies) {
                    if (m_cancelled.load()) break;
                    Log::info << "\nTrying a different approach to locate mdat start..." << std::endl;
                    success = mp4.repair(
                        m_params.corruptFile.toStdString(),
                        strategy, -1, m_params.skipZeros
                    );
                    if (success) break;
                }
            }

            if (m_cancelled.load()) {
                resultMsg = "Cancelled.";
                goto done;
            }

            if (success) {
                mp4.saveVideo(m_params.outputFile.toStdString());
                resultMsg = QString("Repair successful!\nSaved to: %1").arg(m_params.outputFile);
            } else {
                resultMsg = "Repair failed — could not locate a valid mdat start.";
            }
            break;
        }
        }

    } catch (const std::string &e) {
        resultMsg = QString("Error: %1").arg(QString::fromStdString(e));
    } catch (const char *e) {
        resultMsg = QString("Error: %1").arg(e);
    } catch (const std::exception &e) {
        resultMsg = QString("Error: %1").arg(e.what());
    }

done:
    // Flush any buffered output before restoring
    std::cout << std::flush;
    std::cerr << std::flush;
    std::cout.rdbuf(oldCout);
    std::cerr.rdbuf(oldCerr);

    emit finished(success, resultMsg);
}
