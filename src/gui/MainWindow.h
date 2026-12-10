#pragma once

#include <QMainWindow>
#include <QObject>

class QLineEdit;
class QPushButton;
class QLabel;
class QProgressBar;
class QSpinBox;
class QThread;

class PipelineWorker : public QObject {
    Q_OBJECT

public:
    PipelineWorker(const QString& inputPath, const QString& outputPath,
                   size_t chunkSize, size_t queueCapacity);

signals:
    void finished(const QString& outputPath);
    void failed(const QString& message);

public slots:
    void run();

private:
    QString inputPath_;
    QString outputPath_;
    size_t chunkSize_;
    size_t queueCapacity_;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void chooseInput();
    void chooseOutput();
    void process();
    void processingFinished(const QString& outputPath);
    void processingFailed(const QString& message);

private:
    QLineEdit* inputEdit_;
    QLineEdit* outputEdit_;
    QSpinBox* chunkSizeSpin_;
    QSpinBox* queueCapacitySpin_;
    QPushButton* processButton_;
    QProgressBar* progressBar_;
    QLabel* statusLabel_;
    QThread* workerThread_;
};
