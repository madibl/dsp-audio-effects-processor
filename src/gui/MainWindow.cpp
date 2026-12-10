#include "MainWindow.h"

#include "../Pipeline.h"

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QThread>
#include <QVBoxLayout>

#include <exception>

PipelineWorker::PipelineWorker(const QString& inputPath, const QString& outputPath,
                               size_t chunkSize, size_t queueCapacity)
    : inputPath_(inputPath),
      outputPath_(outputPath),
      chunkSize_(chunkSize),
      queueCapacity_(queueCapacity) {}

void PipelineWorker::run() {
    try {
        Pipeline pipeline(inputPath_.toStdString(), outputPath_.toStdString(),
                          chunkSize_, queueCapacity_);
        pipeline.run();
        emit finished(outputPath_);
    } catch (const std::exception& e) {
        emit failed(QString::fromUtf8(e.what()));
    }
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      workerThread_(nullptr) {
    setWindowTitle("DSP Audio Effects Processor");
    resize(700, 360);

    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);

    auto* fileGroup = new QGroupBox("Audio files", central);
    auto* fileLayout = new QVBoxLayout(fileGroup);

    auto* inputRow = new QHBoxLayout();
    inputEdit_ = new QLineEdit(fileGroup);
    inputEdit_->setPlaceholderText("Input WAV file");
    auto* inputButton = new QPushButton("Browse...", fileGroup);
    inputRow->addWidget(inputEdit_);
    inputRow->addWidget(inputButton);
    fileLayout->addLayout(inputRow);

    auto* outputRow = new QHBoxLayout();
    outputEdit_ = new QLineEdit(fileGroup);
    outputEdit_->setPlaceholderText("Output WAV file");
    auto* outputButton = new QPushButton("Save As...", fileGroup);
    outputRow->addWidget(outputEdit_);
    outputRow->addWidget(outputButton);
    fileLayout->addLayout(outputRow);

    mainLayout->addWidget(fileGroup);

    auto* settingsGroup = new QGroupBox("Pipeline settings", central);
    auto* settingsLayout = new QHBoxLayout(settingsGroup);
    settingsLayout->addWidget(new QLabel("Chunk size:", settingsGroup));
    chunkSizeSpin_ = new QSpinBox(settingsGroup);
    chunkSizeSpin_->setRange(64, 65536);
    chunkSizeSpin_->setValue(4096);
    settingsLayout->addWidget(chunkSizeSpin_);

    settingsLayout->addWidget(new QLabel("Queue capacity:", settingsGroup));
    queueCapacitySpin_ = new QSpinBox(settingsGroup);
    queueCapacitySpin_->setRange(1, 256);
    queueCapacitySpin_->setValue(8);
    settingsLayout->addWidget(queueCapacitySpin_);
    settingsLayout->addStretch();
    mainLayout->addWidget(settingsGroup);

    processButton_ = new QPushButton("Process Audio", central);
    processButton_->setMinimumHeight(42);
    mainLayout->addWidget(processButton_);

    progressBar_ = new QProgressBar(central);
    progressBar_->setRange(0, 0);
    progressBar_->hide();
    mainLayout->addWidget(progressBar_);

    statusLabel_ = new QLabel("Select a WAV file to begin.", central);
    statusLabel_->setWordWrap(true);
    mainLayout->addWidget(statusLabel_);
    mainLayout->addStretch();

    setCentralWidget(central);

    connect(inputButton, &QPushButton::clicked, this, &MainWindow::chooseInput);
    connect(outputButton, &QPushButton::clicked, this, &MainWindow::chooseOutput);
    connect(processButton_, &QPushButton::clicked, this, &MainWindow::process);
}

void MainWindow::chooseInput() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Choose Input WAV", QString(), "WAV files (*.wav)");
    if (path.isEmpty()) return;

    inputEdit_->setText(path);
    if (outputEdit_->text().isEmpty()) {
        QFileInfo inputInfo(path);
        outputEdit_->setText(inputInfo.dir().filePath(
            inputInfo.completeBaseName() + "_filtered.wav"));
    }
    statusLabel_->setText("Ready to process.");
}

void MainWindow::chooseOutput() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Choose Output WAV", outputEdit_->text(), "WAV files (*.wav)");
    if (!path.isEmpty()) outputEdit_->setText(path);
}

void MainWindow::process() {
    if (inputEdit_->text().isEmpty()) {
        statusLabel_->setText("Please choose an input WAV file.");
        return;
    }
    if (outputEdit_->text().isEmpty()) {
        statusLabel_->setText("Please choose an output WAV file.");
        return;
    }

    workerThread_ = new QThread(this);
    auto* worker = new PipelineWorker(
        inputEdit_->text(), outputEdit_->text(),
        static_cast<size_t>(chunkSizeSpin_->value()),
        static_cast<size_t>(queueCapacitySpin_->value()));
    worker->moveToThread(workerThread_);

    connect(workerThread_, &QThread::started, worker, &PipelineWorker::run);
    connect(worker, &PipelineWorker::finished, this, &MainWindow::processingFinished);
    connect(worker, &PipelineWorker::failed, this, &MainWindow::processingFailed);
    connect(worker, &PipelineWorker::finished, workerThread_, &QThread::quit);
    connect(worker, &PipelineWorker::failed, workerThread_, &QThread::quit);
    connect(workerThread_, &QThread::finished, worker, &QObject::deleteLater);
    connect(workerThread_, &QThread::finished, workerThread_, &QObject::deleteLater);

    inputEdit_->setEnabled(false);
    outputEdit_->setEnabled(false);
    chunkSizeSpin_->setEnabled(false);
    queueCapacitySpin_->setEnabled(false);
    processButton_->setEnabled(false);
    progressBar_->show();
    statusLabel_->setText("Processing audio...");
    workerThread_->start();
}

void MainWindow::processingFinished(const QString& outputPath) {
    inputEdit_->setEnabled(true);
    outputEdit_->setEnabled(true);
    chunkSizeSpin_->setEnabled(true);
    queueCapacitySpin_->setEnabled(true);
    processButton_->setEnabled(true);
    progressBar_->hide();
    statusLabel_->setText("Done. Wrote " + outputPath);
}

void MainWindow::processingFailed(const QString& message) {
    inputEdit_->setEnabled(true);
    outputEdit_->setEnabled(true);
    chunkSizeSpin_->setEnabled(true);
    queueCapacitySpin_->setEnabled(true);
    processButton_->setEnabled(true);
    progressBar_->hide();
    statusLabel_->setText("Error: " + message);
}
