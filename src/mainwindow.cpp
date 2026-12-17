#include "mainwindow.h"

#include <algorithm>
#include <initializer_list>

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QPlainTextEdit>
#include <QCoreApplication>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QThread>
#include <QUrl>
#include <QVBoxLayout>

namespace {
const QStringList kVideoSuffixes = {"mp4", "mkv", "avi", "mov", "webm", "m4v", "wmv", "mpg", "mpeg",
                                    "flv", "ts",  "mp3", "wav", "m4a", "flac", "ogg"};
constexpr double kExtractShare = 0.08;  // part of a file's progress bar used by ffmpeg
constexpr int kPathRole = Qt::UserRole;

double hmsToSec(const QString& h, const QString& m, const QString& s) {
    return h.toDouble() * 3600 + m.toDouble() * 60 + s.toDouble();
}
}  // namespace

MainWindow::MainWindow() {
    buildUi();
    loadSettings();
    refreshModels();
    setAcceptDrops(true);
    setRunning(false);
    setWindowTitle("SubMaker — subtitles from video with whisper.cpp");
}

// ---------------------------------------------------------------- UI

void MainWindow::buildUi() {
    // files
    files_ = new QListWidget;
    files_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    files_->setMinimumHeight(140);
    addBtn_ = new QPushButton("Add videos…");
    removeBtn_ = new QPushButton("Remove");
    clearBtn_ = new QPushButton("Clear");
    connect(addBtn_, &QPushButton::clicked, this, [this] {
        QSettings s;
        const QStringList picked = QFileDialog::getOpenFileNames(
            this, "Choose videos", s.value("lastDir", QDir::homePath()).toString(),
            "Video and audio (*." + kVideoSuffixes.join(" *.") + ");;All files (*)");
        if (picked.isEmpty()) return;
        s.setValue("lastDir", QFileInfo(picked.first()).path());
        addFiles(picked);
    });
    connect(removeBtn_, &QPushButton::clicked, this, [this] { qDeleteAll(files_->selectedItems()); });
    connect(clearBtn_, &QPushButton::clicked, files_, &QListWidget::clear);

    auto* fileBtns = new QHBoxLayout;
    fileBtns->addWidget(addBtn_);
    fileBtns->addWidget(removeBtn_);
    fileBtns->addWidget(clearBtn_);
    fileBtns->addStretch();
    auto* filesBox = new QGroupBox("Videos (or drop files here) — each gets a .srt next to it");
    auto* fl = new QVBoxLayout(filesBox);
    fl->addWidget(files_);
    fl->addLayout(fileBtns);

    // settings
    whisperDir_ = new QLineEdit;
    auto* browse = new QPushButton("Browse…");
    connect(browse, &QPushButton::clicked, this, [this] {
        QString d = QFileDialog::getExistingDirectory(this, "whisper.cpp folder", whisperDir_->text());
        if (!d.isEmpty()) { whisperDir_->setText(d); refreshModels(); }
    });
    connect(whisperDir_, &QLineEdit::editingFinished, this, &MainWindow::refreshModels);
    auto* dirRow = new QHBoxLayout;
    dirRow->addWidget(whisperDir_, 1);
    dirRow->addWidget(browse);

    model_ = new QComboBox;
    auto* rescan = new QPushButton("Rescan");
    connect(rescan, &QPushButton::clicked, this, &MainWindow::refreshModels);
    connect(model_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int) { updateLanguageBox(); });
    auto* modelRow = new QHBoxLayout;
    modelRow->addWidget(model_, 1);
    modelRow->addWidget(rescan);

    lang_ = new QComboBox;
    const QList<QPair<QString, QString>> langs = {{"English", "en"}, {"Detect automatically", "auto"},
                                                  {"Korean", "ko"},  {"Japanese", "ja"},
                                                  {"Chinese", "zh"}, {"Spanish", "es"},
                                                  {"French", "fr"},  {"German", "de"}};
    for (const auto& l : langs) lang_->addItem(l.first + " (" + l.second + ")", l.second);

    threads_ = new QSpinBox;
    threads_->setRange(1, std::max(1, QThread::idealThreadCount()));

    overwrite_ = new QCheckBox("Overwrite existing .srt files");

    auto* settingsBox = new QGroupBox("Settings");
    auto* form = new QFormLayout(settingsBox);
    form->addRow("whisper.cpp folder", dirRow);
    form->addRow("Model", modelRow);
    form->addRow("Spoken language", lang_);
    form->addRow("CPU threads", threads_);
    form->addRow(overwrite_);

    // run
    startBtn_ = new QPushButton("Generate subtitles");
    cancelBtn_ = new QPushButton("Cancel");
    startBtn_->setMinimumHeight(34);
    connect(startBtn_, &QPushButton::clicked, this, &MainWindow::start);
    connect(cancelBtn_, &QPushButton::clicked, this, &MainWindow::cancel);
    auto* runRow = new QHBoxLayout;
    runRow->addWidget(startBtn_, 1);
    runRow->addWidget(cancelBtn_);

    stage_ = new QLabel("Ready.");
    fileBar_ = new QProgressBar;
    fileBar_->setRange(0, 1000);
    fileBar_->setFormat("This file: %p%");
    totalBar_ = new QProgressBar;
    totalBar_->setFormat("All files: %v / %m");

    log_ = new QPlainTextEdit;
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(5000);
    log_->setPlaceholderText("Transcribed lines appear here as whisper works…");
    QFont mono("Monospace");
    mono.setStyleHint(QFont::TypeWriter);
    log_->setFont(mono);

    auto* central = new QWidget;
    auto* v = new QVBoxLayout(central);
    v->addWidget(filesBox);
    v->addWidget(settingsBox);
    v->addLayout(runRow);
    v->addWidget(stage_);
    v->addWidget(fileBar_);
    v->addWidget(totalBar_);
    v->addWidget(log_, 1);
    setCentralWidget(central);
    resize(820, 760);
}

