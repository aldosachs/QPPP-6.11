#include "videowindow.h"
#include "utils.h" // Assuming utils.h contains resolveAssetPath
#include "screenlayoutmanager.h" // Assuming ScreenLayoutManager is correctly implemented
#include <QApplication>
#include <QDebug>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolTip>
#include <QTime>
#include <QActionGroup> // Useful for exclusive actions if needed (e.g., playback modes)
#include <QMessageBox> // For error messages
#include <QMediaMetaData>

// Constants for rewind/forward
static const qint64 SEEK_AMOUNT_MS = 5000; // 5 seconds

VideoWindow::VideoWindow(QWidget *parent)
    : QMainWindow(parent) // Removed redundant member initializer list
{
    // --- Initialize Core Multimedia Components First ---
    // These are children of 'this' (MainWindow), so Qt handles their deletion.
    vw_player = new QMediaPlayer(this);
    vw_audioOutput = new QAudioOutput(this);
    vw_videoWidget = new QVideoWidget(this);

    // Connect the player to its outputs (the "sinks")
    vw_player->setAudioOutput(vw_audioOutput);
    vw_player->setVideoOutput(vw_videoWidget);

    // --- Screen Layout Management ---
/*    auto& videolayoutManager = ScreenLayoutManager::instance();
    // Using preprocessor defines for build configurations is good.
    #if defined(DEVELOPMENT_TESTING) // set this *once* in screenlayoutmanager.cpp
        videolayoutManager.overrideDualMonitor(false);
    #else
        videolayoutManager.detectScreens();
    #endif

    qDebug() << "[VideoWindow] -> isSingleMonitor() =" << videolayoutManager.isSingleMonitor();
    if (videolayoutManager.isSingleMonitor()) {
        // Adjust for single monitor
        setGeometry(220, 300, 800, 600);
        qDebug() << "[VideoWindow] -> video single screen geometry set";
    } else {
        // Adjust for dual monitors
        setGeometry(2970, 35, 800, 600); // was 2950, 35, 800, 600...
        qDebug() << "[VideoWindow] -> video dual screen geometry set";
    }

//#if defined(HARD_CODED_SINGLE_MONITOR)  // set this *once* in screenlayoutmanager.h
//    setGeometry(220, 300, 800, 600);
//    qDebug() << "[VideoWindow] -> video single screen geometry *FORCED*";
//#endif
*/

//    setGeometry(1100, 35, 800, 600);  // dbl screen
//         setGeometry(280, 335, 800, 600); // old sng screen
    auto& applayoutManager = ScreenLayoutManager::instance();
    v_singleMonitor = (QGuiApplication::screens().count() == 1);

    if (applayoutManager.isSingleMonitor()||v_singleMonitor) {
        setGeometry(280, 335, 800, 600);
        qDebug() << "[VideoWindow l.61] -> app single screen = (280, 335, 560, 440)";
    } else {
        setGeometry(1100, 35, 800, 600);
        qDebug() << "[VideoWindow l.64] -> app dual screen = (1100, 35, 800, 600)";
    }

//    setGeometry(1100, 35, 560, 440);    // new sng screen

    setCentralWidget(vw_videoWidget); // Set the video widget as the central widget

    setupUI();       // Call helper to set up all UI elements
    setupConnections(); // Call helper to set up all connections

    // CRUCIAL: Call the unified update function to set the initial state of all controls
    updateControlStates();

    vw_volumeSlider->setValue(50); // Set initial volume
    vw_audioOutput->setVolume(0.5); // Sync QAudioOutput volume
}

VideoWindow::~VideoWindow() {
    qDebug() << "[VideoWindow] Destructor called";
    if (vw_player) {
        vw_player->stop();
    }
    qDebug() << "[VideoWindow] Destruction complete";
}

/**
 * @brief Sets up all UI elements for the VideoWindow.
 */
