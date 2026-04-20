#ifndef THUMBNAILPANEL_H
#define THUMBNAILPANEL_H

#pragma once
#include <QWidget>
#include <QLabel>
#include <QScrollArea>
#include <QGridLayout>
#include <QTimer>

// ─────────────────────────────────────────────────────────────────────────────
// ThumbnailPanel
//   Self-contained scrollable grid that shows captured .jpg files from
//   saveDir whose modification time falls within the last m_displayMinutes.
//   An internal 2-second refresh timer keeps the view live automatically.
// ─────────────────────────────────────────────────────────────────────────────
class ThumbnailPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ThumbnailPanel(const QString &saveDir, QWidget *parent = nullptr);

    // Call this whenever the "Stored Pics" dropdown selection changes
    void setDisplayOption(int minutes);

public slots:
    // Re-scans the directory and redraws the grid. Called by the internal
    // timer and also externally right after a new image is saved.
    void refresh();

private:
    void clearGrid();
    void addThumbnailCell(const QString &filePath, int row, int col);

    QString      m_saveDir;
    int          m_displayMinutes { 1 };

    QLabel      *m_headerLabel  { nullptr };
    QScrollArea *m_scrollArea   { nullptr };
    QWidget     *m_gridWidget   { nullptr };
    QGridLayout *m_gridLayout   { nullptr };
    QTimer      *m_refreshTimer { nullptr };

    static constexpr int THUMB_W     = 150;
    static constexpr int THUMB_H     = 112;
    static constexpr int GRID_COLS   = 3;
    static constexpr int REFRESH_MS  = 2000;
};

#endif // THUMBNAILPANEL_H