// The model SubMaker picks when none was chosen yet (falls back to small.en if it isn't there).
static const char* const kDefaultModel = "ggml-large-v3-turbo-q5_0.bin";

static QString defaultWhisperDir() {
#ifdef Q_OS_WIN
    return "C:/whisper.cpp";
#else
    return QDir::homePath() + "/project/english_practice/whisper.cpp";
#endif
}

void MainWindow::loadSettings() {
    QSettings s;
    // Settings version 2 moved to the large-v3-turbo model (and C:\whisper.cpp on Windows):
    // switch to them once, then remember the user's own choices as before.
    if (s.value("settingsVersion", 1).toInt() < 2) {
        if (QFileInfo(defaultWhisperDir() + "/models/" + kDefaultModel).isFile()) {
            s.setValue("whisperDir", defaultWhisperDir());
            s.setValue("model", kDefaultModel);
        }
        s.setValue("settingsVersion", 2);
    }
    whisperDir_->setText(QDir::toNativeSeparators(s.value("whisperDir", defaultWhisperDir()).toString()));
    threads_->setValue(s.value("threads", std::min(4, QThread::idealThreadCount())).toInt());
    overwrite_->setChecked(s.value("overwrite", false).toBool());
    int li = lang_->findData(s.value("language", "en").toString());
    lang_->setCurrentIndex(li < 0 ? 0 : li);
    restoreGeometry(s.value("geometry").toByteArray());
}

void MainWindow::saveSettings() {
    QSettings s;
    s.setValue("whisperDir", whisperDir_->text());
    s.setValue("model", QFileInfo(model_->currentData().toString()).fileName());
    s.setValue("threads", threads_->value());
    s.setValue("overwrite", overwrite_->isChecked());
    s.setValue("language", lang_->currentData().toString());
    s.setValue("geometry", saveGeometry());
}