void VideoWindow::setupUI() {
    vw_toolBar = new QToolBar(this);
    vw_toolBar->setObjectName("VideoPlayerToolBar"); // Give it an object name
    vw_toolBar->setIconSize(QSize(16, 16)); // Slightly larger icons for better visibility
    addToolBar(Qt::TopToolBarArea, vw_toolBar);

    // Actions
    vw_rewtostartAction = new QAction(QIcon(resolveAssetPath("assets/icons/rewindtostart.png")), "Rewind to start...", this);
    vw_rewindAction = new QAction(QIcon(resolveAssetPath("assets/icons/rewind.png")), "Rewind", this);
    vw_forwardAction = new QAction(QIcon(resolveAssetPath("assets/icons/forward.png")), "Fast Forward", this);
    vw_fastfwdtoendAction = new QAction(QIcon(resolveAssetPath("assets/icons/fastfwdtoend.png")), "FFwd to end of file", this);
    vw_playAction = new QAction(QIcon(resolveAssetPath("assets/icons/play.png")), "Play", this);
    vw_pauseAction = new QAction(QIcon(resolveAssetPath("assets/icons/pause.png")), "Pause", this);
    vw_stopAction = new QAction(QIcon(resolveAssetPath("assets/icons/stop.png")), "Stop", this);
    vw_trackLoopAction = new QAction(QIcon(resolveAssetPath("assets/icons/track_loop_off.png")), "Toggle Full Loop", this);
    vw_trackLoopAction->setCheckable(true); // Allows toggling between on/off icon
    vw_segLoopStartAction = new QAction(QIcon(resolveAssetPath("assets/icons/seg_loop_start.png")), "Set Loop Start", this);
    vw_segLoopEndAction = new QAction(QIcon(resolveAssetPath("assets/icons/seg_loop_end.png")), "Set Loop End", this);
    vw_segLoopClearAction = new QAction(QIcon(resolveAssetPath("assets/icons/seg_loop_clear.png")), "Clear Loop", this);

    // Add actions to toolbar
    vw_toolBar->addAction(vw_rewtostartAction);
    vw_toolBar->addAction(vw_rewindAction);
    vw_toolBar->addAction(vw_forwardAction);
    vw_toolBar->addAction(vw_fastfwdtoendAction);
    vw_toolBar->addAction(vw_playAction);
    vw_toolBar->addAction(vw_pauseAction);
    vw_toolBar->addAction(vw_stopAction);
    vw_toolBar->addAction(vw_trackLoopAction);
    vw_toolBar->addSeparator();
    vw_toolBar->addAction(vw_segLoopStartAction);
    vw_toolBar->addAction(vw_segLoopEndAction);
    vw_toolBar->addAction(vw_segLoopClearAction);

    // Loop labels (nested in a widget for layout)
    vw_segLoopStartLabel = new QLabel(this);
    vw_segLoopStartLabel->setText("00:00");
    vw_segLoopStartLabel->setStyleSheet("color: #888; font-size: 10px; margin-left: 5px;"); // More subtle grey

    vw_segLoopEndLabel = new QLabel(this);
    vw_segLoopEndLabel->setText("00:00");
    vw_segLoopEndLabel->setStyleSheet("color: #888; font-size: 10px; margin-left: 5px;"); // More subtle grey

    QVBoxLayout *segLoopLabelLayout = new QVBoxLayout();
    segLoopLabelLayout->setContentsMargins(0, 0, 0, 0);
    segLoopLabelLayout->setSpacing(0);
    segLoopLabelLayout->addWidget(vw_segLoopStartLabel);
    segLoopLabelLayout->addWidget(vw_segLoopEndLabel);

    QWidget *segLoopLabelWidget = new QWidget(this);
    segLoopLabelWidget->setLayout(segLoopLabelLayout);
    vw_toolBar->addWidget(segLoopLabelWidget);
    vw_toolBar->addSeparator();

    // Progress bar (nested in a widget for layout)
    vw_elapsedLabel = new QLabel("0:00", this);
    vw_progressSlider = new QSlider(Qt::Horizontal, this);
    vw_progressSlider->setRange(0, 0); // Initial range is 0
    vw_progressSlider->setTracking(true); // Update while dragging
    vw_progressSlider->setFixedWidth(160); // Give it a sensible default width
    vw_durationLabel = new QLabel("0:00", this);

    // Styling the slider with a modern look
    vw_progressSlider->setStyleSheet(
        "QSlider::groove:horizontal { background: #555; height: 6px; border-radius: 3px; }"
        "QSlider::handle:horizontal { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #66f, stop:1 #44d); "
        "border: 1px solid #222; width: 16px; height: 16px; border-radius: 8px; margin: -5px 0; }"
        "QSlider::handle:horizontal:hover { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #88f, stop:1 #66d); }"
        "QSlider::sub-page:horizontal { background: #007bff; border-radius: 3px; }" // Blue progress
        );
    vw_elapsedLabel->setStyleSheet("color: #eee; font-weight: bold;");
    vw_durationLabel->setStyleSheet("color: #eee;");

    QHBoxLayout *progressLayout = new QHBoxLayout();
    progressLayout->setContentsMargins(0, 0, 0, 0);
    progressLayout->setSpacing(5);
    progressLayout->addWidget(vw_elapsedLabel);
    progressLayout->addWidget(vw_progressSlider);
    progressLayout->addWidget(vw_durationLabel);

    QWidget *progressWidget = new QWidget(this);
    progressWidget->setLayout(progressLayout);
    vw_toolBar->addWidget(progressWidget);
    vw_toolBar->addSeparator();

    // Volume Slider
    vw_volumeSlider = new QSlider(Qt::Horizontal, this);
    vw_volumeSlider->setRange(0, 100);
    vw_toolBar->addWidget(new QLabel("Vol:", this));
    vw_volumeSlider->setFixedWidth(80);
    vw_toolBar->addWidget(vw_volumeSlider);

    // Spacer to push elements to left
    QWidget *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    vw_toolBar->addWidget(spacer);
}

