#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <qmainwindow.h>
#include <QtWidgets/QPushButton>

#include "ThreadController.h"

namespace dtp {

class MainWindow : public QMainWindow {
    ThreadController _controller;
    QPushButton* _runButton;
    QPushButton* _stopButton;

    Q_OBJECT

   public:
    explicit MainWindow(QWidget* parent = nullptr);

   public slots:

    void spawnWorker();

    void killWorker();
};

}  // namespace dtp

#endif
