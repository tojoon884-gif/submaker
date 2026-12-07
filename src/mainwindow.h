#pragma once

#include <QMainWindow>
#include <QString>
#include <QStringList>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPlainTextEdit;
class QProcess;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTemporaryDir;

// Turns videos into .srt subtitle files with ffmpeg + whisper.cpp.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
    void addFiles(const QStringList& paths);

protected:
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dropEvent(QDropEvent* e) override;
    void closeEvent(QCloseEvent* e) override;

private:
    enum class Status { Waiting, Running, Done, Skipped, Failed };

    void buildUi();
    void loadSettings();
    void saveSettings();
    void refreshModels();
    void updateLanguageBox();

    QString whisperDir() const;
    QString whisperCli() const;
    QString ffmpegPath() const;
    QString modelPath() const;
    QString language() const;
    QString outputBase(const QString& video) const;  // path without ".srt"

    void start();
    void cancel();
    void nextJob();
    void startExtract();
    void startTranscribe();
    void finishJob(Status st, const QString& msg);
    void finishAll();
    void setRunning(bool running);
    void setStatus(int row, Status st);
    void log(const QString& line);
    void readFfmpeg();
    void readWhisperOut();
    void readWhisperErr();
    void setFileProgress(double fraction);  // 0..1 for the current file

    // widgets
    QListWidget* files_ = nullptr;
    QLineEdit* whisperDir_ = nullptr;
    QComboBox* model_ = nullptr;
    QComboBox* lang_ = nullptr;
    QSpinBox* threads_ = nullptr;
    QCheckBox* overwrite_ = nullptr;
    QPushButton* addBtn_ = nullptr;
    QPushButton* removeBtn_ = nullptr;
    QPushButton* clearBtn_ = nullptr;
    QPushButton* startBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;
    QProgressBar* fileBar_ = nullptr;
    QProgressBar* totalBar_ = nullptr;
    QLabel* stage_ = nullptr;
    QPlainTextEdit* log_ = nullptr;

    // run state
    QProcess* proc_ = nullptr;
    QTemporaryDir* tmp_ = nullptr;
    int job_ = -1;
    bool running_ = false;
    bool cancelled_ = false;
    double durationSec_ = 0;
    QString errBuf_, outBuf_;
    int done_ = 0, skipped_ = 0, failed_ = 0;
};