/**
 * @brief Sets up all signal/slot connections for the VideoWindow.
 */
void VideoWindow::setupConnections() {
    // Player controls
    connect(vw_playAction, &QAction::triggered, this, &VideoWindow::play);
    connect(vw_pauseAction, &QAction::triggered, this, &VideoWindow::pause);
    connect(vw_stopAction, &QAction::triggered, this, &VideoWindow::stop);
    connect(vw_rewtostartAction, &QAction::triggered, this, &VideoWindow::rewToStart);
    connect(vw_rewindAction, &QAction::triggered, this, &VideoWindow::rewind);
    connect(vw_forwardAction, &QAction::triggered, this, &VideoWindow::fastForward);
    connect(vw_fastfwdtoendAction, &QAction::triggered, this, &VideoWindow::fastfwdToEnd);

    // Track looping controls
    connect(vw_trackLoopAction, &QAction::toggled, this, &VideoWindow::updateTrackLoopIcon);

    // Segment looping controls (using direct function pointers, which is fine)
    connect(vw_segLoopStartAction, &QAction::triggered, this, &VideoWindow::segLoopStart);
    connect(vw_segLoopEndAction, &QAction::triggered, this, &VideoWindow::segLoopEnd);
    connect(vw_segLoopClearAction, &QAction::triggered, this, &VideoWindow::clearSegLoop);

    // Volume control
    connect(vw_volumeSlider, &QSlider::valueChanged, this, [this](int value) {
        if (vw_audioOutput) vw_audioOutput->setVolume(value / 100.0);
    });

    // Player status and progress updates
    connect(vw_player, &QMediaPlayer::positionChanged, this, &VideoWindow::onPositionChanged);
    connect(vw_player, &QMediaPlayer::durationChanged, this, &VideoWindow::onDurationChanged);
    connect(vw_player, &QMediaPlayer::errorOccurred, this, &VideoWindow::handleMediaError);

    // --- RE-ENABLED AND CORRECTED CONNECTIONS ---

    // Use a lambda to connect mediaStatusChanged. The lambda accepts the 'status' argument
    // and then calls handleMediaStatusChanged and then updates controls.
    connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status){
        this->handleMediaStatusChanged(status); // Call the dedicated handler
        // Now, update the UI controls. We get the playback state from the player.
        this->updateControlStates(vw_player->playbackState());
    });

    // Connect playbackStateChanged directly to the slot, as the signature matches
    connect(vw_player, &QMediaPlayer::playbackStateChanged, this, &VideoWindow::updateControlStates);

    // Use a lambda for sourceChanged to ignore the QUrl argument and update the controls.
    connect(vw_player, &QMediaPlayer::sourceChanged, this, [this](const QUrl& /*source*/){
        // When the source changes, we need to update the controls.
        // The player is in StoppedState at this point, but mediaStatus will change to Loading/Loaded.
        this->updateControlStates(vw_player->playbackState());
    });

    // Slider interaction to prevent jumps while dragging
    connect(vw_progressSlider, &QSlider::sliderPressed, this, &VideoWindow::onProgressSliderPressed);
    connect(vw_progressSlider, &QSlider::sliderReleased, this, &VideoWindow::onProgressSliderReleased);
    connect(vw_progressSlider, &QSlider::valueChanged, this, &VideoWindow::onProgressSliderMoved);
}

