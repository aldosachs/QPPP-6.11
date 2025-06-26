#include "videowindow.h"
#include "utils.h"
#include "screenlayoutmanager.h"
#include <QDebug>
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QAudioOutput>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolTip>
#include <QTime>
#include <QLabel>
#include <QToolBar>
#include <QSlider>
#include <QAction>
#include <qmediametadata.h>

VideoWindow::VideoWindow(QWidget *parent)
    : QMainWindow(parent), vw_loopStartMs(-1), vw_loopEndMs(-1), vw_isSeeking(false)
{
    vw_player = new QMediaPlayer(this);
    vw_audioOutput = new QAudioOutput(this);
    vw_player->setAudioOutput(vw_audioOutput);
    vw_videoWidget = new QVideoWidget(this);
    vw_player->setVideoOutput(vw_videoWidget);

    auto& videolayoutManager = ScreenLayoutManager::instance();
#if defined(DEVELOPMENT_TESTING)
    videolayoutManager.overrideDualMonitor(true);
#else
    videolayoutManager.detectScreens();
#endif
    qDebug() << "[VideoWindow l.36] -> videolayoutManager.isSingleMonitor() =" << videolayoutManager.isSingleMonitor();
    if (videolayoutManager.isSingleMonitor()) {
        setGeometry(220, 300, 800, 600);
        qDebug() << "[VideoWindow l.40] -> video single screen = (300, 240, 800, 600)";
    } else {
        setGeometry(2950, 35, 800, 600);
        qDebug() << "[VideoWindow l.44] -> video dual screen = (2950, 35, 800, 600)";
    }

    setCentralWidget(vw_videoWidget);

    vw_toolBar = new QToolBar(this);
    vw_toolBar->setIconSize(QSize(16, 16));
    addToolBar(Qt::TopToolBarArea, vw_toolBar);

    vw_rewindAction = new QAction(QIcon(resolveAssetPath("assets/icons/rewind.png")), "Rewind 5s", this);
    vw_forwardAction = new QAction(QIcon(resolveAssetPath("assets/icons/forward.png")), "Forward 5s", this);
    vw_playAction = new QAction(QIcon(resolveAssetPath("assets/icons/play.png")), "Play Video", this);
    vw_pauseAction = new QAction(QIcon(resolveAssetPath("assets/icons/pause.png")), "Pause Video", this);
    vw_stopAction = new QAction(QIcon(resolveAssetPath("assets/icons/stop.png")), "Stop Video", this);
    vw_loopAction = new QAction(QIcon(resolveAssetPath("assets/icons/loop_off.png")), "Loop Video", this);
    vw_loopAction->setCheckable(true);
    vw_loopStartAction = new QAction(QIcon(resolveAssetPath("assets/icons/loop_start.png")), "Set Loop Start", this);
    vw_loopEndAction = new QAction(QIcon(resolveAssetPath("assets/icons/loop_end.png")), "Set Loop End", this);
    vw_loopClearAction = new QAction(QIcon(resolveAssetPath("assets/icons/loop_clear.png")), "Clear Loop", this);

    vw_toolBar->addAction(vw_rewindAction);
    vw_toolBar->addAction(vw_forwardAction);
    vw_toolBar->addAction(vw_playAction);
    vw_toolBar->addAction(vw_pauseAction);
    vw_toolBar->addAction(vw_stopAction);
    vw_toolBar->addAction(vw_loopAction);
    vw_toolBar->addSeparator();
    vw_toolBar->addAction(vw_loopStartAction);
    vw_toolBar->addAction(vw_loopEndAction);
    vw_toolBar->addAction(vw_loopClearAction);

    // Add loop labels
    vw_loopStartLabel = new QLabel("00:00");
    vw_loopStartLabel->setStyleSheet("color: grey; font-size: 10px;");
    vw_loopEndLabel = new QLabel("00:00");
    vw_loopEndLabel->setStyleSheet("color: grey; font-size: 10px;");
    QVBoxLayout *labelLayout = new QVBoxLayout;
    labelLayout->addWidget(vw_loopStartLabel);
    labelLayout->addWidget(vw_loopEndLabel);
    labelLayout->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QWidget *labelWidget = new QWidget;
    labelWidget->setLayout(labelLayout);
    vw_toolBar->addWidget(labelWidget);

    vw_elapsedLabel = new QLabel("0:00", this);
    vw_progressSlider = new QSlider(Qt::Horizontal, this);
    vw_progressSlider->setRange(0, 1000);
    vw_progressSlider->setFixedWidth(200);
    vw_progressSlider->setEnabled(false);
    vw_durationLabel = new QLabel("0:00", this);

    vw_progressSlider->setStyleSheet(
        "QSlider::groove:horizontal { background: #383; height: 4px; border-radius: 2px; }"
        "QSlider::handle:horizontal { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #66f, stop:1 #44d); border: 1px solid #222; width: 12px; height: 12px; border-radius: 6px; margin: -4px 0; }"
        "QSlider::handle:horizontal:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #88f, stop:1 #66d); }"
        );
    vw_elapsedLabel->setStyleSheet("color: #ccc;");
    vw_durationLabel->setStyleSheet("color: #ccc;");

    vw_elapsedLabel->setFixedWidth(40);
    vw_durationLabel->setFixedWidth(40);
    vw_progressSlider->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    vw_progressWidget = new QWidget(this);
    vw_progressLayout = new QHBoxLayout(vw_progressWidget);
    vw_progressLayout->setContentsMargins(0, 0, 0, 0);
    vw_progressLayout->setSpacing(4);
    vw_progressLayout->addWidget(vw_elapsedLabel);
    vw_progressLayout->addWidget(vw_progressSlider);
    vw_progressLayout->addWidget(vw_durationLabel);
    vw_progressLayout->addStretch(1);
    vw_toolBar->addWidget(vw_progressWidget);

    vw_volumeSlider = new QSlider(Qt::Horizontal, this);
    vw_volumeSlider->setRange(0, 100);
    vw_volumeSlider->setValue(50);
    vw_toolBar->addSeparator();
    vw_toolBar->addWidget(new QLabel("Volume:", this));
    vw_volumeSlider->setFixedWidth(80);
    vw_toolBar->addWidget(vw_volumeSlider);
    vw_audioOutput->setVolume(0.5);

    vw_spacer = new QWidget(this);
    vw_spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    vw_toolBar->addWidget(vw_spacer);

    connect(vw_playAction, &QAction::triggered, this, &VideoWindow::play);
    connect(vw_pauseAction, &QAction::triggered, this, &VideoWindow::pause);
    connect(vw_stopAction, &QAction::triggered, this, &VideoWindow::stop);
    connect(vw_loopAction, &QAction::toggled, this, &VideoWindow::updateLoopIcon);
    connect(vw_loopStartAction, &QAction::triggered, this, &VideoWindow::setLoopStart);
    connect(vw_loopEndAction, &QAction::triggered, this, &VideoWindow::setLoopEnd);
    connect(vw_loopClearAction, &QAction::triggered, this, &VideoWindow::clearLoop);
    connect(vw_rewindAction, &QAction::triggered, this, &VideoWindow::rewind);
    connect(vw_forwardAction, &QAction::triggered, this, &VideoWindow::fastForward);

    connect(vw_volumeSlider, &QSlider::valueChanged, this, [=](int value) {
        if (vw_audioOutput) vw_audioOutput->setVolume(value / 100.0);
    });

/*    connect(vw_player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
        if (vw_player && !vw_isSeeking && vw_player->duration() > 0) {
            qint64 range = vw_progressSlider->maximum();
            qint64 value = (pos * range) / vw_player->duration();
            vw_progressSlider->setValue(static_cast<int>(qBound(0, value, range)));
            vw_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));

            // Sync check: Assume ~1s lag, adjust if discrepancy grows
            static const qint64 expectedLag = 1000; // Initial guess based on your observation
            if (pos > expectedLag && (pos - vw_player->position()) > expectedLag + 500) { // Check if lag exceeds 1.5s
                qWarning() << "[VideoWindow] Excessive lag detected:" << (pos - vw_player->position()) << "ms, resetting";
                vw_player->setPosition(pos - expectedLag); // Attempt to realign
            }

            // Loop enforcement
            if (vw_loopStartMs != -1 && vw_loopEndMs != -1 && pos >= vw_loopEndMs) {
                vw_player->setPosition(vw_loopStartMs);
            }
        }
        updateLoopLabels();
    }); */

    connect(vw_player, &QMediaPlayer::positionChanged, this, &VideoWindow::onPositionChanged);
    connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        qDebug() << "[VideoWindow] Media status changed to:" << status;
    });
    connect(vw_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
        if (vw_player) {
            vw_progressSlider->setRange(0, static_cast<int>(dur));
            vw_durationLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(dur)).toString("m:ss"));
            vw_progressSlider->setEnabled(dur > 0);
        }
    });

    connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, &VideoWindow::handleMediaStatusChanged);
    connect(vw_player, &QMediaPlayer::errorOccurred, this, &VideoWindow::handleMediaError);
}

