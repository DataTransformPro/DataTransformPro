#ifndef THREADCONTROLLER_H
#define THREADCONTROLLER_H
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/qthread.h>

#include "Worker.h"

namespace dtp {

class ThreadController : public QObject {
    Q_OBJECT
    // The thread deletes itself (deleteLater, from its own finished signal - see ctor) once it
    // has fully shut down, which can happen before this controller is destroyed. QPointer
    // auto-nulls itself when that happens, so every access below is guarded.
    QPointer<QThread> _workerThread;
    // Worker deletes itself (deleteLater, direct-connected on the worker thread) as soon
    // as it finishes - this can happen well before _workerThread->isRunning() turns false
    // (that transition is only delivered via a queued connection back to this thread), so
    // a raw pointer here would go dangling while isRunning() still reports true. QPointer
    // auto-nulls itself when the Worker is destroyed, so every access below is guarded.
    QPointer<Worker> _worker;

   public:
    ThreadController();

    ~ThreadController() override;

    void spawnWorker() const;

    void killWorker() const;

    void wait() const;

   public slots:

    void handleResults() const;
};

}  // namespace dtp

#endif
