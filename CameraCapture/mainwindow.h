#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#pragma once
#include <QMainWindow>
#include <QCamera>
#include <QMediaCaptureSession>
#include <QVideoWidget>
#include <QImageCapture>
#include <QTimer>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>

class ThumbnailPanel;

// ─────────────────────────────────────────────────────────────────────────────
// MainWindow — orchestrates the camera pipeline, UI controls, and
//              the session lifecycle (Start → capture loop → Stop).
// ─────────────────────────────────────────────────────────────────────────────
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onStartClicked();
    void onStopClicked();
    void onCaptureTimerFired();                              // T1 tick
    void onImageSaved(int id, const QString &fileName);     // file written
    void onStoredPicsChanged(int index);                    // dropdown change

private:
    void setupUI();
    void setupCamera();
    void stopSession();              // shared logic for Stop button & timer expiry
    void deleteSessionImages();      // wipes all .jpg in saveDir

    // ── Camera objects ────────────────────────────────────────────
    QCamera              *m_camera        = nullptr;
    QMediaCaptureSession  m_captureSession;
    QVideoWidget         *m_viewfinder    = nullptr;
    QImageCapture        *m_imageCapture  = nullptr;

    // ── UI ────────────────────────────────────────────────────────
    QComboBox      *m_captureIntervalCombo = nullptr;
    QComboBox      *m_storedPicsCombo      = nullptr;
    QPushButton    *m_startBtn             = nullptr;
    QPushButton    *m_stopBtn              = nullptr;
    QLabel         *m_statusLabel          = nullptr;
    ThumbnailPanel *m_thumbnailPanel       = nullptr;

    // ── Timer T1 (capture loop) ───────────────────────────────────
    QTimer *m_captureTimer = nullptr;

    // ── Session state variables ───────────────────────────────────
    int     m_Tc            = 10;   // capture interval (seconds)
    int     m_DisplayOption = 1;    // thumbnail retention window (minutes)
    QString m_saveDir;
};
#endif // MAINWINDOW_H
