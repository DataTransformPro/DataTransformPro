#ifndef WORKER_H
#define WORKER_H
#include <QtCore/QObject>
#include <chrono>
#include <mutex>
#include <string>

namespace dtp {

// this has all the logic to run in the thread - key stuff goes here

// you should NEVER allocate heap objects (using new) in the constructor here
// as this allocation is then performed on the main thread and not on the new QThread
// instance, meaning that the newly created object is then owned by the main thread and
// not the QThread instance. This will make your code fail to work. Instead, allocate
// such resources in the main function slot such as process() in this case as when that
// is called the object will be on the new thread instance and thus it will own the resource.
class Worker : public QObject {
    Q_OBJECT
    std::string _result;
    mutable std::mutex _resultMutex;                 // guards _result: written by process() on the worker
                                                     // thread, but setResult()/getResult() are plain calls
                                                     // (not queued slots) reachable from any thread
    std::chrono::milliseconds _duration{45 * 1000};  // simulated task runs for 45 seconds
   public:
    void setResult(const std::string& data);

    // safe to call any time; returns the last-known result, which is only meaningful
    // once finished() has been delivered
    std::string getResult() const;

   public slots:

    void process();

   signals:

    void finished();
};

}  // namespace dtp

#endif
