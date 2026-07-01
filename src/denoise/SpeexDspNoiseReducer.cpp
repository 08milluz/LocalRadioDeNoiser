#include "SpeexDspNoiseReducer.h"

#include <speex/speex_preprocess.h>

#include <algorithm>

SpeexDspNoiseReducer::SpeexDspNoiseReducer() = default;

SpeexDspNoiseReducer::~SpeexDspNoiseReducer() = default;

QString SpeexDspNoiseReducer::id() const
{
    return QStringLiteral("speexdsp");
}

QString SpeexDspNoiseReducer::displayName() const
{
    return QStringLiteral("SpeexDSP Noise Suppressor");
}

QString SpeexDspNoiseReducer::description() const
{
    return QStringLiteral("Low-compute non-AI noise suppression using the SpeexDSP preprocessor.");
}

bool SpeexDspNoiseReducer::supportsFormat(const QAudioFormat &format) const
{
    return format.channelCount() == 1
        && format.sampleFormat() == QAudioFormat::Int16
        && format.sampleRate() > 0;
}

void SpeexDspNoiseReducer::reset(const QAudioFormat &format)
{
    m_state.reset();
    m_format = format;
    m_pendingInput.clear();
    m_frame.clear();
    m_frameSamples = 0;

    if (!supportsFormat(format)) {
        return;
    }

    m_frameSamples = std::max(1, (format.sampleRate() * kFrameDurationMs) / 1000);
    m_state.reset(speex_preprocess_state_init(m_frameSamples, format.sampleRate()));
    if (!m_state) {
        m_frameSamples = 0;
        return;
    }

    int enabled = 1;
    int disabled = 0;
    int noiseSuppressDb = -20;
    speex_preprocess_ctl(m_state.get(), SPEEX_PREPROCESS_SET_DENOISE, &enabled);
    speex_preprocess_ctl(m_state.get(), SPEEX_PREPROCESS_SET_NOISE_SUPPRESS, &noiseSuppressDb);
    speex_preprocess_ctl(m_state.get(), SPEEX_PREPROCESS_SET_AGC, &disabled);
    speex_preprocess_ctl(m_state.get(), SPEEX_PREPROCESS_SET_VAD, &disabled);

    m_frame.resize(static_cast<size_t>(m_frameSamples));
    m_pendingInput.reserve(m_frameSamples * static_cast<int>(sizeof(qint16)) * 2);
}

void SpeexDspNoiseReducer::process(const QByteArray &input, QByteArray &output)
{
    output.clear();

    if (!m_state || m_frameSamples <= 0 || !supportsFormat(m_format)) {
        output = input;
        return;
    }

    m_pendingInput.append(input);

    const int frameBytes = m_frameSamples * static_cast<int>(sizeof(qint16));
    const int completeFrameCount = m_pendingInput.size() / frameBytes;
    if (completeFrameCount <= 0) {
        return;
    }

    const int outputByteCount = completeFrameCount * frameBytes;
    output.resize(outputByteCount);

    for (int frameIndex = 0; frameIndex < completeFrameCount; ++frameIndex) {
        const int byteOffset = frameIndex * frameBytes;
        const auto *inputSamples = reinterpret_cast<const qint16 *>(m_pendingInput.constData() + byteOffset);
        auto *outputSamples = reinterpret_cast<qint16 *>(output.data() + byteOffset);

        std::copy(inputSamples, inputSamples + m_frameSamples, m_frame.begin());
        speex_preprocess_run(m_state.get(), m_frame.data());
        std::copy(m_frame.begin(), m_frame.end(), outputSamples);
    }

    m_pendingInput.remove(0, outputByteCount);
}

void SpeexDspNoiseReducer::StateDeleter::operator()(SpeexPreprocessState *state) const
{
    if (state) {
        speex_preprocess_state_destroy(state);
    }
}
