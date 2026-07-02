#include "../src/denoise/BypassNoiseReducer.h"
#include "../src/denoise/DeepFilterNetRuntimeReducer.h"
#include "../src/denoise/NoiseReducerFactory.h"

#include <QAudioFormat>
#include <QByteArray>
#include <QSet>
#include <QtTest/QtTest>

#include <memory>

namespace {
QAudioFormat monoInt16Format(int sampleRate)
{
    QAudioFormat format;
    format.setSampleRate(sampleRate);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    return format;
}

class EnvVarGuard
{
public:
    explicit EnvVarGuard(const char *name)
        : m_name(name)
        , m_original(qgetenv(name))
        , m_wasSet(!m_original.isNull())
    {
    }

    ~EnvVarGuard()
    {
        if (m_wasSet) {
            qputenv(m_name, m_original);
        } else {
            qunsetenv(m_name);
        }
    }

private:
    const char *m_name;
    QByteArray m_original;
    bool m_wasSet = false;
};
}

class TestNoiseReducers final : public QObject
{
    Q_OBJECT

private slots:
    void factoryListsExpectedReducers();
    void factoryCreatesEveryListedReducer();
    void factoryRejectsUnknownReducerIds();
    void bypassReducerCopiesInput();
    void deepFilterNetIsRuntimeOptional();
    void deepFilterNetRejectsUnsupportedFormats();
};

void TestNoiseReducers::factoryListsExpectedReducers()
{
    const QVector<NoiseReducerDescriptor> descriptors = availableNoiseReducers();
    QVERIFY(!descriptors.isEmpty());

    QSet<QString> ids;
    for (const NoiseReducerDescriptor &descriptor : descriptors) {
        QVERIFY2(!descriptor.id.isEmpty(), "Reducer ids must not be empty.");
        QVERIFY2(!descriptor.displayName.isEmpty(), "Reducer display names must not be empty.");
        QVERIFY2(!descriptor.description.isEmpty(), "Reducer descriptions must not be empty.");
        QVERIFY2(descriptor.available, qPrintable(QStringLiteral("%1 should be selectable.").arg(descriptor.id)));
        QVERIFY2(!ids.contains(descriptor.id), qPrintable(QStringLiteral("Duplicate reducer id: %1").arg(descriptor.id)));
        ids.insert(descriptor.id);
    }

    QVERIFY(ids.contains(QStringLiteral("bypass")));
    QVERIFY(ids.contains(QStringLiteral("deepfilternet")));
    QVERIFY(ids.contains(QStringLiteral("deepfilternet3")));

#ifdef DENOISE_HAVE_RNNOISE
    QVERIFY(ids.contains(QStringLiteral("rnnoise")));
#endif

#ifdef DENOISE_HAVE_SPEEXDSP
    QVERIFY(ids.contains(QStringLiteral("speexdsp")));
#endif
}

void TestNoiseReducers::factoryCreatesEveryListedReducer()
{
    const QVector<NoiseReducerDescriptor> descriptors = availableNoiseReducers();
    for (const NoiseReducerDescriptor &descriptor : descriptors) {
        const std::unique_ptr<INoiseReducer> reducer = createNoiseReducer(descriptor.id);
        QVERIFY2(reducer != nullptr, qPrintable(QStringLiteral("Factory did not create reducer %1").arg(descriptor.id)));
        QCOMPARE(reducer->id(), descriptor.id);
        QCOMPARE(reducer->displayName(), descriptor.displayName);
        QVERIFY(!reducer->description().isEmpty());
    }
}

void TestNoiseReducers::factoryRejectsUnknownReducerIds()
{
    const std::unique_ptr<INoiseReducer> reducer = createNoiseReducer(QStringLiteral("definitely-not-a-denoiser"));
    QVERIFY(reducer == nullptr);
}

void TestNoiseReducers::bypassReducerCopiesInput()
{
    BypassNoiseReducer reducer;
    const QAudioFormat format = monoInt16Format(48000);

    QVERIFY(reducer.supportsFormat(format));
    reducer.reset(format);

    const QByteArray input("\x01\x00\xff\x7f\x00\x80\x34\x12", 8);
    QByteArray output;
    reducer.process(input, output);

    QCOMPARE(output, input);
}

void TestNoiseReducers::deepFilterNetIsRuntimeOptional()
{
    EnvVarGuard libraryGuard("DENOISE_DF_LIB");
    EnvVarGuard modelGuard("DENOISE_DF_MODEL");
    EnvVarGuard model2Guard("DENOISE_DF_MODEL_DEEPFILTERNET");
    EnvVarGuard model3Guard("DENOISE_DF_MODEL_DEEPFILTERNET3");

    qputenv("DENOISE_DF_LIB", "Z:/path/that/should/not/exist/deepfilter.dll");
    qputenv("DENOISE_DF_MODEL", "Z:/path/that/should/not/exist/model.tar.gz");
    qputenv("DENOISE_DF_MODEL_DEEPFILTERNET", "Z:/path/that/should/not/exist/deepfilternet.tar.gz");
    qputenv("DENOISE_DF_MODEL_DEEPFILTERNET3", "Z:/path/that/should/not/exist/deepfilternet3.tar.gz");

    DeepFilterNetRuntimeReducer reducer(DeepFilterNetRuntimeReducer::Model::DeepFilterNet3);
    const QAudioFormat format = monoInt16Format(48000);
    reducer.reset(format);

    QVERIFY(!reducer.supportsFormat(format));
    QVERIFY(reducer.description().contains(QStringLiteral("runtime library"), Qt::CaseInsensitive));

    const QByteArray input("\x10\x00\x20\x00\x30\x00\x40\x00", 8);
    QByteArray output;
    reducer.process(input, output);

    QCOMPARE(output, input);
}

void TestNoiseReducers::deepFilterNetRejectsUnsupportedFormats()
{
    DeepFilterNetRuntimeReducer reducer(DeepFilterNetRuntimeReducer::Model::DeepFilterNet);
    const QAudioFormat format = monoInt16Format(44100);
    reducer.reset(format);

    QVERIFY(!reducer.supportsFormat(format));
    QVERIFY(reducer.description().contains(QStringLiteral("48 kHz"), Qt::CaseInsensitive));

    const QByteArray input("\x01\x00\x02\x00", 4);
    QByteArray output;
    reducer.process(input, output);

    QCOMPARE(output, input);
}

QTEST_MAIN(TestNoiseReducers)

#include "TestNoiseReducers.moc"
