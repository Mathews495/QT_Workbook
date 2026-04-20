#include "mainwindow.h"
#include <QVBoxLayout>
#include <QDateTime>
#include <QFont>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // --- Window setup ---
    setWindowTitle("Digital Clock");
    setFixedSize(360, 160);

    // --- Central widget + layout ---
    QWidget     *central = new QWidget(this);
    QVBoxLayout *layout  = new QVBoxLayout(central);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(8);
    setCentralWidget(central);

    // --- Time label (large) ---
    m_timeLabel = new QLabel(this);
    m_timeLabel->setAlignment(Qt::AlignCenter);
    QFont timeFont("Courier New", 52, QFont::Bold);
    m_timeLabel->setFont(timeFont);

    // --- Date label (smaller) ---
    m_dateLabel = new QLabel(this);
    m_dateLabel->setAlignment(Qt::AlignCenter);
    QFont dateFont("Arial", 14);
    m_dateLabel->setFont(dateFont);
    m_dateLabel->setStyleSheet("color: gray;");

    layout->addWidget(m_timeLabel);
    layout->addWidget(m_dateLabel);

    // --- Timer: fires every 1000 ms ---
    m_timer = new QTimer(this);

    // KEY CONCEPT: connect signal → slot
    // When m_timer emits timeout(), call this->updateTime()
    connect(m_timer, &QTimer::timeout, this, &MainWindow::updateTime);

    m_timer->start(1000);   // Start ticking
    updateTime();           // Show time immediately (don't wait 1s)
}

void MainWindow::updateTime()
{
    QDateTime now = QDateTime::currentDateTime();
    m_timeLabel->setText(now.toString("hh:mm:ss"));
    m_dateLabel->setText(now.toString("dddd, MMMM d yyyy"));
}
