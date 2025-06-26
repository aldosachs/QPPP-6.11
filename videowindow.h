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
#include <QBoxLayout>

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
    QMediaPlayer::MediaStatus mediaStatus() const; // Add this method
    void setLoop(qint64 startTime, qint64 endTime);

signals:
    void mediaFailed();

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void setLoopStart();
    void setLoopEnd();
    void clearLoop();
    void rewind();
    void fastForward();
    void checkLoopPosition(qint64 position);
    void updateLoopIcon(bool checked);
    void handleMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void handleMediaError(QMediaPlayer::Error error, const QString &errorString);
    void onPositionChanged(qint64 pos);

private:
    void updateLoopLabels();
    bool vw_isSeeking = false;
    QLabel *vw_elapsedLabel = nullptr;
    QSlider *vw_progressSlider = nullptr;
    QLabel *vw_durationLabel = nullptr;
    QWidget *vw_progressWidget = nullptr;
    QHBoxLayout *vw_progressLayout = nullptr;
    QWidget *vw_spacer = nullptr;
    QLabel *vw_scrubberPreview = nullptr;
    QSlider *vw_volumeSlider = nullptr;
    QMediaPlayer *vw_player = nullptr;
    QAudioOutput *vw_audioOutput = nullptr;
    QVideoWidget *vw_videoWidget = nullptr;
    QToolBar *vw_toolBar = nullptr;
    QAction *vw_playAction = nullptr;
    QAction *vw_pauseAction = nullptr;
    QAction *vw_stopAction = nullptr;
    QAction *vw_loopAction = nullptr;
    QAction *vw_loopStartAction = nullptr;
    QAction *vw_loopEndAction = nullptr;
    QAction *vw_loopClearAction = nullptr;
    QAction *vw_rewindAction = nullptr;
    QAction *vw_forwardAction = nullptr;
    qint64 vw_loopStartMs = -1;
    qint64 vw_loopEndMs = -1;
    QLabel *vw_loopStartLabel = nullptr;
    QLabel *vw_loopEndLabel = nullptr;
};

#endif // VIDEOWINDOW_H
