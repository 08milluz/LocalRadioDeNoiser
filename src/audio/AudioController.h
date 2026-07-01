#pragma once

#include "../denoise/INoiseReducer.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QAudioSource>
#include <QIODevice>
#include <QList>
#include <QMediaDevices>
#include <QObject>
#include <QString>

#include <memory>

class AudioController final : public QObject
{
    Q_OBJECT

public:
    explicit AudioController(QObject *parent = nullptr);
    ~AudioController() override;

    QList<QAudioDevice> inputDevices() const;
    QList<QAudioDevice> outputDevices() const;

    bool isRunning() const;
    QAudioFormat activeFormat() const;

    void setNoiseReductionEnabled(bool enabled);
    void setNoiseReducer(std::unique_ptr<INoiseReducer> reducer);

public slots:
    void start(const QAudioDevice &inputDevice, const QAudioDevice &outputDevice);
    void stop();

signals:
    void devicesChanged();
    void runningChanged(bool running);
    void statusChanged(const QString &message);
    void formatChanged(const QString &message);
    void inputLevelChanged(float level);

private slots:
    void handleInputReadyRead();
    void handleSourceStateChanged(QAudio::State state);
    void handleSinkStateChanged(QAudio::State state);

private:
    static QAudioFormat makeFormat(int sampleRate, int channelCount, QAudioFormat::SampleFormat sampleFormat);
    static QString formatSummary(const QAudioFormat &format);
    static int bufferBytesForLatency(const QAudioFormat &format, int latencyMs);

    QAudioFormat chooseFormat(const QAudioDevice &inputDevice, const QAudioDevice &outputDevice) const;
    QString streamingStatusMessage() const;
    float calculatePeakLevel(const QByteArray &audioData) const;
    void resetAudioObjects();
    void writeToOutput(const QByteArray &audioData);

    QMediaDevices m_mediaDevices;
    std::unique_ptr<QAudioSource> m_audioSource;
    std::unique_ptr<QAudioSink> m_audioSink;
    QIODevice *m_inputIo = nullptr;
    QIODevice *m_outputIo = nullptr;
    std::unique_ptr<INoiseReducer> m_noiseReducer;
    bool m_noiseReductionEnabled = false;
    bool m_running = false;
    QAudioFormat m_format;
};
