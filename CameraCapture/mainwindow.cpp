#include "mainwindow.h"
#include "thumbnailpanel.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QSplitter>
#include <QGroupBox>
#include <QMediaDevices>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QStandardPaths>
#include <QMessageBox>

// ─────────────────────────────────────────────────────────────────────────────
// Construction / Destruction
// ─────────────────────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Camera Capture");
    setMinimumSize(1100, 720);

    // All captured images go here; create the folder if it doesn't exist
    m_saveDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                + "/CameraCapture";
    QDir().mkpath(m_saveDir);

    setupUI();
    setupCamera();
}

MainWindow::~MainWindow()
{
    if (m_camera) m_camera->stop();
}

// ─────────────────────────────────────────────────────────────────────────────
// Camera pipeline setup
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setupCamera()
{
    const QCameraDevice defaultCam = QMediaDevices::defaultVideoInput();

    if (defaultCam.isNull()) {
        QMessageBox::warning(this, "No Camera Found",
                             "No camera was detected on this system.\n"
                             "The live view and capture features are unavailable.");
        m_startBtn->setEnabled(false);
        m_statusLabel->setText("⚠  No camera detected.");
        return;
    }

    // Build the pipeline:  QCamera ─► QMediaCaptureSession ─► { QVideoWidget, QImageCapture }
    m_camera       = new QCamera(defaultCam, this);
    m_imageCapture = new QImageCapture(this);

    m_captureSession.setCamera(m_camera);
    m_captureSession.setVideoOutput(m_viewfinder);      // live stream → widget
    m_captureSession.setImageCapture(m_imageCapture);   // still capture

    connect(m_imageCapture, &QImageCapture::imageSaved,
            this,            &MainWindow::onImageSaved);

    m_camera->start();

    m_statusLabel->setText(
        QString("Camera ready: %1  —  choose options and press Start.")
            .arg(defaultCam.description()));
}

// ─────────────────────────────────────────────────────────────────────────────
// UI layout
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::setupUI()
{
    auto *central    = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);
    setCentralWidget(central);

    // ── Splitter: live view | thumbnails ─────────────────────────
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setHandleWidth(4);

    m_viewfinder = new QVideoWidget(this);
    m_viewfinder->setMinimumWidth(520);
    m_viewfinder->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_viewfinder->setStyleSheet("background: #000;");
    splitter->addWidget(m_viewfinder);

    m_thumbnailPanel = new ThumbnailPanel(m_saveDir, this);
    m_thumbnailPanel->setMinimumWidth(380);
    splitter->addWidget(m_thumbnailPanel);

    splitter->setStretchFactor(0, 3);   // video ≈ 75 %
    splitter->setStretchFactor(1, 1);   // thumbnails ≈ 25 %

    mainLayout->addWidget(splitter, 1);

    // ── Session Controls group ────────────────────────────────────
    auto *ctrlBox = new QGroupBox("Session Controls", this);
    auto *grid    = new QGridLayout(ctrlBox);
    grid->setHorizontalSpacing(14);
    grid->setContentsMargins(10, 8, 10, 8);

    // Capture Interval (Tc)
    grid->addWidget(new QLabel("Capture Interval:", this), 0, 0);
    m_captureIntervalCombo = new QComboBox(this);
    m_captureIntervalCombo->addItem("10 seconds", 10);
    m_captureIntervalCombo->addItem("30 seconds", 30);
    m_captureIntervalCombo->addItem("60 seconds", 60);
    m_captureIntervalCombo->setToolTip(
        "Tc — a photo is taken every this many seconds");
    m_captureIntervalCombo->setFixedWidth(160);
    grid->addWidget(m_captureIntervalCombo, 0, 1);

    // Stored Pics (DisplayOption)
    grid->addWidget(new QLabel("Stored Pics:", this), 0, 2);
    m_storedPicsCombo = new QComboBox(this);
    m_storedPicsCombo->addItem("Last 1 minute",  1);
    m_storedPicsCombo->addItem("Last 2 minutes", 2);
    m_storedPicsCombo->addItem("Last 5 minutes", 5);
    m_storedPicsCombo->setToolTip(
        "DisplayOption — thumbnail panel shows images from this window");
    m_storedPicsCombo->setFixedWidth(160);
    grid->addWidget(m_storedPicsCombo, 0, 3);

    // Push buttons to the right
    grid->setColumnStretch(4, 1);

    // Start button
    m_startBtn = new QPushButton("▶  Start", this);
    m_startBtn->setFixedSize(110, 38);
    m_startBtn->setStyleSheet(
        "QPushButton{"
        "  background:#43A047; color:white; font-weight:bold;"
        "  border-radius:7px; font-size:13px; }"
        "QPushButton:hover   { background:#388E3C; }"
        "QPushButton:disabled{ background:#9E9E9E; color:#ddd; }");
    grid->addWidget(m_startBtn, 0, 5);

    // Stop button
    m_stopBtn = new QPushButton("■  Stop", this);
    m_stopBtn->setFixedSize(110, 38);
    m_stopBtn->setEnabled(false);
    m_stopBtn->setStyleSheet(
        "QPushButton{"
        "  background:#E53935; color:white; font-weight:bold;"
        "  border-radius:7px; font-size:13px; }"
        "QPushButton:hover   { background:#C62828; }"
        "QPushButton:disabled{ background:#9E9E9E; color:#ddd; }");
    grid->addWidget(m_stopBtn, 0, 6);

    mainLayout->addWidget(ctrlBox);

    // ── Status bar ────────────────────────────────────────────────
    m_statusLabel = new QLabel("Initialising camera…", this);
    m_statusLabel->setStyleSheet("color: gray; font-size: 12px; padding: 2px;");
    mainLayout->addWidget(m_statusLabel);

    // ── T1 capture timer ──────────────────────────────────────────
    m_captureTimer = new QTimer(this);

    // ── Signal / slot connections ─────────────────────────────────
    connect(m_startBtn,
            &QPushButton::clicked,
            this, &MainWindow::onStartClicked);

    connect(m_stopBtn,
            &QPushButton::clicked,
            this, &MainWindow::onStopClicked);

    connect(m_captureTimer,
            &QTimer::timeout,
            this, &MainWindow::onCaptureTimerFired);

    // Allow DisplayOption to update thumbnails even before starting
    connect(m_storedPicsCombo,
            &QComboBox::currentIndexChanged,
            this, &MainWindow::onStoredPicsChanged);
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot: Start button
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::onStartClicked()
{
    // ── Req. 4a: popup + delete previous session images ───────────
    QMessageBox::information(this,
                             "Starting New Session",
                             "Starting a new capture session.\n\n"
                             "All images from the previous session will now be deleted.");

    deleteSessionImages();

    // ── Read current dropdown values into state variables ─────────
    m_Tc            = m_captureIntervalCombo->currentData().toInt();
    m_DisplayOption = m_storedPicsCombo->currentData().toInt();

    // Push the display window to the thumbnail panel
    m_thumbnailPanel->setDisplayOption(m_DisplayOption);

    // ── Req. 4b: grey out Start, activate Stop ────────────────────
    m_startBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);
    m_captureIntervalCombo->setEnabled(false);   // lock dropdowns during session
    m_storedPicsCombo->setEnabled(false);

    // ── Req. 4c: start T1 (repeating, fires every Tc seconds) ─────
    m_captureTimer->start(m_Tc * 1000);

    // Capture one frame immediately — don't make the user wait for T1's first tick
    onCaptureTimerFired();

    m_statusLabel->setText(
        QString("Session running — capturing every %1 s · showing last %2 min  |  %3")
            .arg(m_Tc)
            .arg(m_DisplayOption)
            .arg(m_saveDir));
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot: Stop button
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::onStopClicked()
{
    stopSession();
}

