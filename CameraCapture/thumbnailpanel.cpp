#include "thumbnailpanel.h"

#include <QVBoxLayout>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QDateTime>
#include <QImageReader>
#include <QPixmap>

ThumbnailPanel::ThumbnailPanel(const QString &saveDir, QWidget *parent)
    : QWidget(parent)
    , m_saveDir(saveDir)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    // ── Header ────────────────────────────────────────────────────
    m_headerLabel = new QLabel("Thumbnails  —  Last 1 minute", this);
    m_headerLabel->setStyleSheet(
        "font-weight: 500; font-size: 13px;"
        "padding: 6px 4px 4px 4px;");
    layout->addWidget(m_headerLabel);

    // ── Scroll area ───────────────────────────────────────────────
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    m_gridWidget = new QWidget;
    m_gridLayout = new QGridLayout(m_gridWidget);
    m_gridLayout->setSpacing(6);
    m_gridLayout->setContentsMargins(6, 6, 6, 6);
    m_gridLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);

    m_scrollArea->setWidget(m_gridWidget);
    layout->addWidget(m_scrollArea, 1);

    // ── Internal refresh timer (always running) ───────────────────
    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(REFRESH_MS);
    connect(m_refreshTimer, &QTimer::timeout, this, &ThumbnailPanel::refresh);
    m_refreshTimer->start();

    refresh();   // draw immediately on construction
}

// ─────────────────────────────────────────────────────────────────────────────

void ThumbnailPanel::setDisplayOption(int minutes)
{
    m_displayMinutes = minutes;
    m_headerLabel->setText(
        QString("Thumbnails  —  Last %1 minute%2")
            .arg(minutes)
            .arg(minutes > 1 ? "s" : ""));
    refresh();
}

// ─────────────────────────────────────────────────────────────────────────────

void ThumbnailPanel::refresh()
{
    QDir dir(m_saveDir);
    if (!dir.exists()) return;

    // Newest files first
    const QFileInfoList all = dir.entryInfoList(
        {"*.jpg"}, QDir::Files, QDir::Time);

    const QDateTime cutoff =
        QDateTime::currentDateTime().addSecs(-m_displayMinutes * 60LL);

    // Filter to the display window
    QStringList visible;
    for (const QFileInfo &fi : all) {
        if (fi.lastModified() >= cutoff)
            visible << fi.absoluteFilePath();
    }

    clearGrid();

    if (visible.isEmpty()) {
        auto *empty = new QLabel(
            "No images captured in the selected window.\n"
            "Press Start to begin a session.",
            m_gridWidget);
        empty->setAlignment(Qt::AlignCenter);
        empty->setStyleSheet("color: gray; font-size: 12px; padding: 24px;");
        empty->setWordWrap(true);
        m_gridLayout->addWidget(empty, 0, 0, 1, GRID_COLS);
        return;
    }

    int row = 0, col = 0;
    for (const QString &path : visible) {
        addThumbnailCell(path, row, col);
        if (++col >= GRID_COLS) { col = 0; ++row; }
    }
}

// ─────────────────────────────────────────────────────────────────────────────

void ThumbnailPanel::clearGrid()
{
    // Remove and delete all child widgets from the grid
    QLayoutItem *item;
    while ((item = m_gridLayout->takeAt(0)) != nullptr) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }
}

// ─────────────────────────────────────────────────────────────────────────────

void ThumbnailPanel::addThumbnailCell(const QString &filePath, int row, int col)
{
    auto *cell       = new QWidget(m_gridWidget);
    auto *cellLayout = new QVBoxLayout(cell);
    cellLayout->setSpacing(3);
    cellLayout->setContentsMargins(2, 2, 2, 2);

    // ── Image label ───────────────────────────────────────────────
    auto *imgLabel = new QLabel(cell);
    imgLabel->setFixedSize(THUMB_W, THUMB_H);
    imgLabel->setAlignment(Qt::AlignCenter);
    imgLabel->setStyleSheet(
        "background: #111827;"
        "border-radius: 4px;"
        "border: 1px solid rgba(255,255,255,0.08);");

    // Use QImageReader for efficient scaled-down loading
    QImageReader reader(filePath);
    reader.setScaledSize(QSize(THUMB_W, THUMB_H));
    const QImage img = reader.read();

    if (!img.isNull()) {
        imgLabel->setPixmap(QPixmap::fromImage(img));
        imgLabel->setScaledContents(false);
    } else {
        imgLabel->setText("⚠ load error");
        imgLabel->setStyleSheet(imgLabel->styleSheet() + "color: #e57373;");
    }

    // ── Filename label (shows the timestamp) ──────────────────────
    const QFileInfo fi(filePath);
    // Reformat: "capture_YYYYMMDD_HHMMSS" → "HH:MM:SS"
    const QString base = fi.baseName();          // "capture_20240103_143210"
    QString timeStr = base.right(6);             // "143210"
    if (timeStr.length() == 6) {
        timeStr = timeStr.left(2) + ":" +
                  timeStr.mid(2, 2) + ":" +
                  timeStr.right(2);             // "14:32:10"
    }

    auto *nameLabel = new QLabel(timeStr, cell);
    nameLabel->setAlignment(Qt::AlignCenter);
    nameLabel->setStyleSheet("font-size: 11px; color: gray;");

    cellLayout->addWidget(imgLabel);
    cellLayout->addWidget(nameLabel);

    m_gridLayout->addWidget(cell, row, col);
}