void MainWindow::refreshModels() {
    const QString want = model_->count() ? QFileInfo(model_->currentData().toString()).fileName()
                                         : QSettings().value("model", kDefaultModel).toString();
    model_->clear();
    const QDir dir(whisperDir() + "/models");
    for (const QFileInfo& fi : dir.entryInfoList({"ggml-*.bin"}, QDir::Files, QDir::Name)) {
        if (fi.size() < 1024 * 1024) continue;  // skip test stubs
        QString name = fi.completeBaseName().mid(5);  // drop "ggml-"
        model_->addItem(QString("%1  (%2 MB)").arg(name).arg(fi.size() / (1024 * 1024)), fi.absoluteFilePath());
    }
    if (model_->count() == 0) {
        model_->addItem(
#ifdef Q_OS_WIN
            "No models found — run models\\download-ggml-model.cmd small.en"
#else
            "No models found — run ./models/download-ggml-model.sh small.en"
#endif
            , QString());
    } else {
        // The remembered model; else large-v3-turbo-q5_0; else small.en; else the first one.
        int idx = -1, fallback = -1;
        for (int i = 0; i < model_->count(); ++i) {
            const QString f = QFileInfo(model_->itemData(i).toString()).fileName();
            if (f == want) { idx = i; break; }
            if (f == kDefaultModel) fallback = i;
            else if (fallback < 0 && f.contains("small.en")) fallback = i;
        }
        if (idx < 0) idx = fallback;
        model_->setCurrentIndex(idx < 0 ? 0 : idx);
    }
    updateLanguageBox();
}

// English-only models (*.en) can only transcribe English.
void MainWindow::updateLanguageBox() {
    const bool englishOnly = QFileInfo(model_->currentData().toString()).completeBaseName().endsWith(".en");
    if (englishOnly) lang_->setCurrentIndex(lang_->findData("en"));
    lang_->setEnabled(!englishOnly && !running_);
    lang_->setToolTip(englishOnly ? "This model only understands English." : QString());
}

void MainWindow::addFiles(const QStringList& paths) {
    for (const QString& p : paths) {
        QFileInfo fi(p);
        if (!fi.isFile()) continue;
        const QString abs = fi.absoluteFilePath();
        bool dup = false;
        for (int i = 0; i < files_->count(); ++i)
            if (files_->item(i)->data(kPathRole).toString() == abs) { dup = true; break; }
        if (dup) continue;
        auto* it = new QListWidgetItem(fi.fileName());
        it->setData(kPathRole, abs);
        it->setToolTip(abs);
        files_->addItem(it);
        setStatus(files_->count() - 1, Status::Waiting);
    }
}

// ---------------------------------------------------------------- paths

QString MainWindow::whisperDir() const { return QDir::cleanPath(QDir::fromNativeSeparators(whisperDir_->text().trimmed())); }

QString MainWindow::whisperCli() const {
#ifdef Q_OS_WIN
    const QString exe = ".exe";
#else
    const QString exe;
#endif
    // build/bin/Release/ is where Visual Studio puts it; the folder root is the
    // layout of the prebuilt Windows zip (whisper-bin-x64.zip).
    for (const char* rel : {"/build/bin/whisper-cli", "/build/bin/Release/whisper-cli", "/whisper-cli",
                            "/Release/whisper-cli", "/build/bin/main", "/build/bin/Release/main", "/main"}) {
        QFileInfo fi(whisperDir() + rel + exe);
        if (fi.isFile() && fi.isExecutable()) return fi.absoluteFilePath();
    }
    return {};
}

// ffmpeg next to submaker(.exe), in the whisper.cpp folder, or on PATH.
QString MainWindow::ffmpegPath() const {
#ifdef Q_OS_WIN
    const QString name = "ffmpeg.exe";
#else
    const QString name = "ffmpeg";
#endif
    for (const QString& dir : {QCoreApplication::applicationDirPath(), whisperDir()}) {
        QFileInfo fi(dir + "/" + name);
        if (fi.isFile()) return fi.absoluteFilePath();
    }
    return "ffmpeg";
}

QString MainWindow::modelPath() const { return model_->currentData().toString(); }

QString MainWindow::language() const { return lang_->currentData().toString(); }

// Friends.1x06.avi -> Friends.1x06.en  (whisper adds ".srt")
QString MainWindow::outputBase(const QString& video) const {
    QFileInfo fi(video);
    const QString lang = language();
    return fi.dir().filePath(fi.completeBaseName() + (lang == "auto" ? QString() : "." + lang));
}

