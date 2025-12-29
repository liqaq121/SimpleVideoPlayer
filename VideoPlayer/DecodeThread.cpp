#include "DecodeThread.h"

#include <QImage>
#include <QDebug>

DecodeThread::DecodeThread(const QString& filePath, QQueue<QImage>& queue, QMutex& mutex, QWaitCondition& cond, QObject *parent)
    : QThread(parent),
    queue(queue),
    mutex(mutex),
    cond(cond),
    m_filePath(filePath),
    fmtCtx(nullptr),
    codecCtx(nullptr),
    frame(nullptr),
    res(nullptr),
    isRunning(true),
    isPausing(false)
{
}

DecodeThread::~DecodeThread()
{
    if (fmtCtx) {
        avformat_close_input(&fmtCtx);
    }
    if (codecCtx) {
        avcodec_free_context(&codecCtx);
    }
    if (frame) {
        av_frame_free(&frame);
    }
    if (res) {
        av_frame_free(&res);
    }
}

void DecodeThread::run()
{
    std::string a = m_filePath.toStdString();
    const char* inFile = a.c_str();
    int ret = avformat_open_input(&fmtCtx, inFile, nullptr, nullptr);
    if (ret < 0) {
        qWarning() << "Could not open video file";
        return;
    }

    ret = avformat_find_stream_info(fmtCtx, nullptr);
    if (ret < 0) {
        qWarning() << "Could not find stream information";
        return;
    }

    videoStreamIndex = -1;
    for (int i = 0; i < fmtCtx->nb_streams; ++i) {
        if (fmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex = i;
            break;
        }
    }

    if (videoStreamIndex == -1) {
        qWarning() << "No video stream found";
        return;
    }

    AVStream* videoStream = fmtCtx->streams[videoStreamIndex];
    emit sendFPS(av_q2d(videoStream->avg_frame_rate));
    qDebug() << av_q2d(videoStream->avg_frame_rate);

    const AVCodec* codec = avcodec_find_decoder(videoStream->codecpar->codec_id);
    codecCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecCtx, videoStream->codecpar);
    codecCtx->codec_tag = 0;
    avcodec_open2(codecCtx, codec, nullptr);

    frame = av_frame_alloc();
    frame->width = codecCtx->width;
    frame->height = codecCtx->height;
    frame->format = codecCtx->pix_fmt;
    av_frame_get_buffer(frame, 0);

    // For decoding video and sending frames
    AVPacket pkt;
    av_init_packet(&pkt);
    while (isRunning && av_read_frame(fmtCtx, &pkt) >= 0) {
        if (pkt.stream_index == videoStreamIndex) {
            ret = avcodec_send_packet(codecCtx, &pkt);
            if (ret < 0) {
                av_packet_unref(&pkt);
                continue;
            }

            while (ret >= 0)
            {
                mutex.lock();
                while (isPausing) {
                    cond.wait(&mutex);  // Wait until producer produces data
                    isPausing = false;
                }
                mutex.unlock();
               
                av_frame_make_writable(frame);
                ret = avcodec_receive_frame(codecCtx, frame);
                if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
                    av_packet_unref(&pkt);
                    continue;
                }
                else if (ret < 0)
                {
                    av_packet_unref(&pkt);
                    return;
                }

                // Convert to BGR
                res = av_frame_alloc();
                res->width = frame->width;
                res->height = frame->height;
                res->format = AV_PIX_FMT_BGR24;
                av_frame_get_buffer(res, 0);

                SwsContext* swsCtx = sws_getContext(frame->width, frame->height, (AVPixelFormat)frame->format, res->width, res->height, AV_PIX_FMT_BGR24, SWS_BICUBIC, nullptr, nullptr, nullptr);
                sws_scale(swsCtx, frame->data, frame->linesize, 0, frame->height, res->data, res->linesize);
                sws_freeContext(swsCtx);

                if (res->width * 3 != res->linesize[0])
                {
                    for (int i = 1; i < res->height; i++)
                    {
                        std::memmove(res->data[0] + i * 3 * res->width, res->data[0] + i * res->linesize[0], res->width * 3);
                    }
                }
             
                // Create QImage
                QImage img = QImage(res->data[0], res->width, res->height, QImage::Format_BGR888).copy();
                enqueue(std::move(img));

                av_packet_unref(&pkt);
                av_frame_free(&res);
            }
        }
    }
}

void DecodeThread::stop()
{
    mutex.lock();
    isRunning = false;
    mutex.unlock();
}

void DecodeThread::pause()
{
    mutex.lock();
    isPausing = true;
    mutex.unlock();
}

void DecodeThread::enqueue(QImage&& img)
{
    mutex.lock();
    queue.enqueue(img);
    mutex.unlock();
}
