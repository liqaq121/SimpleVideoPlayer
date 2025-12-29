#include "Widget.h"
#include "ui_Widget.h"

#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QTimer>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget())
    , decodeThread(nullptr)
{
    ui->setupUi(this);

    connect(ui->btnLoad, &QPushButton::clicked, this, [=]() {
        auto files = QFileDialog::getOpenFileNames(this);
        ui->listWidget->addItems(files);
        });
    connect(ui->listWidget, &QListWidget::itemDoubleClicked, this, [=](QListWidgetItem* item) {
        if (decodeThread)
        {
            if (decodeThread->isRunning)
            {
                decodeThread->stop();
                decodeThread->quit();
                decodeThread->wait();
            }
            delete decodeThread;
            decodeThread = nullptr;
        }
        mutex.lock();
        queue.clear();
        mutex.unlock();
        decodeThread = new DecodeThread(item->text(), queue, mutex, cond);
        decodeThread->start();
        timer.start(1000 / 30);
        });

    connect(&timer, &QTimer::timeout, this, [=]() {
        QImage img;
        mutex.lock();
        if (queue.isEmpty())
            return mutex.unlock();

        img = std::move(queue.dequeue());
        mutex.unlock();

        ui->label->setPixmap(QPixmap::fromImage(img).scaled(ui->label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        });
    connect(ui->btnPause, &QPushButton::clicked, this, [=]() {
        if (decodeThread)
            decodeThread->pause();
        timer.stop();
        });
    connect(ui->btnResume, &QPushButton::clicked, this, [=]() {
        mutex.lock();
        cond.wakeOne();
        mutex.unlock();
        timer.start(1000 / 30);
        });
}

Widget::~Widget()
{
    timer.stop();
    if (decodeThread)
    {
        if (decodeThread->isRunning)
        {
            decodeThread->stop();
            decodeThread->quit();
            decodeThread->wait();
        }
        decodeThread->deleteLater();
    }
    delete ui;
}