// ---------------------------------------------------------------- run

void MainWindow::start() {
    if (running_) return;
    if (files_->count() == 0) {
        QMessageBox::information(this, "SubMaker", "Add one or more videos first.");
        return;
    }
    if (whisperCli().isEmpty()) {
        QMessageBox::warning(this, "SubMaker",
                             "whisper-cli was not found in\n" + whisperDir() +
                                 "/build/bin/\n\nBuild whisper.cpp first:\n"
                                 "cmake -B build && cmake --build build -j");
        return;
    }
    if (modelPath().isEmpty() || !QFileInfo::exists(modelPath())) {
        QMessageBox::warning(this, "SubMaker",
                             "No model selected.\n\nDownload one in the whisper.cpp folder, e.g.\n"
                             "./models/download-ggml-model.sh small.en\nthen click Rescan.");
        return;
    }
    saveSettings();
    for (int i = 0; i < files_->count(); ++i) setStatus(i, Status::Waiting);
    done_ = skipped_ = failed_ = 0;
    cancelled_ = false;
    job_ = -1;
    totalBar_->setRange(0, files_->count());
    totalBar_->setValue(0);
    log_->clear();
    setRunning(true);
    nextJob();
}

void MainWindow::cancel() {
    if (!running_) return;
    cancelled_ = true;
    stage_->setText("Cancelling…");
    if (proc_) proc_->kill();  // finished() handler cleans up
}

void MainWindow::nextJob() {
    delete tmp_;
    tmp_ = nullptr;
    ++job_;
    if (cancelled_ || job_ >= files_->count()) { finishAll(); return; }

    const QString video = files_->item(job_)->data(kPathRole).toString();
    const QString srt = outputBase(video) + ".srt";
    files_->setCurrentRow(job_);
    if (!QFileInfo::exists(video)) { finishJob(Status::Failed, "file not found"); return; }
    if (QFileInfo::exists(srt) && !overwrite_->isChecked()) {
        finishJob(Status::Skipped, QFileInfo(srt).fileName() + " already exists (tick Overwrite to redo it)");
        return;
    }
    tmp_ = new QTemporaryDir;
    if (!tmp_->isValid()) { finishJob(Status::Failed, "cannot create a temporary folder"); return; }
    setStatus(job_, Status::Running);
    log(QString("=== %1 (%2 of %3)").arg(QFileInfo(video).fileName()).arg(job_ + 1).arg(files_->count()));
    startExtract();
}

// Step 1: ffmpeg pulls the audio out as 16 kHz mono WAV, which whisper.cpp needs.
void MainWindow::startExtract() {
    const QString video = files_->item(job_)->data(kPathRole).toString();
    durationSec_ = 0;
    errBuf_.clear();
    setFileProgress(0);
    stage_->setText("Extracting audio…");

    proc_ = new QProcess(this);
    connect(proc_, &QProcess::readyReadStandardError, this, &MainWindow::readFfmpeg);
    connect(proc_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            proc_->deleteLater();
            proc_ = nullptr;
            #ifdef Q_OS_WIN
            finishJob(Status::Failed, "could not start ffmpeg — install it with: winget install Gyan.FFmpeg "
                                      "(or put ffmpeg.exe next to submaker.exe)");
#else
            finishJob(Status::Failed, "could not start ffmpeg — install it with: sudo apt install ffmpeg");
#endif
        }
    });
    connect(proc_, &QProcess::finished, this, [this](int code, QProcess::ExitStatus st) {
        proc_->deleteLater();
        proc_ = nullptr;
        if (cancelled_) { finishJob(Status::Failed, "cancelled"); return; }
        const QString wav = tmp_->filePath("audio.wav");
        if (st != QProcess::NormalExit || code != 0 || !QFileInfo::exists(wav)) {
            finishJob(Status::Failed, QString("ffmpeg failed (exit code %1)").arg(code));
            return;
        }
        startTranscribe();
    });
    proc_->start(ffmpegPath(), {"-hide_banner", "-nostdin", "-y", "-i", video, "-vn", "-ar", "16000", "-ac", "1",
                            "-c:a", "pcm_s16le", tmp_->filePath("audio.wav")});
}

