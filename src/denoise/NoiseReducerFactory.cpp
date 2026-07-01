#include "NoiseReducerFactory.h"

#include "BypassNoiseReducer.h"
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

    return nullptr;
}
