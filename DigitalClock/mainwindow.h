#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT                    // Required macro — enables signals/slots

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void updateTime();          // Called every second by QTimer

private:
    QLabel  *m_timeLabel;
    QLabel  *m_dateLabel;
    QTimer  *m_timer;
};
#endif // MAINWINDOW_H