void MainWindow::readFfmpeg() {
    if (!proc_) return;
    errBuf_ += QString::fromLocal8Bit(proc_->readAllStandardError());
    static const QRegularExpression durRe(R"(Duration:\s*(\d+):(\d+):([\d.]+))");
    static const QRegularExpression timeRe(R"(time=\s*(\d+):(\d+):([\d.]+))");
    if (durationSec_ <= 0) {
        auto m = durRe.match(errBuf_);
        if (m.hasMatch()) durationSec_ = hmsToSec(m.captured(1), m.captured(2), m.captured(3));
    }
    double t = -1;
    for (auto it = timeRe.globalMatch(errBuf_); it.hasNext();) {
        auto m = it.next();
        t = hmsToSec(m.captured(1), m.captured(2), m.captured(3));
    }
    if (t >= 0 && durationSec_ > 0) setFileProgress(kExtractShare * std::min(1.0, t / durationSec_));
    if (errBuf_.size() > 20000) errBuf_ = errBuf_.right(4000);  // Duration was already read from the start
}

// Step 2: whisper-cli transcribes the WAV and writes <video>.<lang>.srt.
void MainWindow::startTranscribe() {
    const QString video = files_->item(job_)->data(kPathRole).toString();
    setFileProgress(kExtractShare);
    stage_->setText(QString("Transcribing with %1… (this is the slow part)")
                        .arg(QFileInfo(modelPath()).completeBaseName().mid(5)));
    outBuf_.clear();
    errBuf_.clear();

    proc_ = new QProcess(this);
    proc_->setWorkingDirectory(whisperDir());
    connect(proc_, &QProcess::readyReadStandardOutput, this, &MainWindow::readWhisperOut);
    connect(proc_, &QProcess::readyReadStandardError, this, &MainWindow::readWhisperErr);
    connect(proc_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            proc_->deleteLater();
            proc_ = nullptr;
            finishJob(Status::Failed, "could not start whisper-cli");
        }
    });
    connect(proc_, &QProcess::finished, this, [this, video](int code, QProcess::ExitStatus st) {
        readWhisperOut();
        proc_->deleteLater();
        proc_ = nullptr;
        if (cancelled_) { finishJob(Status::Failed, "cancelled"); return; }
        const QString srt = outputBase(video) + ".srt";
        if (st != QProcess::NormalExit || code != 0 || !QFileInfo::exists(srt)) {
            const QString tail = errBuf_.trimmed().right(600);
            finishJob(Status::Failed, QString("whisper-cli failed (exit code %1)%2")
                                          .arg(code)
                                          .arg(tail.isEmpty() ? QString() : "\n" + tail));
            return;
        }
        finishJob(Status::Done, "wrote " + srt);
    });

    proc_->start(whisperCli(), {"-m", modelPath(), "-f", tmp_->filePath("audio.wav"), "-t",
                                QString::number(threads_->value()), "-l", language(), "-osrt", "-of",
                                outputBase(video), "-pp"});
}

// stdout: one line per transcribed segment, e.g. "[00:01:02.000 --> 00:01:04.500]  Hi."
void MainWindow::readWhisperOut() {
    if (!proc_) return;
    outBuf_ += QString::fromUtf8(proc_->readAllStandardOutput());
    static const QRegularExpression segRe(R"(^\[(\d+):(\d+):([\d.]+)\s*-->\s*(\d+):(\d+):([\d.]+)\]\s*(.*)$)");
    int nl;
    while ((nl = outBuf_.indexOf('\n')) >= 0) {
        const QString line = outBuf_.left(nl).trimmed();
        outBuf_.remove(0, nl + 1);
        if (line.isEmpty()) continue;
        auto m = segRe.match(line);
        if (m.hasMatch()) {
            log(line);
            // use segment end time as a second progress source (works even without -pp output)
            const double end = hmsToSec(m.captured(4), m.captured(5), m.captured(6));
            if (durationSec_ > 0)
                setFileProgress(std::max(double(fileBar_->value()) / fileBar_->maximum(),
                                         kExtractShare + (1 - kExtractShare) * std::min(1.0, end / durationSec_)));
        }
    }
}

