#include "DeepFilterNetRuntimeReducer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcessEnvironment>

#include <algorithm>
#include <cmath>

namespace {
qint16 floatToInt16(float sample)
{
    const float scaled = std::round(sample * 32767.0f);
    const float clamped = std::clamp(scaled, -32768.0f, 32767.0f);
    return static_cast<qint16>(clamped);
}

float int16ToFloat(qint16 sample)
{
    return static_cast<float>(sample) / 32768.0f;
}

QString appDir()
{
    return QCoreApplication::applicationDirPath();
}
}

DeepFilterNetRuntimeReducer::DeepFilterNetRuntimeReducer(Model model)
    : m_model(model)
    , m_state(nullptr, StateDeleter{})
{
    setStatus(QStringLiteral("DeepFilterNet runtime library and model are not loaded yet."));
}

DeepFilterNetRuntimeReducer::~DeepFilterNetRuntimeReducer()
{
    resetRuntime();
}

QString DeepFilterNetRuntimeReducer::id() const
{
    return m_model == Model::DeepFilterNet3
        ? QStringLiteral("deepfilternet3")
        : QStringLiteral("deepfilternet");
}

QString DeepFilterNetRuntimeReducer::displayName() const
{
    return m_model == Model::DeepFilterNet3
        ? QStringLiteral("DeepFilterNet3")
        : QStringLiteral("DeepFilterNet");
}

QString DeepFilterNetRuntimeReducer::description() const
{
    return m_status;
}

bool DeepFilterNetRuntimeReducer::supportsFormat(const QAudioFormat &format) const
{
    return m_ready
        && format.sampleRate() == kRequiredSampleRate
        && format.channelCount() == kRequiredChannelCount
        && format.sampleFormat() == QAudioFormat::Int16;
}

void DeepFilterNetRuntimeReducer::reset(const QAudioFormat &format)
{
    resetRuntime();
    m_format = format;
    m_pendingInput.clear();
    m_inputFrame.clear();
    m_outputFrame.clear();
    m_frameSamples = 0;
    m_ready = false;

    if (format.sampleRate() != kRequiredSampleRate
        || format.channelCount() != kRequiredChannelCount
        || format.sampleFormat() != QAudioFormat::Int16) {
        setStatus(QStringLiteral("%1 requires 48 kHz mono 16-bit PCM audio.").arg(displayName()));
        return;
    }

    const QString libraryPath = findRuntimeLibraryPath();
    if (libraryPath.isEmpty()) {
        setStatus(QStringLiteral("%1 needs a DeepFilterNet C runtime library. Set DENOISE_DF_LIB or place the library next to the app.").arg(displayName()));
        return;
    }

    const QString modelPath = findModelPath();
    if (modelPath.isEmpty()) {
        setStatus(QStringLiteral("%1 needs %2. Set %3 or place the model under the app's models directory.")
                .arg(displayName(), defaultModelFileName(), modelEnvVarName()));
        return;
    }

    m_library.setFileName(libraryPath);
    if (!loadRuntime()) {
        setStatus(QStringLiteral("Could not load %1 runtime from %2: %3")
                .arg(displayName(), QDir::toNativeSeparators(libraryPath), m_library.errorString()));
        return;
    }

    const QByteArray modelPathBytes = QDir::toNativeSeparators(modelPath).toUtf8();
    m_state = StatePtr(m_dfCreate(modelPathBytes.constData(), 100.0f, nullptr), StateDeleter{m_dfFree});
    if (!m_state) {
        setStatus(QStringLiteral("%1 runtime loaded, but model initialization failed.").arg(displayName()));
        return;
    }

    if (m_dfSetPostFilterBeta) {
        m_dfSetPostFilterBeta(m_state.get(), 0.02f);
    }

    m_frameSamples = static_cast<int>(m_dfGetFrameLength(m_state.get()));
    if (m_frameSamples <= 0) {
        setStatus(QStringLiteral("%1 runtime returned an invalid frame size.").arg(displayName()));
        resetRuntime();
        return;
    }

    m_inputFrame.resize(static_cast<size_t>(m_frameSamples));
    m_outputFrame.resize(static_cast<size_t>(m_frameSamples));
    m_pendingInput.reserve(m_frameSamples * static_cast<int>(sizeof(qint16)) * 2);
    m_ready = true;
    setStatus(QStringLiteral("%1 runtime loaded from %2 using %3.")
            .arg(displayName(), QDir::toNativeSeparators(libraryPath), QDir::toNativeSeparators(modelPath)));
}

void DeepFilterNetRuntimeReducer::process(const QByteArray &input, QByteArray &output)
{
    output.clear();

    if (!supportsFormat(m_format) || !m_dfProcessFrame || m_frameSamples <= 0) {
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

        for (int sample = 0; sample < m_frameSamples; ++sample) {
            m_inputFrame[static_cast<size_t>(sample)] = int16ToFloat(inputSamples[sample]);
        }

        m_dfProcessFrame(m_state.get(), m_inputFrame.data(), m_outputFrame.data());

        for (int sample = 0; sample < m_frameSamples; ++sample) {
            outputSamples[sample] = floatToInt16(m_outputFrame[static_cast<size_t>(sample)]);
        }
    }

    m_pendingInput.remove(0, outputByteCount);
}