void MainWindow::stopSession()
{
    // ── Req. 4d: stop T1 and reset UI ────────────────────────────
    m_captureTimer->stop();

    m_startBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_captureIntervalCombo->setEnabled(true);
    m_storedPicsCombo->setEnabled(true);

    m_statusLabel->setText(
        "Session stopped. Thumbnails show images still within the selected window.");
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot: T1 fires — capture a frame  (Req. 4d)
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::onCaptureTimerFired()
{
    if (!m_imageCapture) return;

    // Build filename: capture_YYYYMMDD_HHMMSS.jpg
    const QString timestamp = QDateTime::currentDateTime()
                                  .toString("yyyyMMdd_HHmmss");
    const QString filePath  = m_saveDir + "/capture_" + timestamp + ".jpg";

    m_imageCapture->captureToFile(filePath);
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot: QImageCapture confirms the file has been written
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::onImageSaved(int /*id*/, const QString &fileName)
{
    m_statusLabel->setText(
        QString("Saved: %1  |  next capture in %2 s")
            .arg(QFileInfo(fileName).fileName())
            .arg(m_Tc));

    // Trigger an immediate thumbnail refresh so the new image appears instantly
    m_thumbnailPanel->refresh();
}

// ─────────────────────────────────────────────────────────────────────────────
// Slot: "Stored Pics" dropdown changed
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::onStoredPicsChanged(int /*index*/)
{
    m_DisplayOption = m_storedPicsCombo->currentData().toInt();
    m_thumbnailPanel->setDisplayOption(m_DisplayOption);
}

// ─────────────────────────────────────────────────────────────────────────────
// Helper: delete all .jpg files in saveDir
// ─────────────────────────────────────────────────────────────────────────────

void MainWindow::deleteSessionImages()
{
    const QFileInfoList files =
        QDir(m_saveDir).entryInfoList({"*.jpg"}, QDir::Files);

    for (const QFileInfo &fi : files)
        QFile::remove(fi.absoluteFilePath());

    // Force the thumbnail panel to redraw with an empty grid
    m_thumbnailPanel->refresh();
}
