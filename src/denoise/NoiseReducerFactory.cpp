#include "NoiseReducerFactory.h"

#include "BypassNoiseReducer.h"
#include "DeepFilterNetRuntimeReducer.h"
#ifdef DENOISE_HAVE_SPEEXDSP
#include "SpeexDspNoiseReducer.h"
#endif
#ifdef DENOISE_HAVE_RNNOISE
#include "RnNoiseReducer.h"
#endif

QVector<NoiseReducerDescriptor> availableNoiseReducers()
{
    return {
        {
            QStringLiteral("bypass"),
            QStringLiteral("Bypass"),
            QStringLiteral("Pass audio through unchanged. The denoiser interface is wired for future AI models."),
            true,
        },
#ifdef DENOISE_HAVE_RNNOISE
        {
            QStringLiteral("rnnoise"),
            QStringLiteral("RNNoise Speech"),
            QStringLiteral("Local recurrent neural-network speech noise reduction for 48 kHz mono audio."),
            true,
        },
#endif
#ifdef DENOISE_HAVE_SPEEXDSP
        {
            QStringLiteral("speexdsp"),
            QStringLiteral("SpeexDSP Noise Suppressor"),
            QStringLiteral("Low-compute non-AI noise suppression for mono 16-bit PCM audio."),
            true,
        },
#endif
        {
            QStringLiteral("deepfilternet"),
            QStringLiteral("DeepFilterNet"),
            QStringLiteral("Runtime-loaded DeepFilterNet adapter. Uses libdeepfilter when available; set DENOISE_DF_LIB and DENOISE_DF_MODEL_DEEPFILTERNET."),
            true,
        },
        {
            QStringLiteral("deepfilternet3"),
            QStringLiteral("DeepFilterNet3"),
            QStringLiteral("Runtime-loaded DeepFilterNet3 adapter. Uses libdeepfilter when available; set DENOISE_DF_LIB and DENOISE_DF_MODEL_DEEPFILTERNET3."),
            true,
        },
    };
}

std::unique_ptr<INoiseReducer> createNoiseReducer(const QString &id)
{
    if (id == QStringLiteral("bypass")) {
        return std::make_unique<BypassNoiseReducer>();
    }

#ifdef DENOISE_HAVE_RNNOISE
    if (id == QStringLiteral("rnnoise")) {
        return std::make_unique<RnNoiseReducer>();
    }
#endif

#ifdef DENOISE_HAVE_SPEEXDSP
    if (id == QStringLiteral("speexdsp")) {
        return std::make_unique<SpeexDspNoiseReducer>();
    }
#endif

    if (id == QStringLiteral("deepfilternet")) {
        return std::make_unique<DeepFilterNetRuntimeReducer>(DeepFilterNetRuntimeReducer::Model::DeepFilterNet);
    }

    if (id == QStringLiteral("deepfilternet3")) {
        return std::make_unique<DeepFilterNetRuntimeReducer>(DeepFilterNetRuntimeReducer::Model::DeepFilterNet3);
    }

    return nullptr;
}
