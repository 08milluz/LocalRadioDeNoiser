#pragma once

#include "INoiseReducer.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QtGlobal>

#include <memory>
#include <vector>

typedef struct SpeexPreprocessState_ SpeexPreprocessState;

class SpeexDspNoiseReducer final : public INoiseReducer
{
public:
    SpeexDspNoiseReducer();
    ~SpeexDspNoiseReducer() override;

    QString id() const override;
    QString displayName() const override;
    QString description() const override;
    bool supportsFormat(const QAudioFormat &format) const override;

    void reset(const QAudioFormat &format) override;
    void process(const QByteArray &input, QByteArray &output) override;

private:
    struct StateDeleter
    {
        void operator()(SpeexPreprocessState *state) const;
    };

    using StatePtr = std::unique_ptr<SpeexPreprocessState, StateDeleter>;

    static constexpr int kFrameDurationMs = 10;

    StatePtr m_state;
    QAudioFormat m_format;
    QByteArray m_pendingInput;
    std::vector<qint16> m_frame;
    int m_frameSamples = 0;
};
