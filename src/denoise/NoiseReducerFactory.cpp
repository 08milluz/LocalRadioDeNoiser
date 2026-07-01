#include "NoiseReducerFactory.h"

#include "BypassNoiseReducer.h"
#ifdef DENOISE_HAVE_SPEEXDSP
#include "SpeexDspNoiseReducer.h"
#endif
#include "UnavailableNoiseReducer.h"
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
            QStringLiteral("Planned external/runtime integration. The upstream deep-filter tool is file-oriented; real-time app integration still needs a packaged runtime adapter."),
            true,
        },
        {
            QStringLiteral("deepfilternet3"),
            QStringLiteral("DeepFilterNet3"),
            QStringLiteral("Planned external/runtime integration for the DeepFilterNet3 model family. Real-time app integration still needs a packaged runtime adapter."),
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
        return std::make_unique<UnavailableNoiseReducer>(
            QStringLiteral("deepfilternet"),
            QStringLiteral("DeepFilterNet"),
            QStringLiteral("DeepFilterNet is listed for planning, but this build does not include a real-time runtime adapter yet."));
    }

    if (id == QStringLiteral("deepfilternet3")) {
        return std::make_unique<UnavailableNoiseReducer>(
            QStringLiteral("deepfilternet3"),
            QStringLiteral("DeepFilterNet3"),
            QStringLiteral("DeepFilterNet3 is listed for planning, but this build does not include a real-time runtime adapter yet."));
    }

    return nullptr;
}
