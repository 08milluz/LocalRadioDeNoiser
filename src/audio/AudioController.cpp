#include "AudioController.h"

#include "../denoise/BypassNoiseReducer.h"

#include <QAudio>
#include <QtGlobal>

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr int kTargetBufferLatencyMs = 20;
}

AudioController::AudioController(QObject *parent)
    : QObject(parent)
    , m_noiseReducer(std::make_unique<BypassNoiseReducer>())
{
    connect(&m_mediaDevices, &QMediaDevices::audioInputsChanged, this, &AudioController::devicesChanged);
    connect(&m_mediaDevices, &QMediaDevices::audioOutputsChanged, this, &AudioController::devicesChanged);
}

AudioController::~AudioController()
{
    stop();
}

QList<QAudioDevice> AudioController::inputDevices() const
{
    return QMediaDevices::audioInputs();
}

QList<QAudioDevice> AudioController::outputDevices() const
{
    return QMediaDevices::audioOutputs();
}

bool AudioController::isRunning() const
{
    return m_running;
}

QAudioFormat AudioController::activeFormat() const
{
    return m_format;
}

void AudioController::setNoiseReductionEnabled(bool enabled)
{
    m_noiseReductionEnabled = enabled;
    if (m_running) {
        emit statusChanged(streamingStatusMessage());
        return;
    }

    emit statusChanged(enabled
        ? QStringLiteral("Noise reduction enabled")
        : QStringLiteral("Noise reduction disabled"));
}

void AudioController::setNoiseReducer(std::unique_ptr<INoiseReducer> reducer)
{
    if (!reducer) {
        reducer = std::make_unique<BypassNoiseReducer>();
    }

    m_noiseReducer = std::move(reducer);

    if (m_format.isValid()) {
        m_noiseReducer->reset(m_format);
    }
}

void AudioController::start(const QAudioDevice &inputDevice, const QAudioDevice &outputDevice)
{
    stop();

    if (inputDevice.isNull()) {
        emit statusChanged(QStringLiteral("Select an audio input device."));
        return;
    }

    if (outputDevice.isNull()) {
        emit statusChanged(QStringLiteral("Select an audio output device."));
        return;
    }

    m_format = chooseFormat(inputDevice, outputDevice);
    if (!m_format.isValid()) {
        emit statusChanged(QStringLiteral("No compatible audio format found for the selected devices."));
        emit formatChanged(QStringLiteral("Format: unavailable"));
        return;
    }

    if (m_noiseReducer) {
        m_noiseReducer->reset(m_format);
    }

    m_audioSource = std::make_unique<QAudioSource>(inputDevice, m_format);
    m_audioSink = std::make_unique<QAudioSink>(outputDevice, m_format);

    const int bufferBytes = bufferBytesForLatency(m_format, kTargetBufferLatencyMs);
    if (bufferBytes > 0) {
        m_audioSource->setBufferSize(bufferBytes);
        m_audioSink->setBufferSize(bufferBytes);
    }

    connect(m_audioSource.get(), &QAudioSource::stateChanged, this, &AudioController::handleSourceStateChanged);
    connect(m_audioSink.get(), &QAudioSink::stateChanged, this, &AudioController::handleSinkStateChanged);

    m_outputIo = m_audioSink->start();
    m_inputIo = m_audioSource->start();

    if (!m_inputIo || !m_outputIo) {
        emit statusChanged(QStringLiteral("Unable to start the selected audio devices."));
        resetAudioObjects();
        return;
    }

    connect(m_inputIo, &QIODevice::readyRead, this, &AudioController::handleInputReadyRead);

    m_running = true;
    emit runningChanged(true);
    emit formatChanged(formatSummary(m_format));
    emit statusChanged(streamingStatusMessage());
}

void AudioController::stop()
{
    if (!m_audioSource && !m_audioSink) {
        return;
    }

    resetAudioObjects();

    if (m_running) {
        m_running = false;
        emit runningChanged(false);
    }

    emit inputLevelChanged(0.0f);
    emit statusChanged(QStringLiteral("Stopped"));
}

void AudioController::handleInputReadyRead()
{
    if (!m_inputIo || !m_outputIo) {
        return;
    }

    const QByteArray inputData = m_inputIo->readAll();
    if (inputData.isEmpty()) {
        return;
    }

    emit inputLevelChanged(calculatePeakLevel(inputData));

    QByteArray outputData;
    if (m_noiseReductionEnabled && m_noiseReducer && m_noiseReducer->supportsFormat(m_format)) {
        m_noiseReducer->process(inputData, outputData);
    } else {
        outputData = inputData;
    }

    writeToOutput(outputData);
}

void AudioController::handleSourceStateChanged(QAudio::State state)
{
    if (state == QAudio::StoppedState && m_audioSource && m_audioSource->error() != QAudio::NoError) {
        emit statusChanged(QStringLiteral("Audio input stopped because of an error."));
    }
}

void AudioController::handleSinkStateChanged(QAudio::State state)
{
    if (state == QAudio::StoppedState && m_audioSink && m_audioSink->error() != QAudio::NoError) {
        emit statusChanged(QStringLiteral("Audio output stopped because of an error."));
    }
}

