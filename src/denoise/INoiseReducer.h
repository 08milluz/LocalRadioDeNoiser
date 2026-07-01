#pragma once

#include <QAudioFormat>
#include <QByteArray>
#include <QString>

class INoiseReducer
{
public:
    virtual ~INoiseReducer() = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual QString description() const = 0;
    virtual bool supportsFormat(const QAudioFormat &format) const = 0;

    virtual void reset(const QAudioFormat &format) = 0;

    // Called on the live audio path. Implementations must avoid blocking,
    // allocation-heavy work, disk I/O, and network calls.
    virtual void process(const QByteArray &input, QByteArray &output) = 0;
};
