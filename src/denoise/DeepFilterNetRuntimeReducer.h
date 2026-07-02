#pragma once

#include "INoiseReducer.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QLibrary>
#include <QtGlobal>

#include <memory>
#include <utility>
#include <vector>

class DeepFilterNetRuntimeReducer final : public INoiseReducer
{
public:
    enum class Model
    {
        DeepFilterNet,
        DeepFilterNet3,
    };

    explicit DeepFilterNetRuntimeReducer(Model model);
    ~DeepFilterNetRuntimeReducer() override;

    QString id() const override;
    QString displayName() const override;
    QString description() const override;
    bool supportsFormat(const QAudioFormat &format) const override;

    void reset(const QAudioFormat &format) override;
    void process(const QByteArray &input, QByteArray &output) override;

private:
    using DfCreateFn = void *(*)(const char *path, float attenLim, const char *logLevel);
    using DfGetFrameLengthFn = size_t (*)(void *state);
    using DfSetPostFilterBetaFn = void (*)(void *state, float beta);
    using DfProcessFrameFn = float (*)(void *state, float *input, float *output);
    using DfFreeFn = void (*)(void *state);

    struct StateDeleter
    {
        DfFreeFn freeFn = nullptr;

        void operator()(void *state) const
        {
            if (state && freeFn) {
                freeFn(state);
            }
        }
    };

    using StatePtr = std::unique_ptr<void, StateDeleter>;

    static constexpr int kRequiredSampleRate = 48000;
    static constexpr int kRequiredChannelCount = 1;

    QString modelName() const;
    QString defaultModelFileName() const;
    QString modelEnvVarName() const;
    QString findRuntimeLibraryPath() const;
    QString findModelPath() const;
    bool loadRuntime();
    void resetRuntime();
    void setStatus(QString message);

    Model m_model;
    QAudioFormat m_format;
    QLibrary m_library;
    DfCreateFn m_dfCreate = nullptr;
    DfGetFrameLengthFn m_dfGetFrameLength = nullptr;
    DfSetPostFilterBetaFn m_dfSetPostFilterBeta = nullptr;
    DfProcessFrameFn m_dfProcessFrame = nullptr;
    DfFreeFn m_dfFree = nullptr;
    StatePtr m_state;
    QByteArray m_pendingInput;
    std::vector<float> m_inputFrame;
    std::vector<float> m_outputFrame;
    QString m_status;
    int m_frameSamples = 0;
    bool m_ready = false;
};
