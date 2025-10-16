#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QSlider>
#include <QTimer>
#include <QFileInfo>
#include <QToolBar>
#include <QActionGroup>
#include <QListWidget>
#include "videowindow.h"
#include "imagewindow.h"
#include "playlistwidget.h"
#include "preferencesdialog.h"

enum class AudioMode { Full, Backing, Split, NinetyPercent, EightyPercent, Stems };

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool m_clearingUi = false;
    QListWidget *m_fileInfoList;

public slots:
    void clear_m_playerUi();

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
//    void loadMedia(const QString &audioPath, const QString &videoPath, const QString &imagePath, const QStringList &assetPaths);
    void loadMediaWithoutPlaying(const QString &audioPath, const QString &videoPath, const QString &imagePath, const QStringList &assetPaths);
//    void loadMediaWithAudioVariants();
    void playMedia();
    void pauseMedia();
    void stopMedia();
    void setLoopStart();
    void setLoopEnd();
    void clearLoop();
    void rewToStart();
    void rewind();
    void fastForward();
    void fastFwdToEnd();
    void checkLoopPosition(qint64 position);
    void updateLoopIcon(bool checked);
    void selectAudioMode();
    void selectImageType();
    void openPlaylist();
    void loadStyleSheetFromFile(const QString &filePath);
    void loadStems();
    void applyLoopSelection(const qint64 startTime, const qint64 endTime);
    void onMediaFailed();

signals:
    void stemPlayersChanged(); // custom signal
    void updatePresetLoopsSignal(const QString &mediaPath);
    void clearPresetLoopsSignal();

private:
    void loadLoopData(const QString &pieceName);
    void resetMediaState();
    void updatemLoopLabels();
    void createMenus();
    void openVideoWindow(const QString &videoPath);
    void openImageWindow(const QString &imagePath);
    void resetVideoWindow();
    void resetImageWindow();
    void updateFileInfo(const QString &filePath, const QString &audioPath, const QStringList &assetPaths);
    void checkAndPlayCountIn();
    void updateStemFaders(bool enable);
    void clearStemPlayers();

    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
    VideoWindow *m_videoWindow;
    ImageWindow *m_imageWindow;
    QToolBar *m_controlBar;
    QToolBar *m_playbar;
    QStatusBar *m_statusBar;
    PlaylistWidget *m_playlistWidget;
    QSlider *m_progressSlider = nullptr;
    QLabel *m_elapsedLabel = nullptr;
    QLabel *m_durationLabel = nullptr;
    bool m_isSeeking = false;
    bool m_hasPresetLoops = false;
    QAction *m_playButton;
    QAction *m_pauseButton;
    QAction *m_stopButton;
    QAction *m_rewtostartButton;
    QAction *m_forwardButton;
    QAction *m_rewindButton;
    QAction *m_fastfwdtoendButton;
    QAction *m_loopButton;
    QAction *m_loopStartButton;
    QAction *m_loopEndButton;
    QAction *m_loopClearButton;
    QAction *m_audioFull;
    QAction *m_audioBkg;
    QAction *m_audioSplit;
    QAction *m_audio90pc;
    QAction *m_audio80pc;
    QAction *m_imageStandard;
    QAction *m_imageLeadsheet;
    QAction *m_imageChordsheet;
    QAction *m_imageGuidetones;
    QAction *m_imageScalepatterns;
    QAction *m_openplaylistfolder;
    QAction *m_jazz;
    QAction *m_beatles;
    QAction *m_creedence;
    QAction *m_taotwang;
    QAction *m_windsynth;
    QAction *m_clasgtr;
    QAction *m_direstraits;
    QAction *m_msb1;
    QAction *m_msb2;
    QAction *m_msb3;
    QAction *m_msb4;
    QAction *m_msb5;
    QAction *m_settings;
    QAction *m_styles;
    QAction *m_loadstems;
    QAction *themesAction;
    QSlider *m_masterFader;
    QSlider *m_stemFaders[6];
    QLabel *m_faderLabels[7];
    qint64 m_loopStartMs;
    qint64 m_loopEndMs;
    QString m_currentBaseName;
    QString m_currentAudioPath;
    QString m_currentVideoPath;
    QString m_currentImagePath;
    QStringList m_currentAssetPaths;
    QLabel *m_loopStartLabel = nullptr;
    QLabel *m_loopEndLabel = nullptr;
    QList<QMediaPlayer*> m_stemPlayers;
    QList<QAudioOutput*> m_stemAudioOutputs;
    AudioMode m_currentMode = AudioMode::Full;
};

#endif // MAINWINDOW_H
