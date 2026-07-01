#pragma once

#include "INoiseReducer.h"

#include <QString>
#include <QVector>

#include <memory>

struct NoiseReducerDescriptor
{
    QString id;
    QString displayName;
    QString description;
    bool available = false;
};

QVector<NoiseReducerDescriptor> availableNoiseReducers();
std::unique_ptr<INoiseReducer> createNoiseReducer(const QString &id);
