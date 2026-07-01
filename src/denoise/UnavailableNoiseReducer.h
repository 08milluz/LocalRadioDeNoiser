#pragma once

#include "INoiseReducer.h"

#include <utility>

class UnavailableNoiseReducer final : public INoiseReducer
{
public:
    UnavailableNoiseReducer(QString id, QString displayName, QString description)
        : m_id(std::move(id))
        , m_displayName(std::move(displayName))
        , m_description(std::move(description))
    {
    }

    QString id() const override
    {
        return m_id;
    }

    QString displayName() const override
    {
        return m_displayName;
    }

    QString description() const override
    {
        return m_description;
    }

    bool supportsFormat(const QAudioFormat &) const override
    {
        return false;
    }

    void reset(const QAudioFormat &) override
    {
    }

    void process(const QByteArray &input, QByteArray &output) override
    {
        output = input;
    }

private:
    QString m_id;
    QString m_displayName;
    QString m_description;
};
