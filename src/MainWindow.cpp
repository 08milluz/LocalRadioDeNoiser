#include "MainWindow.h"

#include "denoise/NoiseReducerFactory.h"

#include <QAudioDevice>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMediaDevices>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    connectSignals();
    refreshDevices();
    updateRunningState(false);
}

void MainWindow::refreshDevices()
{
    const QByteArray previousInputId = selectedInputDevice().id();
    const QByteArray previousOutputId = selectedOutputDevice().id();

    m_inputDevices = m_audioController.inputDevices();
    m_outputDevices = m_audioController.outputDevices();

    m_inputCombo->clear();
    for (const QAudioDevice &device : m_inputDevices) {
        m_inputCombo->addItem(device.description());
    }

    m_outputCombo->clear();
    for (const QAudioDevice &device : m_outputDevices) {
        m_outputCombo->addItem(device.description());
    }

    QAudioDevice inputToSelect = QMediaDevices::defaultAudioInput();
    for (const QAudioDevice &device : m_inputDevices) {
        if (device.id() == previousInputId) {
            inputToSelect = device;
            break;
        }
    }

    QAudioDevice outputToSelect = QMediaDevices::defaultAudioOutput();
    for (const QAudioDevice &device : m_outputDevices) {
        if (device.id() == previousOutputId) {
            outputToSelect = device;
            break;
        }
    }

    setComboToDevice(m_inputCombo, m_inputDevices, inputToSelect);
    setComboToDevice(m_outputCombo, m_outputDevices, outputToSelect);

    m_startStopButton->setEnabled(!m_inputDevices.isEmpty() && !m_outputDevices.isEmpty());

    if (m_inputDevices.isEmpty() || m_outputDevices.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("Connect an input and output device to begin."));
    }
}

void MainWindow::toggleStreaming()
{
    if (m_audioController.isRunning()) {
        m_audioController.stop();
        return;
    }

    m_audioController.start(selectedInputDevice(), selectedOutputDevice());
}

void MainWindow::changeNoiseReducer(int index)
{
    if (index < 0) {
        return;
    }

    const bool wasRunning = m_audioController.isRunning();
    const QAudioDevice inputDevice = selectedInputDevice();
    const QAudioDevice outputDevice = selectedOutputDevice();

    if (wasRunning) {
        m_audioController.stop();
    }

    m_audioController.setNoiseReducer(createNoiseReducer(m_modelCombo->itemData(index).toString()));

    if (wasRunning) {
        m_audioController.start(inputDevice, outputDevice);
    }
}

void MainWindow::updateRunningState(bool running)
{
    m_startStopButton->setText(running ? QStringLiteral("Stop") : QStringLiteral("Start"));
    m_inputCombo->setEnabled(!running);
    m_outputCombo->setEnabled(!running);
    m_modelCombo->setEnabled(m_modelCombo->count() > 0);
    m_refreshButton->setEnabled(!running);
}

void MainWindow::updateInputLevel(float level)
{
    m_inputLevel->setValue(static_cast<int>(level * 100.0f));
}

QAudioDevice MainWindow::selectedInputDevice() const
{
    const int index = m_inputCombo ? m_inputCombo->currentIndex() : -1;
    if (index < 0 || index >= m_inputDevices.size()) {
        return {};
    }

    return m_inputDevices.at(index);
}

QAudioDevice MainWindow::selectedOutputDevice() const
{
    const int index = m_outputCombo ? m_outputCombo->currentIndex() : -1;
    if (index < 0 || index >= m_outputDevices.size()) {
        return {};
    }

    return m_outputDevices.at(index);
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("Denoise RF Signal"));

    auto *central = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(central);

    auto *deviceGroup = new QGroupBox(QStringLiteral("Audio Devices"), central);
    auto *deviceLayout = new QFormLayout(deviceGroup);
    m_inputCombo = new QComboBox(deviceGroup);
    m_outputCombo = new QComboBox(deviceGroup);
    deviceLayout->addRow(QStringLiteral("Input"), m_inputCombo);
    deviceLayout->addRow(QStringLiteral("Output"), m_outputCombo);

    auto *processingGroup = new QGroupBox(QStringLiteral("Processing"), central);
    auto *processingLayout = new QFormLayout(processingGroup);
    m_modelCombo = new QComboBox(processingGroup);
    for (const NoiseReducerDescriptor &descriptor : availableNoiseReducers()) {
        if (!descriptor.available) {
            continue;
        }

        m_modelCombo->addItem(descriptor.displayName, descriptor.id);
        m_modelCombo->setItemData(m_modelCombo->count() - 1, descriptor.description, Qt::ToolTipRole);
    }
    m_noiseReductionCheck = new QCheckBox(QStringLiteral("Noise reduction"), processingGroup);
    m_noiseReductionCheck->setChecked(false);
    m_inputLevel = new QProgressBar(processingGroup);
    m_inputLevel->setRange(0, 100);
    m_inputLevel->setTextVisible(false);
    processingLayout->addRow(QStringLiteral("Model"), m_modelCombo);
    processingLayout->addRow(QStringLiteral("Enabled"), m_noiseReductionCheck);
    processingLayout->addRow(QStringLiteral("Input level"), m_inputLevel);

    auto *buttonLayout = new QHBoxLayout();
    m_startStopButton = new QPushButton(QStringLiteral("Start"), central);
    m_refreshButton = new QPushButton(QStringLiteral("Refresh Devices"), central);
    buttonLayout->addWidget(m_startStopButton);
    buttonLayout->addWidget(m_refreshButton);
    buttonLayout->addStretch();

    m_formatLabel = new QLabel(QStringLiteral("Format: not streaming"), central);
    m_statusLabel = new QLabel(QStringLiteral("Ready"), central);
    m_statusLabel->setWordWrap(true);

    rootLayout->addWidget(deviceGroup);
    rootLayout->addWidget(processingGroup);
    rootLayout->addLayout(buttonLayout);
    rootLayout->addWidget(m_formatLabel);
    rootLayout->addWidget(m_statusLabel);
    rootLayout->addStretch();

    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("Ready"));
}

void MainWindow::connectSignals()
{
    connect(m_startStopButton, &QPushButton::clicked, this, &MainWindow::toggleStreaming);
    connect(m_refreshButton, &QPushButton::clicked, this, &MainWindow::refreshDevices);
    connect(&m_audioController, &AudioController::devicesChanged, this, &MainWindow::refreshDevices);
    connect(&m_audioController, &AudioController::runningChanged, this, &MainWindow::updateRunningState);
    connect(&m_audioController, &AudioController::statusChanged, this, [this](const QString &message) {
        m_statusLabel->setText(message);
        statusBar()->showMessage(message);
    });
    connect(&m_audioController, &AudioController::formatChanged, m_formatLabel, &QLabel::setText);
    connect(&m_audioController, &AudioController::inputLevelChanged, this, &MainWindow::updateInputLevel);
    connect(m_noiseReductionCheck, &QCheckBox::toggled, &m_audioController, &AudioController::setNoiseReductionEnabled);
    connect(m_modelCombo, &QComboBox::currentIndexChanged, this, &MainWindow::changeNoiseReducer);
}

void MainWindow::setComboToDevice(QComboBox *combo, const QList<QAudioDevice> &devices, const QAudioDevice &device)
{
    if (!combo || device.isNull()) {
        return;
    }

    for (int i = 0; i < devices.size(); ++i) {
        if (devices.at(i).id() == device.id()) {
            combo->setCurrentIndex(i);
            return;
        }
    }
}
