#pragma once

#include "INoiseReducer.h"

#include <QByteArray>
#include <QAudioFormat>

#include <memory>
#include <vector>

struct DenoiseState;

class RnNoiseReducer final : public INoiseReducer
{
public:
    RnNoiseReducer();
    ~RnNoiseReducer() override;

    QString id() const override;
    QString displayName() const override;
    QString description() const override;
    bool supportsFormat(const QAudioFormat &format) const override;

    void reset(const QAudioFormat &format) override;
    void process(const QByteArray &input, QByteArray &output) override;

private:
    struct DenoiseStateDeleter
    {
        void operator()(DenoiseState *state) const;
    };

    using DenoiseStatePtr = std::unique_ptr<DenoiseState, DenoiseStateDeleter>;

    static constexpr int kRequiredSampleRate = 48000;
    static constexpr int kRequiredChannelCount = 1;

    DenoiseStatePtr m_state;
    QAudioFormat m_format;
    QByteArray m_pendingInput;
    std::vector<float> m_inputFrame;
    std::vector<float> m_outputFrame;
    int m_frameSize = 0;
};