VideoWindow::~VideoWindow() {
    qDebug() << "[VideoWindow] Destructor called";
    if (vw_player) vw_player->stop(); // Stop but let Qt delete
    // Remove manual deletion of vw_player and vw_audioOutput
    delete vw_player;
    delete vw_videoWidget;
    delete vw_progressSlider;
    delete vw_elapsedLabel;
    qDebug() << "[VideoWindow] Destruction complete";
}

void VideoWindow::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) {
        event->ignore();
        return;
    }

    switch (event->key()) {
    case Qt::Key_P:
    case Qt::Key_V:
        if (vw_player) {
            if (vw_player->playbackState() == QMediaPlayer::PlayingState) {
                vw_player->pause();
                qDebug() << "[VideoWindow] Video paused via" << event->text();
            } else {
                vw_player->play();
                qDebug() << "[VideoWindow] Video played via" << event->text();
            }
        }
        break;
    default:
        QMainWindow::keyPressEvent(event);
        break;
    }
}

bool VideoWindow::eventFilter(QObject *obj, QEvent *event) {
    return QMainWindow::eventFilter(obj, event); // Simplified for now
}

void VideoWindow::setLoop(qint64 startTime, qint64 endTime) {
    qDebug() << "[VideoWindow] Setting loop:" << startTime << "-" << endTime;
    vw_loopStartMs = startTime;
    vw_loopEndMs = endTime;
    updateLoopLabels();
    if (vw_player) {
        if (vw_player->playbackState() == QMediaPlayer::StoppedState) {
            vw_player->play();
        } else if (vw_player->playbackState() != QMediaPlayer::StoppedState) {
            vw_player->setPosition(startTime);
            vw_player->play();
        }
    }
}

