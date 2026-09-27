#include "MainWindow.h"

#include "ThreadController.h"

namespace dtp {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    _runButton = new QPushButton("Spawn Worker", this);
    _runButton->move(10, 10);
    connect(_runButton, &QPushButton::clicked, this, &MainWindow::spawnWorker);

    _stopButton = new QPushButton("kill Worker", this);
    _stopButton->move(200, 10);
    connect(_stopButton, &QPushButton::clicked, this, &MainWindow::killWorker);
}

void MainWindow::spawnWorker() {
    _controller.spawnWorker();
    _controller.wait();
}

void MainWindow::killWorker() {
    _controller.killWorker();
}

}  // namespace dtp
