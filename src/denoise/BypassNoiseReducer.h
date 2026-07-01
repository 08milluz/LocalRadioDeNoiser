#pragma once

#include "INoiseReducer.h"

class BypassNoiseReducer final : public INoiseReducer
{
public:
    QString id() const override
    {
        return QStringLiteral("bypass");
    }

    QString displayName() const override
    {
        return QStringLiteral("Bypass");
    }

    QString description() const override
    {
        return QStringLiteral("Pass audio through unchanged.");
    }

    bool supportsFormat(const QAudioFormat &format) const override
    {
        return format.isValid();
    }

    void reset(const QAudioFormat &) override
    {
    }

    void process(const QByteArray &input, QByteArray &output) override
    {
        output = input;
    }
};
