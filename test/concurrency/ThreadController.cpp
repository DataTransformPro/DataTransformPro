#include "ThreadController.h"

#include "Worker.h"
#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ThreadController", LOG_FILE());

ThreadController::ThreadController() : _workerThread(nullptr), _worker(nullptr) {
    _worker = new Worker();
    _workerThread = new QThread();
    _worker->moveToThread(_workerThread);

    connect(_workerThread, &QThread::started, _worker, &Worker::process);
    // connect(workerThread, &QThread::finished, worker, &QObject::deleteLater);

    // to prevent nasty crashes because the thread hasn’t fully shut down yet when
    // it is deleted, we connect the finished() of the thread (not the worker!)
    // to its own deleteLater() slot. This will cause the thread to be deleted only
    // after it has fully shut down.
    connect(_workerThread, &QThread::finished, _workerThread, &QThread::deleteLater);

    connect(_worker, &Worker::finished, this, &ThreadController::handleResults);
    connect(_worker, &Worker::finished, _workerThread, &QThread::quit);
    connect(_worker, &Worker::finished, _worker, &QObject::deleteLater);
}

ThreadController::~ThreadController() {
    if (!_workerThread) {
        // The thread already finished and its own finished->deleteLater (see ctor) destroyed it;
        // the Worker cleaned itself up the same way. Nothing left to wait on or delete.
        logger->info("ThreadController thread already destroyed - nothing to clean up");
        return;
    }

    if (_workerThread->isRunning()) {
        // quit() only tells the event loop to exit once the current slot call returns - it
        // cannot preempt Worker::process(), which is a single long-running slot that only
        // checks isInterruptionRequested() periodically. Without this, wait(5000) below would time out on
        // almost every shutdown that happens mid-task.
        killWorker();
        _workerThread->quit();
        logger->debug("ThreadController thread still running - cancel requested, waiting for cooperative shutdown");
        if (!_workerThread->wait(5000)) {
            // Thread is confirmed still running here - deleteLater()/delete on a running
            // QThread is the classic "QThread destroyed while running" crash hazard, so we
            // deliberately leak it. Its own finished->deleteLater connection (see ctor) will
            // still clean it up later if the worker eventually completes.
            logger->error("ThreadController thread did not stop within 5s of cancel request; leaking thread to avoid destroying a running QThread");
        }
        logger->info("ThreadController thread - destroy is OK after wait");
    } else if (!_workerThread->isFinished()) {
        // Thread was never started (spawnWorker() never called), so Worker::finished
        // never fired and the finished->deleteLater chain wired up in the ctor never
        // runs - nothing else will ever clean these up, so delete them directly here.
        logger->info("ThreadController thread never started - deleting worker/thread directly");
        delete _worker;
        delete _workerThread;
    } else
        logger->info("ThreadController thread - destroy OK");
}

void ThreadController::wait() const {
    if (!_workerThread) return;

    _workerThread->quit();
    size16 retry = 20;
    // the thread can delete itself mid-loop once it shuts down, so re-check the QPointer
    while (_workerThread && _workerThread->isRunning() && --retry > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    // No deleteLater() here: the thread's lifetime is already owned by the finished->deleteLater
    // connection wired up in the ctor. Scheduling it a second time from here would also risk
    // destroying a thread that is still running, if the retry loop above timed out - the very
    // hazard the destructor deliberately leaks the thread to avoid.
}

void ThreadController::spawnWorker() const {
    if (_workerThread) _workerThread->start();
}

void ThreadController::killWorker() const {
    // Never touch _worker here: it deleteLater()s itself on the worker thread, so a QPointer
    // check on this thread can pass and the Worker still be freed before the write. The
    // QThread lives on (and is only deleted from) this thread, so the guard below is safe.
    if (_workerThread) _workerThread->requestInterruption();
}

void ThreadController::handleResults() const {
    // std::cout << "DONE with result '" << worker->getResult() << "'\n";
}

}  // namespace dtp
