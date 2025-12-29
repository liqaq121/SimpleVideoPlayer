#pragma once

#include <QThread>
#include <QMutex>
#include <QQueue>
#include <QWaitCondition>

#include "common.h"

class DecodeThread : public QThread
{
    Q_OBJECT

public:
    DecodeThread(const QString& filePath, QQueue<QImage>& queue, QMutex& mutex, QWaitCondition& cond, QObject *parent = nullptr);
    ~DecodeThread();

    void run();
    void stop();
    void pause();

    bool isRunning;
    bool isPausing;
signals:
    void sendFPS(qreal fps);
private:
    void enqueue(QImage&& img);
private:
    QString m_filePath;
    AVFormatContext* fmtCtx;
    AVCodecContext* codecCtx;
    int videoStreamIndex;
    AVFrame* frame;
    AVFrame* res;
    QMutex& mutex;
    QWaitCondition& cond;

    QQueue<QImage>& queue;
};
