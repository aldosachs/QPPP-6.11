#ifndef PLAYLISTWIDGET_H
#define PLAYLISTWIDGET_H

#include <QWidget>
#include <QListWidget>
#include <QTabWidget>

class PlaylistWidget : public QWidget {
    Q_OBJECT

public:
    explicit PlaylistWidget(QWidget *parent = nullptr);
    void loadPlaylist(const QString &playlistPath);
    void scanForMedia(const QString &filePath);
    void loadPlaylistFromFile(const QString &playlistPath); // New method for double-click
    void updatePresetLoops(const QString &mediaPath);
    QListWidget *m_selectionList; // Selection tab
    bool m_hasPresetLoops;
    bool m_resettingWidgets = false;
    void nextItem();
    void resetPlaylistWidgets();

signals:
    void mediaLoaded(const QString &audioPath, const QString &videoPath, const QString &imagePath, const QStringList &assetPaths, const QMap<QString, QString> &audioVariants);
    void mediaSelected(const QString &audioPath, const QString &videoPath, const QString &imagePath, const QStringList &assetPaths);
    void loopSelected(qint64 startTime, qint64 endTime); // New signal
    void playlistLoaded();
    void requestClearMainUi();  // No need to know about MainWindow directly!

private slots:
    void handleSingleClick(QListWidgetItem *item);
    void handleDoubleClick(QListWidgetItem *item);
    void handleLoopSelection(QListWidgetItem *item);

private:
    void updateTabStyles();
    QTabWidget *m_tabWidget;
    QListWidget *m_listWidget; // Playlists tab
    QString m_currentAudioPath;
    QString m_currentVideoPath;
    QString m_currentImagePath;
    QStringList m_currentAssetPaths;
    QMap<QString, QString> m_currentAudioVariants;
    bool m_doubleClickPending;
};

#endif // PLAYLISTWIDGET_H