void VideoWindow::play() {
    qDebug() << "[VideoWindow] Playing video, status:" << (vw_player ? vw_player->mediaStatus() : QMediaPlayer::NoMedia);
    if (vw_player) {
        vw_player->play(); // Play immediately, let status handle errors
        qDebug() << "[VideoWindow] Playback started";
    }
}

void VideoWindow::pause() {
    qDebug() << "[VideoWindow] Pausing video";
    if (vw_player && vw_player->playbackState() == QMediaPlayer::PlayingState) {
        vw_player->pause();
    } else {
        qDebug() << "[VideoWindow] Pause ignored: Not in playing state";
    }
}

void VideoWindow::stop() {
    qDebug() << "[VideoWindow] Stopping video";
    if (vw_player && vw_player->playbackState() != QMediaPlayer::StoppedState) {
        vw_player->stop();
    } else {
        qDebug() << "[VideoWindow] Stop ignored: Already stopped";
    }
}

QMediaPlayer::MediaStatus VideoWindow::mediaStatus() const {
    return vw_player->mediaStatus(); // Delegate to the internal player
}

void VideoWindow::handleMediaStatusChanged(QMediaPlayer::MediaStatus status) {
    qDebug() << "[VideoWindow] Media status changed to:" << status;
    if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
        vw_progressSlider->setEnabled(true);
    } else if (status == QMediaPlayer::EndOfMedia) {
        vw_player->stop();
    }
}