/**
 * @brief Unified slot to update the enabled state of all control buttons.
 * @param state The current playback state (provided by the signal, or defaults).
 */
void VideoWindow::updateControlStates(QMediaPlayer::PlaybackState state) {
    qDebug() << "[VideoWindow] updateControlStates() called. Signal State:" << state
             << "Player State (internal):" << vw_player->playbackState();

    // A more robust check for media being available/set
    bool isMediaAvailable = vw_player && vw_player->source().isValid() && vw_player->duration() > 0;
    bool isSeekable = vw_player && vw_player->isSeekable() && vw_player->duration() > 0;

    // --- Playback Controls ---
    // The play button is enabled if media is available and it's not already playing.
    vw_playAction->setEnabled(isMediaAvailable && state != QMediaPlayer::PlayingState);

    // Pause is enabled only when we are playing.
    vw_pauseAction->setEnabled(state == QMediaPlayer::PlayingState);

    // Stop is enabled if we are playing or paused.
    vw_stopAction->setEnabled(state == QMediaPlayer::PlayingState || state == QMediaPlayer::PausedState);

    // --- Progress and seek controls ---
    vw_rewindAction->setEnabled(isSeekable);
    vw_forwardAction->setEnabled(isSeekable);
    vw_progressSlider->setEnabled(isSeekable);

    // --- Loop Controls ---
    vw_trackLoopAction->setEnabled(isMediaAvailable);
    vw_segLoopStartAction->setEnabled(isMediaAvailable);
    vw_segLoopEndAction->setEnabled(isMediaAvailable);

    bool segLoopIsSet = (vw_segLoopStartMs != -1 || vw_segLoopEndMs != -1);
    if (vw_segLoopClearAction) {
        // The clear button should be enabled if a loop is set, regardless of playback state.
        vw_segLoopClearAction->setEnabled(isMediaAvailable && segLoopIsSet);
        if (isMediaAvailable && segLoopIsSet) {
            qDebug() << "[VideoWindow] clearSegLoopAction ENABLED. Segment loop is set.";
        } else {
            qDebug() << "[VideoWindow] clearSegLoopAction DISABLED. No segment loop set.";
        }
    }
}

/**
 * @brief Sets the media source for the player.
 * @param mediaUrl The URL of the media file.
 */
void VideoWindow::setMedia(const QUrl &mediaUrl) {
    qDebug() << "[VideoWindow] Setting media:" << mediaUrl.toString();
    if (vw_player) {
        vw_player->stop(); // Stop current playback
        vw_player->setSource(mediaUrl);
        vw_videoWidget->setVisible(true); // Ensure video widget is visible
        vw_progressSlider->setValue(0); // Reset slider

        // Connect a single-shot connection to get metadata once media is loaded.
        connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
            if (status == QMediaPlayer::LoadedMedia) {
                QMediaMetaData metadata = vw_player->metaData();
                QString audioCodec = metadata.value(QMediaMetaData::AudioCodec).toString();
                QString videoCodec = metadata.value(QMediaMetaData::VideoCodec).toString();
                qDebug() << "[VideoWindow] Media loaded. Audio Codec:" << (audioCodec.isEmpty() ? "N/A" : audioCodec)
                         << "Video Codec:" << (videoCodec.isEmpty() ? "N/A" : videoCodec);
                qDebug() << "[VideoWindow] Media set, status:" << vw_player->mediaStatus() << "Error:" << vw_player->errorString();

                // If there's an error after loading (e.g., unsupported format), emit signal
                if (vw_player->error() != QMediaPlayer::NoError) {
                    qWarning() << "[VideoWindow] Error detected after loading media:" << vw_player->errorString();
                    emit mediaFailed();
                }
            }
        }, Qt::SingleShotConnection);
    }
}

