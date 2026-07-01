#pragma once

#include "audio/AudioController.h"

#include <QAudioDevice>
#include <QComboBox>
#include <QLabel>
#include <QList>
#include <QMainWindow>
#include <QProgressBar>
#include <QPushButton>
#include <QCheckBox>

class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void refreshDevices();
    void toggleStreaming();
    void changeNoiseReducer(int index);
    void updateRunningState(bool running);
    void updateInputLevel(float level);

private:
    QAudioDevice selectedInputDevice() const;
    QAudioDevice selectedOutputDevice() const;
    void buildUi();
    void connectSignals();
    void setComboToDevice(QComboBox *combo, const QList<QAudioDevice> &devices, const QAudioDevice &device);

    AudioController m_audioController;
    QList<QAudioDevice> m_inputDevices;
    QList<QAudioDevice> m_outputDevices;

    QComboBox *m_inputCombo = nullptr;
    QComboBox *m_outputCombo = nullptr;
    QComboBox *m_modelCombo = nullptr;
    QCheckBox *m_noiseReductionCheck = nullptr;
    QPushButton *m_startStopButton = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_formatLabel = nullptr;
    QProgressBar *m_inputLevel = nullptr;
};