QString DeepFilterNetRuntimeReducer::modelName() const
{
    return m_model == Model::DeepFilterNet3
        ? QStringLiteral("DeepFilterNet3")
        : QStringLiteral("DeepFilterNet");
}

QString DeepFilterNetRuntimeReducer::defaultModelFileName() const
{
    return m_model == Model::DeepFilterNet3
        ? QStringLiteral("DeepFilterNet3_onnx.tar.gz")
        : QStringLiteral("DeepFilterNet2_onnx.tar.gz");
}

QString DeepFilterNetRuntimeReducer::modelEnvVarName() const
{
    return m_model == Model::DeepFilterNet3
        ? QStringLiteral("DENOISE_DF_MODEL_DEEPFILTERNET3")
        : QStringLiteral("DENOISE_DF_MODEL_DEEPFILTERNET");
}

QString DeepFilterNetRuntimeReducer::findRuntimeLibraryPath() const
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString explicitPath = env.value(QStringLiteral("DENOISE_DF_LIB"));
    if (!explicitPath.isEmpty() && QFileInfo::exists(explicitPath)) {
        return explicitPath;
    }

#if defined(Q_OS_WIN)
    const QStringList names = {
        QStringLiteral("deepfilter.dll"),
        QStringLiteral("libdeepfilter.dll"),
        QStringLiteral("df.dll"),
        QStringLiteral("libdf.dll"),
    };
#elif defined(Q_OS_MACOS)
    const QStringList names = {
        QStringLiteral("libdeepfilter.dylib"),
        QStringLiteral("deepfilter.dylib"),
        QStringLiteral("libdf.dylib"),
        QStringLiteral("df.dylib"),
    };
#else
    const QStringList names = {
        QStringLiteral("libdeepfilter.so"),
        QStringLiteral("deepfilter.so"),
        QStringLiteral("libdf.so"),
        QStringLiteral("df.so"),
    };
#endif

    const QStringList dirs = {
        appDir(),
        QDir(appDir()).filePath(QStringLiteral("deepfilternet")),
        QDir(appDir()).filePath(QStringLiteral("lib")),
    };

    for (const QString &dir : dirs) {
        for (const QString &name : names) {
            const QString candidate = QDir(dir).filePath(name);
            if (QFileInfo::exists(candidate)) {
                return candidate;
            }
        }
    }

    return {};
}

QString DeepFilterNetRuntimeReducer::findModelPath() const
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString explicitPath = env.value(modelEnvVarName());
    if (!explicitPath.isEmpty() && QFileInfo::exists(explicitPath)) {
        return explicitPath;
    }

    const QString fallbackPath = env.value(QStringLiteral("DENOISE_DF_MODEL"));
    if (!fallbackPath.isEmpty() && QFileInfo::exists(fallbackPath)) {
        return fallbackPath;
    }

    const QStringList dirs = {
        QDir(appDir()).filePath(QStringLiteral("models")),
        QDir(appDir()).filePath(QStringLiteral("deepfilternet")),
        appDir(),
    };

    for (const QString &dir : dirs) {
        const QString candidate = QDir(dir).filePath(defaultModelFileName());
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    return {};
}

bool DeepFilterNetRuntimeReducer::loadRuntime()
{
    if (!m_library.load()) {
        return false;
    }

    m_dfCreate = reinterpret_cast<DfCreateFn>(m_library.resolve("df_create"));
    m_dfGetFrameLength = reinterpret_cast<DfGetFrameLengthFn>(m_library.resolve("df_get_frame_length"));
    m_dfSetPostFilterBeta = reinterpret_cast<DfSetPostFilterBetaFn>(m_library.resolve("df_set_post_filter_beta"));
    m_dfProcessFrame = reinterpret_cast<DfProcessFrameFn>(m_library.resolve("df_process_frame"));
    m_dfFree = reinterpret_cast<DfFreeFn>(m_library.resolve("df_free"));

    if (!m_dfCreate || !m_dfGetFrameLength || !m_dfProcessFrame || !m_dfFree) {
        m_library.unload();
        return false;
    }

    return true;
}

void DeepFilterNetRuntimeReducer::resetRuntime()
{
    m_state.reset();
    m_ready = false;
    m_dfCreate = nullptr;
    m_dfGetFrameLength = nullptr;
    m_dfSetPostFilterBeta = nullptr;
    m_dfProcessFrame = nullptr;
    m_dfFree = nullptr;

    if (m_library.isLoaded()) {
        m_library.unload();
    }
}

void DeepFilterNetRuntimeReducer::setStatus(QString message)
{
    m_status = std::move(message);
}