/**
 * @brief Initiates playback.
 */
void VideoWindow::play() {
    qDebug() << "[VideoWindow] Attempting to play video. Current status:" << vw_player->mediaStatus();
    if (vw_player && vw_player->source().isValid()) {
        vw_player->play();
        qDebug() << "[VideoWindow] Playback initiated.";
        // Let's explicitly call update here, too, just in case.
        // updateControlStates(vw_player->playbackState()); // No, don't do this. The signal will do it.
    } else {
        qWarning() << "[VideoWindow] Cannot play: No valid media source set.";
    }
}
void VideoWindow::pause() {
    qDebug() << "[VideoWindow] Attempting to pause video.";
    if (vw_player && vw_player->playbackState() == QMediaPlayer::PlayingState) {
        vw_player->pause();
        qDebug() << "[VideoWindow] Playback paused.";
    } else {
        qDebug() << "[VideoWindow] Pause ignored: Not in playing state.";
    }
}
void VideoWindow::stop() {
    qDebug() << "[VideoWindow] Attempting to stop video.";
    if (vw_player && vw_player->playbackState() != QMediaPlayer::StoppedState) {
        vw_player->stop();
        qDebug() << "[VideoWindow] Playback stopped.";
    } else {
        qDebug() << "[VideoWindow] Stop ignored: Already stopped.";
    }
}

/**
 * @brief Returns the current media status of the player.
 */
QMediaPlayer::MediaStatus VideoWindow::mediaStatus() const {
    return vw_player->mediaStatus();
}

/**
 * @brief Handles changes in media status.
 * @param status The new media status.
 */
void VideoWindow::handleMediaStatusChanged(QMediaPlayer::MediaStatus status) {
    qDebug() << "[VideoWindow] Media status changed to:" << status;
    if (status == QMediaPlayer::EndOfMedia) {
        // The player's built-in loop functionality handles full-track loops.
        // We only need to check for the track loop action to potentially seek and play.
        if (vw_trackLoopAction->isChecked()) {
            qDebug() << "[VideoWindow] EndOfMedia: Full looping is enabled.";
        } else {
            // Not looping or loop is off, stop player
            vw_player->stop(); // This will also trigger PlaybackStateChanged to StoppedState
            qDebug() << "[VideoWindow] EndOfMedia: Playback stopped.";
        }
    } else if (status == QMediaPlayer::InvalidMedia) {
        qWarning() << "[VideoWindow] Invalid media detected!";
        emit mediaFailed(); // Signal to main window that this media failed
        vw_player->stop(); // Stop any pending actions
    }
}

/**
 * @brief Handles media playback errors.
 * @param error The type of error.
 * @param errorString A descriptive string for the error.
 */
void VideoWindow::handleMediaError(QMediaPlayer::Error error, const QString &errorString) {
    if (error != QMediaPlayer::NoError) {
        qWarning() << "[VideoWindow] Media error occurred:" << error << errorString;
        qDebug() << "[VideoWindow] Current media source:" << vw_player->source().toString();
        qDebug() << "[VideoWindow] Media status at error:" << vw_player->mediaStatus();
        qDebug() << "[VideoWindow] Playback state at error:" << vw_player->playbackState();
        qDebug() << "[VideoWindow] Detailed error string from player:" << vw_player->errorString();
        QMessageBox::warning(this, "Media Playback Error",
                             QString("An error occurred during media playback:\n%1").arg(errorString));
        emit mediaFailed(); // Notify parent window of the failure
    }
}

/**
 * @brief Overrides the close event to handle playback before closing.
 * @param event The close event.
 */
