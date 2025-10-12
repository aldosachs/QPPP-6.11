#ifndef VIDEOWINDOW_H
#define VIDEOWINDOW_H

#include <QMainWindow>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QVideoWidget>
#include <QToolBar>
#include <QObject>
#include <QAction>
#include <QEvent>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QLabel>
#include <QSlider>
#include <QBoxLayout> // QBoxLayout is a base class, more specific layouts like QVBoxLayout/QHBoxLayout are usually used directly. It's okay here.

class VideoWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit VideoWindow(QWidget *parent = nullptr);
    ~VideoWindow();

    void setMedia(const QUrl &url);
    void play();
    void pause();
    void stop();

    QMediaPlayer* getVideoPlayer() { return vw_player; }
    QMediaPlayer::MediaStatus mediaStatus() const;

    // Loop functions for external use (e.g., from JSON loading)
    void setSegLoop(qint64 startTime, qint64 endTime);

signals:
    void mediaFailed(); // Signal to notify mainwindow of media errors
    // Signal for when the video window is truly closed (destroyed)
    void windowClosed();

protected:
    void closeEvent(QCloseEvent *event) override;
    // eventFilter is not implemented here but kept for future expansion
    // bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    // Segment loop control actions
    void segLoopStart();
    void segLoopEnd();
    void clearSegLoop();

    // Playback control actions
    void rewind();
    void rewToStart();
    void fastForward();
    void fastfwdToEnd();

    // Player status updates
    void onPositionChanged(qint64 pos);
    void onDurationChanged(qint64 dur); // Separate slot for duration changes
    void handleMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void handleMediaError(QMediaPlayer::Error error, const QString &errorString);

    // UI Updates
    void updateTrackLoopIcon(bool checked);
    // REMOVE: void updatePlayControls(QMediaPlayer::PlaybackState state); // This is now merged into updateControlStates

    // Unified slot for updating all control states.
    // It now accepts the PlaybackState argument for connections.
    void updateControlStates(QMediaPlayer::PlaybackState state = QMediaPlayer::StoppedState);

    // Slider interaction
    void onProgressSliderPressed();
    void onProgressSliderReleased();
    void onProgressSliderMoved(int value); // Connect to QSlider::valueChanged for seeking

private:
    void setupUI(); // Encapsulate UI setup
    void setupConnections(); // Encapsulate signal/slot connections
    void updateSegLoopLabels();
    void formatTime(qint64 milliseconds, QLabel* label); // Helper for time formatting
    void setTrackLoop(qint64 startTime, qint64 endTime); // REMOVE THIS LINE IF NOT IMPLEMENTED

    // --- Member Variables ---
    // Flags
    bool vw_isSeeking = false; // To prevent slider jumps during user drag
//    bool v_dualMonitor;
    bool v_singleMonitor;

    // UI elements
    QLabel *vw_elapsedLabel = nullptr;
    QSlider *vw_progressSlider = nullptr;
    QLabel *vw_durationLabel = nullptr;

    QSlider *vw_volumeSlider = nullptr;

    QVideoWidget *vw_videoWidget = nullptr;
    QToolBar *vw_toolBar = nullptr;

    QAction *vw_playAction = nullptr;
    QAction *vw_pauseAction = nullptr;
    QAction *vw_stopAction = nullptr;
    QAction *vw_trackLoopAction = nullptr;
    QAction *vw_segLoopStartAction = nullptr;
    QAction *vw_segLoopEndAction = nullptr;
    QAction *vw_segLoopClearAction = nullptr;
    QAction *vw_rewindAction = nullptr;
    QAction *vw_rewtostartAction = nullptr;
    QAction *vw_forwardAction = nullptr;
    QAction *vw_fastfwdtoendAction = nullptr;

    QLabel *vw_segLoopStartLabel = nullptr;
    QLabel *vw_segLoopEndLabel = nullptr;

    // Multimedia core
    QMediaPlayer *vw_player = nullptr;
    QAudioOutput *vw_audioOutput = nullptr;

    // Track loop data
    qint64 vw_trackLoopStartMs = -1;
    qint64 vw_trackLoopEndMs = -1;
    // Segment loop data
    qint64 vw_segLoopStartMs = -1;
    qint64 vw_segLoopEndMs = -1;

};

#endif // VIDEOWINDOW_H
