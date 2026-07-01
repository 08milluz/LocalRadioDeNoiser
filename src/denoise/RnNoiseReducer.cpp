#include "RnNoiseReducer.h"

#include <rnnoise.h>

#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace {
qint16 clampToInt16(float sample)
{
    const float rounded = std::round(sample);
    const float clamped = std::clamp(rounded, -32768.0f, 32767.0f);
    return static_cast<qint16>(clamped);
}
}

RnNoiseReducer::RnNoiseReducer() = default;

RnNoiseReducer::~RnNoiseReducer() = default;

QString RnNoiseReducer::id() const
{
    return QStringLiteral("rnnoise");
}

QString RnNoiseReducer::displayName() const
{
    return QStringLiteral("RNNoise Speech");
}

QString RnNoiseReducer::description() const
{
    return QStringLiteral("Local neural-network speech denoising for 48 kHz mono audio.");
}

bool RnNoiseReducer::supportsFormat(const QAudioFormat &format) const
{
    return format.sampleRate() == kRequiredSampleRate
        && format.channelCount() == kRequiredChannelCount
        && format.sampleFormat() == QAudioFormat::Int16;
}

void RnNoiseReducer::reset(const QAudioFormat &format)
{
    m_state.reset();
    m_format = format;
    m_pendingInput.clear();
    m_inputFrame.clear();
    m_outputFrame.clear();
    m_frameSize = 0;

    if (!supportsFormat(format)) {
        return;
    }

    m_state.reset(rnnoise_create(nullptr));
    if (!m_state) {
        return;
    }

    m_frameSize = rnnoise_get_frame_size();
    m_inputFrame.resize(static_cast<size_t>(m_frameSize));
    m_outputFrame.resize(static_cast<size_t>(m_frameSize));
    m_pendingInput.reserve(m_frameSize * static_cast<int>(sizeof(qint16)) * 2);
}

void RnNoiseReducer::process(const QByteArray &input, QByteArray &output)
{
    output.clear();

    if (!m_state || m_frameSize <= 0 || !supportsFormat(m_format)) {
        output = input;
        return;
    }

    m_pendingInput.append(input);

    const int frameBytes = m_frameSize * static_cast<int>(sizeof(qint16));
    const int completeFrameCount = m_pendingInput.size() / frameBytes;
    if (completeFrameCount <= 0) {
        return;
    }

    const int outputByteCount = completeFrameCount * frameBytes;
    output.resize(outputByteCount);

    for (int frame = 0; frame < completeFrameCount; ++frame) {
        const int byteOffset = frame * frameBytes;
        const auto *inputSamples = reinterpret_cast<const qint16 *>(m_pendingInput.constData() + byteOffset);
        auto *outputSamples = reinterpret_cast<qint16 *>(output.data() + byteOffset);

        for (int sample = 0; sample < m_frameSize; ++sample) {
            m_inputFrame[static_cast<size_t>(sample)] = static_cast<float>(inputSamples[sample]);
        }

        rnnoise_process_frame(m_state.get(), m_outputFrame.data(), m_inputFrame.data());

        for (int sample = 0; sample < m_frameSize; ++sample) {
            outputSamples[sample] = clampToInt16(m_outputFrame[static_cast<size_t>(sample)]);
        }
    }

    m_pendingInput.remove(0, outputByteCount);
}

void RnNoiseReducer::DenoiseStateDeleter::operator()(DenoiseState *state) const
{
    if (state) {
        rnnoise_destroy(state);
    }
}