void VideoWindow::closeEvent(QCloseEvent *event) {
    qDebug() << "[VideoWindow] Close event triggered.";
    if (vw_player) {
        vw_player->stop(); // Stop playback when window is closed
    }
    event->accept(); // Allow the window to close
    emit windowClosed(); // Emit a signal indicating the window is closing
    qDebug() << "[VideoWindow] Close accepted, window closing.";
}

/**
 * @brief Handles key press events for hotkeys.
 * @param event The key event.
 */
void VideoWindow::keyPressEvent(QKeyEvent *event) {
    // Ignore auto-repeat events to prevent multiple triggers from holding a key down
    if (event->isAutoRepeat()) {
        event->ignore();
        return;
    }

    switch (event->key()) {
    case Qt::Key_Space: // Common hotkey for play/pause
    case Qt::Key_P:
    case Qt::Key_V: // Based on your previous code
        if (vw_player && vw_player->source().isValid()) {
            if (vw_player->playbackState() == QMediaPlayer::PlayingState) {
                vw_player->pause();
                qDebug() << "[VideoWindow] Video paused via hotkey:" << event->text();
            } else {
                vw_player->play();
                qDebug() << "[VideoWindow] Video played via hotkey:" << event->text();
            }
        } else {
            qDebug() << "[VideoWindow] Hotkey ignored: No valid media source.";
        }
        break;
    case Qt::Key_Left: // Rewind hotkey
        rewind();
        break;
    case Qt::Key_Right: // Fast forward hotkey
        fastForward();
        break;
    case Qt::Key_S: // Stop hotkey
        stop();
        break;
    case Qt::Key_L: // Toggle full loop hotkey
        vw_trackLoopAction->toggle();
        break;
    case Qt::Key_I: // Set loop in hotkey
        segLoopStart();
        break;
    case Qt::Key_O: // Set loop out hotkey
        segLoopEnd();
        break;

    case Qt::Key_C: // Clear loop hotkey
        clearSegLoop();
        break;

    default:
        // Pass other key events up to the base class
        QMainWindow::keyPressEvent(event);
        break;
    }
}

/**
 * @brief Sets specific loop start and end points for playback.
 * @param startTime The start time of the loop in milliseconds.
 * @param endTime The end time of the loop in milliseconds.
 */
void VideoWindow::setSegLoop(qint64 vw_segStartTime, qint64 vw_segEndTime) {
    if (vw_segStartTime < 0 || vw_segEndTime < 0 || vw_segStartTime >= vw_segEndTime) {
        qWarning() << "[VideoWindow] Invalid loop points provided:" << vw_segStartTime << "-" << vw_segEndTime;
        clearSegLoop(); // Clear if invalid
        return;
    }
    qDebug() << "[VideoWindow] Setting loop:" << vw_segStartTime << "-" << vw_segEndTime;
    vw_segLoopStartMs = vw_segStartTime;
    vw_segLoopEndMs = vw_segEndTime;

    // Deactivate full loop toggle when specific loop is set
    vw_trackLoopAction->setChecked(false);

    updateSegLoopLabels();

    if (vw_player) {
        // If not playing, or current position is outside loop, seek to start and play
        if (vw_player->playbackState() == QMediaPlayer::StoppedState ||
            vw_player->position() < vw_segLoopStartMs || vw_player->position() >= vw_segLoopEndMs) {
            vw_player->setPosition(vw_segStartTime);
        }
        vw_player->play();
    }
}

/**
 * @brief Updates the labels displaying loop start and end times.
 */
void VideoWindow::segLoopStart() {
    qint64 currentPos = vw_player->position();
    qDebug() << "[VideoWindow] Setting segment loop start to:" << currentPos;
    vw_segLoopStartMs = currentPos;

    // If the end time is already set and is before the new start time, clear it.
    if (vw_segLoopEndMs != -1 && vw_segLoopEndMs < vw_segLoopStartMs) {
        vw_segLoopEndMs = -1;
        qDebug() << "[VideoWindow] Cleared loop end as it was before the new start time.";
    }

    if (vw_trackLoopAction && vw_trackLoopAction->isChecked()) {
        vw_trackLoopAction->setChecked(false);
        qDebug() << "[VideoWindow] Toggling off track loop as a segment loop is now active.";
    }
    // Corrected call: Pass the current playback state from the player.
    updateControlStates(vw_player->playbackState());
    updateSegLoopLabels();
}