void VideoWindow::handleMediaError(QMediaPlayer::Error error, const QString &errorString) {
    qWarning() << "[VideoWindow] Media error occurred:" << error << errorString;
    if (vw_player && error != QMediaPlayer::NoError) {
        qDebug() << "[VideoWindow] Current media source:" << vw_player->source().toString();
        qDebug() << "[VideoWindow] Media status:" << vw_player->mediaStatus();
        qDebug() << "[VideoWindow] Playback state:" << vw_player->playbackState();
        qDebug() << "[VideoWindow] Detailed error:" << vw_player->errorString();
    }
}

void VideoWindow::setMedia(const QUrl &mediaUrl) {
    qDebug() << "[VideoWindow] Setting media:" << mediaUrl.toString();
    if (vw_player) {
        vw_player->stop();
        vw_player->setSource(QUrl());
        vw_player->setSource(mediaUrl);
        vw_videoWidget->setVisible(true);
        vw_progressSlider->setValue(0);
        connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, [this, mediaUrl]() {
            if (vw_player->mediaStatus() == QMediaPlayer::LoadedMedia) {
                QMediaMetaData metadata = vw_player->metaData();
                QString audioCodec = metadata.value(QMediaMetaData::AudioCodec).toString();
                qDebug() << "[VideoWindow] Media format:" << (audioCodec.isEmpty() ? "Unknown" : audioCodec);
                qDebug() << "[VideoWindow] Media set, status:" << vw_player->mediaStatus() << "Error:" << vw_player->errorString();
                if (vw_player->error() != QMediaPlayer::NoError) {
                    qWarning() << "[VideoWindow] Error detected, skipping:" << vw_player->errorString();
                    emit mediaFailed();
                }
            }
        }, Qt::SingleShotConnection);
    }
}

/* void VideoWindow::setMedia(const QUrl &mediaUrl) {
    qDebug() << "[VideoWindow] Setting media:" << mediaUrl.toString();
    if (vw_player) {
        vw_player->stop();
        vw_player->setSource(QUrl()); // Clear previous
        vw_player->setSource(mediaUrl);
        vw_videoWidget->setVisible(true);
        vw_progressSlider->setValue(0); // Reset slider
        QMediaMetaData metadata = vw_player->metaData();
        QString audioCodec = metadata.value(QMediaMetaData::AudioCodec).toString();
        qDebug() << "[VideoWindow] Media format:" << (audioCodec.isEmpty() ? "Unknown" : audioCodec);
        qDebug() << "[VideoWindow] Media set, status:" << vw_player->mediaStatus() << "Error:" << vw_player->errorString();
        if (vw_player->error() != QMediaPlayer::NoError) {
            qWarning() << "[VideoWindow] Error detected, skipping:" << vw_player->errorString();
            emit mediaFailed();
        }
    }
} */

void VideoWindow::closeEvent(QCloseEvent *event) {
    qDebug() << "[VideoWindow] Close event triggered, playback state:" << (vw_player ? vw_player->playbackState() : QMediaPlayer::StoppedState);
    if (vw_player && vw_player->playbackState() != QMediaPlayer::StoppedState) {
        vw_player->pause(); // Pause instead of closing
        event->ignore();
        qWarning() << "[VideoWindow] Playback active, delaying close";
        return; // Exit early to avoid further processing
    }
    if (vw_player) vw_player->stop();
    event->accept();
    qDebug() << "[VideoWindow] Close accepted";
}

/* void VideoWindow::closeEvent(QCloseEvent *event) {
    qDebug() << "[VideoWindow] Close event triggered";
    if (vw_player) vw_player->stop();
    event->accept();
} */

void VideoWindow::setLoopStart() {
    if (vw_player) {
        vw_loopStartMs = vw_player->position();
        vw_loopAction->setChecked(false);
        qDebug() << "[VideoWindow] Loop start set to:" << vw_loopStartMs << "ms";
        updateLoopLabels();
    }
}