// stderr: model loading info and "progress = 35%" lines from -pp.
void MainWindow::readWhisperErr() {
    if (!proc_) return;
    const QString chunk = QString::fromUtf8(proc_->readAllStandardError());
    errBuf_ += chunk;
    if (errBuf_.size() > 20000) errBuf_ = errBuf_.right(8000);
    static const QRegularExpression progRe(R"(progress\s*=\s*(\d+)\s*%)");
    int pct = -1;
    for (auto it = progRe.globalMatch(chunk); it.hasNext();) pct = it.next().captured(1).toInt();
    if (pct >= 0)
        setFileProgress(std::max(double(fileBar_->value()) / fileBar_->maximum(),
                                 kExtractShare + (1 - kExtractShare) * pct / 100.0));
}

void MainWindow::finishJob(Status st, const QString& msg) {
    setStatus(job_, st);
    switch (st) {
        case Status::Done: ++done_; log("✓ " + msg); setFileProgress(1); break;
        case Status::Skipped: ++skipped_; log("– skipped: " + msg); break;
        default: ++failed_; log("✗ " + msg); break;
    }
    totalBar_->setValue(job_ + 1);
    nextJob();
}

void MainWindow::finishAll() {
    delete tmp_;
    tmp_ = nullptr;
    setRunning(false);
    QString summary = QString("%1 done, %2 skipped, %3 failed").arg(done_).arg(skipped_).arg(failed_);
    if (cancelled_) summary = "Cancelled. " + summary;
    stage_->setText(summary + ".");
    log("=== " + summary);
}

void MainWindow::setRunning(bool running) {
    running_ = running;
    startBtn_->setEnabled(!running);
    cancelBtn_->setEnabled(running);
    for (QWidget* w : std::initializer_list<QWidget*>{addBtn_, removeBtn_, clearBtn_, whisperDir_, model_,
                                                       threads_, overwrite_})
        w->setEnabled(!running);
    updateLanguageBox();
    if (!running) fileBar_->setValue(0);
}

void MainWindow::setStatus(int row, Status st) {
    QListWidgetItem* it = files_->item(row);
    if (!it) return;
    static const char* marks[] = {"·", "▶", "✓", "–", "✗"};
    it->setText(QString("%1  %2").arg(QString::fromUtf8(marks[int(st)]),
                                       QFileInfo(it->data(kPathRole).toString()).fileName()));
}

void MainWindow::setFileProgress(double f) {
    fileBar_->setValue(int(std::clamp(f, 0.0, 1.0) * fileBar_->maximum()));
}

void MainWindow::log(const QString& line) { log_->appendPlainText(line); }

// ---------------------------------------------------------------- events

void MainWindow::dragEnterEvent(QDragEnterEvent* e) {
    if (!running_ && e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* e) {
    QStringList paths;
    for (const QUrl& u : e->mimeData()->urls()) {
        const QString p = u.toLocalFile();
        if (QFileInfo(p).isDir()) {
            // a dropped folder adds the videos inside it
            QStringList filters;
            for (const QString& s : kVideoSuffixes) filters << "*." + s;
            for (const QFileInfo& fi : QDir(p).entryInfoList(filters, QDir::Files, QDir::Name))
                paths << fi.absoluteFilePath();
        } else if (!p.isEmpty()) {
            paths << p;
        }
    }
    addFiles(paths);
}

void MainWindow::closeEvent(QCloseEvent* e) {
    if (running_) {
        if (QMessageBox::question(this, "SubMaker", "Subtitles are still being generated. Stop and quit?") !=
            QMessageBox::Yes) {
            e->ignore();
            return;
        }
        cancelled_ = true;
        if (proc_) {
            proc_->disconnect(this);
            proc_->kill();
            proc_->waitForFinished(3000);
        }
    }
    saveSettings();
    delete tmp_;
    tmp_ = nullptr;
    e->accept();
}