void VideoWindow::segLoopEnd() {
    qint64 currentPos = vw_player->position();
    qDebug() << "[VideoWindow] Setting segment loop end to:" << currentPos;
    vw_segLoopEndMs = currentPos;

    // If the start time is not set or is after the new end time, clear it.
    if (vw_segLoopStartMs != -1 && vw_segLoopStartMs > vw_segLoopEndMs) {
        vw_segLoopStartMs = -1;
        qDebug() << "[VideoWindow] Cleared loop start as it was after the new end time.";
    }

    if (vw_trackLoopAction && vw_trackLoopAction->isChecked()) {
        vw_trackLoopAction->setChecked(false);
        qDebug() << "[VideoWindow] Toggling off track loop as a segment loop is now active.";
    }
    // Corrected call: Pass the current playback state from the player.
    updateControlStates(vw_player->playbackState());
    updateSegLoopLabels();
}

void VideoWindow::clearSegLoop() {
    qDebug() << "[VideoWindow] clearSegLoop() called.";
    vw_segLoopStartMs = -1;
    vw_segLoopEndMs = -1;
    qDebug() << "[VideoWindow] Segment loop times reset.";

    // Corrected call: Pass the current playback state from the player.
    updateControlStates(vw_player->playbackState());
    updateSegLoopLabels();
}

/**
 * @brief Helper function to format milliseconds into m:ss string for labels.
 * @param milliseconds The time in milliseconds.
 * @param label The QLabel to update.
 */
void VideoWindow::formatTime(qint64 milliseconds, QLabel* label) {
    if (milliseconds >= 0) {
        label->setText(QTime(0, 0).addMSecs(static_cast<int>(milliseconds)).toString("m:ss"));
    } else {
        label->setText("0:00");
    }
}

/**
 * @brief Rewinds the video by a predefined amount.
 */
void VideoWindow::rewToStart() {
    if (vw_player && vw_player->source().isValid()) {
        //qint64 pos = vw_player->position() - SEEK_AMOUNT_MS;
        vw_player->setPosition(0);
        qDebug() << "[VideoWindow] Rewind to start.";
    }
}
void VideoWindow::rewind() {
    if (vw_player && vw_player->source().isValid()) {
        qint64 pos = vw_player->position() - SEEK_AMOUNT_MS;
        vw_player->setPosition(pos < 0 ? 0 : pos);
        qDebug() << "[VideoWindow] Rewind to:" << vw_player->position() << "ms";
    }
}

/**
 * @brief Fast forwards the video by a predefined amount.
 */
void VideoWindow::fastForward() {
    if (vw_player && vw_player->source().isValid()) {
        qint64 pos = vw_player->position() + SEEK_AMOUNT_MS;
        qint64 duration = vw_player->duration();
        vw_player->setPosition(pos > duration ? duration : pos);
        qDebug() << "[VideoWindow] Fast-forward to:" << vw_player->position() << "ms";
    }
}

void VideoWindow::fastfwdToEnd() {
    if (vw_player && vw_player->source().isValid()) {
        //qint64 pos = vw_player->position() + SEEK_AMOUNT_MS;
        //qint64 duration = vw_player->duration();
        vw_player->setPosition(9000000);
        qDebug() << "[VideoWindow] Fast-forward to end of file...";
    }
}

/**
 * @brief Updates the loop icon based on the 'checked' state of the action.
 * Also manages QMediaPlayer's internal looping (for full media loop).
 * @param checked True if the action is checked (loop on), false otherwise.
 */