void VideoWindow::setLoopEnd() {
    if (vw_player) {
        qint64 end = vw_player->position();
        if (end > vw_loopStartMs && vw_loopStartMs != -1) {
            vw_loopEndMs = end;
            vw_loopAction->setChecked(false);
            qDebug() << "[VideoWindow] Loop end set to:" << vw_loopEndMs << "ms";
        } else {
            qDebug() << "[VideoWindow] Invalid loop end, ignored";
        }
        updateLoopLabels();
    }
}

void VideoWindow::clearLoop() {
    vw_loopStartMs = -1;
    vw_loopEndMs = -1;
    qDebug() << "[VideoWindow] Loop cleared";
    updateLoopLabels();
}

void VideoWindow::updateLoopLabels() {
    if (vw_loopStartLabel && vw_loopEndLabel) {
        if (vw_loopStartMs != -1) {
            vw_loopStartLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(vw_loopStartMs)).toString("m:ss"));
            vw_loopStartLabel->setStyleSheet("color: black; font-size: 10px;");
        } else {
            vw_loopStartLabel->setText("00:00");
            vw_loopStartLabel->setStyleSheet("color: grey; font-size: 10px;");
        }
        if (vw_loopEndMs != -1) {
            vw_loopEndLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(vw_loopEndMs)).toString("m:ss"));
            vw_loopEndLabel->setStyleSheet("color: black; font-size: 10px;");
        } else {
            vw_loopEndLabel->setText("00:00");
            vw_loopEndLabel->setStyleSheet("color: grey; font-size: 10px;");
        }
    }
}

void VideoWindow::rewind() {
    if (vw_player) {
        qint64 pos = vw_player->position() - 5000;
        vw_player->setPosition(pos < 0 ? 0 : pos);
        qDebug() << "[VideoWindow] Rewind to:" << vw_player->position() << "ms";
    }
}

void VideoWindow::fastForward() {
    if (vw_player) {
        qint64 pos = vw_player->position() + 5000;
        qint64 duration = vw_player->duration();
        vw_player->setPosition(pos > duration ? duration : pos);
        qDebug() << "[VideoWindow] Fast-forward to:" << vw_player->position() << "ms";
    }
}

void VideoWindow::checkLoopPosition(qint64 position) {
    if (vw_player && vw_loopStartMs != -1 && vw_loopEndMs != -1 && position >= vw_loopEndMs) {
        vw_player->setPosition(vw_loopStartMs);
        qDebug() << "[VideoWindow] Looping video back to:" << vw_loopStartMs;
    }
}

void VideoWindow::updateLoopIcon(bool checked) {
    if (vw_loopAction) {
        vw_loopAction->setIcon(QIcon(resolveAssetPath(checked ? "assets/icons/loop_on.png" : "assets/icons/loop_off.png")));
        if (checked) {
            vw_loopStartMs = -1;
            vw_loopEndMs = -1;
            if (vw_player) {
                qDebug() << "[VideoWindow] Full looping enabled";
                vw_player->setLoops(QMediaPlayer::Infinite);
            }
        } else {
            if (vw_player) {
                qDebug() << "[VideoWindow] Full looping disabled";
                vw_player->setLoops(1);
            }
        }
        updateLoopLabels();
    }
}

void VideoWindow::onPositionChanged(qint64 pos) {
    if (vw_player && !vw_isSeeking && vw_player->duration() > 0) {
        qDebug() << "[VideoWindow] Position changed:" << pos;
        qint64 range = vw_progressSlider->maximum();
        qint64 value = (pos * range) / vw_player->duration();
        vw_progressSlider->setValue(static_cast<int>(qBound(0, value, range)));
        vw_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));

        // Sync check: Assume ~1s lag, adjust if discrepancy grows
        static const qint64 expectedLag = 1000; // Initial guess
        if (pos > expectedLag && (pos - vw_player->position()) > expectedLag + 500) {
            qWarning() << "[VideoWindow] Excessive lag detected:" << (pos - vw_player->position()) << "ms, adjusting";
            vw_player->setPosition(pos - expectedLag);
        }

        // Loop enforcement
        if (vw_loopStartMs != -1 && vw_loopEndMs != -1 && pos >= vw_loopEndMs) {
            vw_player->setPosition(vw_loopStartMs);
        }
    }
    updateLoopLabels();
}
