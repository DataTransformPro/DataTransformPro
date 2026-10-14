#include "Worker.h"

#include <QtCore/QThread>
#include <iostream>
#include <random>
#include <thread>

namespace dtp {

namespace {
std::string gen_random(const int len) {
    static constexpr char alphanum[] =
        "0123456789"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz";
    thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<size_t> dist(0, sizeof(alphanum) - 2);

    std::string tmp_s;
    tmp_s.reserve(len);

    for (int i = 0; i < len; ++i) {
        tmp_s += alphanum[dist(rng)];
    }
    return tmp_s;
}
}  // namespace

void Worker::setResult(const std::string& data) {
    std::lock_guard<std::mutex> lock(_resultMutex);
    _result = data;
}

std::string Worker::getResult() const {
    std::lock_guard<std::mutex> lock(_resultMutex);
    return _result;
}

void Worker::process() {
    std::chrono::milliseconds elapsed{0};
    constexpr std::chrono::milliseconds step{100};
    while (elapsed < _duration) {
        std::this_thread::sleep_for(step);
        // cancel flag lives on the QThread, not the Worker - see ThreadController::killWorker()
        if (QThread::currentThread()->isInterruptionRequested()) break;
        elapsed += step;
    }

    setResult(gen_random(5));
    emit finished();
}

}  // namespace dtp
