#pragma once

#include <QWidget>
#include <QTimer>
#include <QWaitCondition>

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; };
QT_END_NAMESPACE

#include "DecodeThread.h"

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

private:
    Ui::Widget *ui;
    DecodeThread* decodeThread;
    QQueue<QImage> queue;
    QMutex mutex;
    QWaitCondition cond;
    QTimer timer;
    qreal fps;
};