QAudioFormat AudioController::makeFormat(int sampleRate, int channelCount, QAudioFormat::SampleFormat sampleFormat)
{
    QAudioFormat format;
    format.setSampleRate(sampleRate);
    format.setChannelCount(channelCount);
    format.setSampleFormat(sampleFormat);
    return format;
}

QString AudioController::formatSummary(const QAudioFormat &format)
{
    if (!format.isValid()) {
        return QStringLiteral("Format: unavailable");
    }

    QString sampleFormat;
    switch (format.sampleFormat()) {
    case QAudioFormat::UInt8:
        sampleFormat = QStringLiteral("8-bit unsigned PCM");
        break;
    case QAudioFormat::Int16:
        sampleFormat = QStringLiteral("16-bit PCM");
        break;
    case QAudioFormat::Int32:
        sampleFormat = QStringLiteral("32-bit PCM");
        break;
    case QAudioFormat::Float:
        sampleFormat = QStringLiteral("32-bit float");
        break;
    case QAudioFormat::Unknown:
        sampleFormat = QStringLiteral("unknown");
        break;
    }

    return QStringLiteral("Format: %1 Hz, %2 channel(s), %3")
        .arg(format.sampleRate())
        .arg(format.channelCount())
        .arg(sampleFormat);
}

int AudioController::bufferBytesForLatency(const QAudioFormat &format, int latencyMs)
{
    if (!format.isValid() || format.bytesPerFrame() <= 0 || format.sampleRate() <= 0) {
        return 0;
    }

    const int frames = std::max(1, (format.sampleRate() * latencyMs) / 1000);
    return frames * format.bytesPerFrame();
}

QAudioFormat AudioController::chooseFormat(const QAudioDevice &inputDevice, const QAudioDevice &outputDevice) const
{
    const QList<QAudioFormat> candidates = {
        makeFormat(48000, 1, QAudioFormat::Int16),
        makeFormat(48000, 1, QAudioFormat::Float),
        makeFormat(48000, 2, QAudioFormat::Int16),
        makeFormat(44100, 1, QAudioFormat::Int16),
        makeFormat(44100, 1, QAudioFormat::Float),
        makeFormat(44100, 2, QAudioFormat::Int16),
        inputDevice.preferredFormat(),
        outputDevice.preferredFormat(),
    };

    for (const QAudioFormat &candidate : candidates) {
        if (candidate.isValid()
            && inputDevice.isFormatSupported(candidate)
            && outputDevice.isFormatSupported(candidate)) {
            return candidate;
        }
    }

    return {};
}

QString AudioController::streamingStatusMessage() const
{
    if (!m_noiseReductionEnabled) {
        return QStringLiteral("Streaming audio");
    }

    if (!m_noiseReducer) {
        return QStringLiteral("Streaming audio; selected noise reducer is unavailable.");
    }

    if (!m_noiseReducer->supportsFormat(m_format)) {
        return QStringLiteral("Streaming audio; %1 is unavailable for the active stream. %2")
            .arg(m_noiseReducer->displayName(), m_noiseReducer->description());
    }

    return QStringLiteral("Streaming audio with noise reduction");
}

float AudioController::calculatePeakLevel(const QByteArray &audioData) const
{
    if (!m_format.isValid() || audioData.isEmpty()) {
        return 0.0f;
    }

    if (m_format.sampleFormat() == QAudioFormat::Int16) {
        const auto *samples = reinterpret_cast<const qint16 *>(audioData.constData());
        const qsizetype sampleCount = audioData.size() / static_cast<int>(sizeof(qint16));
        int peak = 0;

        for (qsizetype i = 0; i < sampleCount; ++i) {
            peak = std::max(peak, std::abs(static_cast<int>(samples[i])));
        }

        return static_cast<float>(peak) / static_cast<float>(std::numeric_limits<qint16>::max());
    }

    if (m_format.sampleFormat() == QAudioFormat::Float) {
        const auto *samples = reinterpret_cast<const float *>(audioData.constData());
        const qsizetype sampleCount = audioData.size() / static_cast<int>(sizeof(float));
        float peak = 0.0f;

        for (qsizetype i = 0; i < sampleCount; ++i) {
            peak = std::max(peak, std::abs(samples[i]));
        }

        return std::clamp(peak, 0.0f, 1.0f);
    }

    return 0.0f;
}

void AudioController::resetAudioObjects()
{
    if (m_audioSource) {
        m_audioSource->stop();
    }
    if (m_audioSink) {
        m_audioSink->stop();
    }

    m_inputIo = nullptr;
    m_outputIo = nullptr;
    m_audioSource.reset();
    m_audioSink.reset();
}

void AudioController::writeToOutput(const QByteArray &audioData)
{
    if (!m_audioSink || !m_outputIo || audioData.isEmpty()) {
        return;
    }

    const int bytesPerFrame = std::max(1, m_format.bytesPerFrame());
    qint64 writableBytes = m_audioSink->bytesFree();
    writableBytes -= writableBytes % bytesPerFrame;

    if (writableBytes <= 0) {
        return;
    }

    const qint64 bytesToWrite = std::min<qint64>(audioData.size(), writableBytes);
    m_outputIo->write(audioData.constData(), bytesToWrite);
}