void VideoWindow::updateTrackLoopIcon(bool checked) {
    if (vw_trackLoopAction) {
        vw_trackLoopAction->setIcon(QIcon(resolveAssetPath(checked ? "assets/icons/loop_on.png" : "assets/icons/loop_off.png")));
        if (checked) {
            // When full loop is checked, disable custom A-B loop points visually and internally
            vw_trackLoopStartMs = -1;
            vw_trackLoopEndMs = -1;
            if (vw_player) {
                qDebug() << "[VideoWindow] Full looping enabled (QMediaPlayer::Infinite)";
                vw_player->setLoops(QMediaPlayer::Infinite); // Tell player to loop track indefinitely
            }
        } else {
            // When full loop is unchecked, reset player loops to default (play once)
            if (vw_player) {
                qDebug() << "[VideoWindow] Full looping disabled (QMediaPlayer::Once)";
                vw_player->setLoops(1); // Play only once
            }
        }
    }
}

/**
 * @brief Updates the UI elements (elapsed time, slider position) when the player's position changes.
 * @param pos The current playback position in milliseconds.
 */
void VideoWindow::onPositionChanged(qint64 pos) {
    // Prevent slider jumping if the user is dragging it
    if (vw_isSeeking) {
        return;
    }

    // Update the UI slider and elapsed time label
    if (vw_progressSlider) {
        vw_progressSlider->setValue(pos);
    }
    formatTime(pos, vw_elapsedLabel);

    // --- Segment Loop Logic ---
    // Check if a segment loop is active and if we've passed the end point.
    // We check vw_segLoopEndMs > 0 to ensure it's a valid end time.
    if (vw_segLoopEndMs > 0 && pos >= vw_segLoopEndMs) {
        qDebug() << "[VideoWindow] Custom Loop: Looping back to:" << vw_segLoopStartMs;
        // The check 'vw_segLoopStartMs != -1' ensures we have a valid start point.
        if (vw_segLoopStartMs != -1) {
            vw_player->setPosition(vw_segLoopStartMs);
        } else {
            // If there's no start point, just reset to the beginning of the track
            vw_player->setPosition(0);
        }
    }
}
void VideoWindow::updateSegLoopLabels() {
    // Update the start loop label
    if (vw_segLoopStartMs != -1) {
        formatTime(vw_segLoopStartMs, vw_segLoopStartLabel);
    } else {
        vw_segLoopStartLabel->setText("Start: --:--");
    }

    // Update the end loop label
    if (vw_segLoopEndMs != -1) {
        formatTime(vw_segLoopEndMs, vw_segLoopEndLabel);
    } else {
        vw_segLoopEndLabel->setText("End: --:--");
    }
}

/**
 * @brief Updates the slider range and duration label when the media's duration changes.
 * @param dur The new duration in milliseconds.
 */
void VideoWindow::onDurationChanged(qint64 dur) {
    if (vw_player) {
        vw_progressSlider->setRange(0, static_cast<int>(dur));
        vw_durationLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(dur)).toString("m:ss"));
        // The logic for enabling the slider is now in updateControlStates,
        // which is a better place for all UI state logic.
        qDebug() << "[VideoWindow] Duration changed to:" << dur << "ms";
    }
}

/**
 * @brief Handles when the progress slider is pressed (user starts dragging).
 */
void VideoWindow::onProgressSliderPressed() {
    vw_isSeeking = true;
    qDebug() << "[VideoWindow] Slider pressed, seeking mode engaged.";
}

/**
 * @brief Handles when the progress slider is released (user stops dragging).
 */
void VideoWindow::onProgressSliderReleased() {
    vw_isSeeking = false;
    if (vw_player && vw_player->isSeekable()) {
        // Set player position to slider value when released
        vw_player->setPosition(vw_progressSlider->value());
        qDebug() << "[VideoWindow] Slider released, seeking to:" << vw_progressSlider->value() << "ms";
    }
}

/**
 * @brief Handles when the progress slider's value changes (during user drag).
 * This updates the elapsed time label in real-time as the user scrubs.
 * @param value The new slider value.
 */
void VideoWindow::onProgressSliderMoved(int value) {
    if (vw_isSeeking) {
        // Only update elapsed label during active seeking
        vw_elapsedLabel->setText(QTime(0, 0).addMSecs(value).toString("m:ss"));
        // The actual player position is set only on sliderReleased
    }
}
