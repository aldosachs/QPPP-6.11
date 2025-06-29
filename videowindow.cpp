#include "videowindow.h"
#include "utils.h" // Assuming utils.h contains resolveAssetPath
#include "screenlayoutmanager.h" // Assuming ScreenLayoutManager is correctly implemented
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
    : QMainWindow(parent), vw_segLoopStartMs(-1), vw_segLoopEndMs(-1)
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
    auto& videolayoutManager = ScreenLayoutManager::instance();
// Using preprocessor defines for build configurations is good.
#if defined(DEVELOPMENT_TESTING)
    videolayoutManager.overrideDualMonitor(true);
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
        setGeometry(2950, 35, 800, 600);
        qDebug() << "[VideoWindow] -> video dual screen geometry set";
    }

    setCentralWidget(vw_videoWidget); // Set the video widget as the central widget

    setupUI();          // Call helper to set up all UI elements
    setupConnections(); // Call helper to set up all connections

    // Initial state for controls
    updatePlayControls(QMediaPlayer::StoppedState); // Disable play/pause/stop initially
    vw_progressSlider->setEnabled(false); // Disable slider until media loaded
    vw_volumeSlider->setValue(50); // Set initial volume
    vw_audioOutput->setVolume(0.5); // Sync QAudioOutput volume
}

VideoWindow::~VideoWindow() {
    qDebug() << "[VideoWindow] Destructor called";
    // All member objects with 'this' as parent are automatically deleted by Qt.
    // No manual 'delete' calls are needed here for vw_player, vw_videoWidget, etc.
    // The vw_player->stop() call is sufficient if we want to ensure it halts cleanly.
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
    vw_toolBar->setIconSize(QSize(24, 24)); // Slightly larger icons for better visibility
    addToolBar(Qt::TopToolBarArea, vw_toolBar);

    // Actions
    vw_rewindAction = new QAction(QIcon(resolveAssetPath("assets/icons/rewind.png")), "Rewind", this);
    vw_forwardAction = new QAction(QIcon(resolveAssetPath("assets/icons/forward.png")), "Fast Forward", this);
    vw_playAction = new QAction(QIcon(resolveAssetPath("assets/icons/play.png")), "Play", this);
    vw_pauseAction = new QAction(QIcon(resolveAssetPath("assets/icons/pause.png")), "Pause", this);
    vw_stopAction = new QAction(QIcon(resolveAssetPath("assets/icons/stop.png")), "Stop", this);
    vw_trackLoopAction = new QAction(QIcon(resolveAssetPath("assets/icons/track_loop_off.png")), "Toggle Full Loop", this);
    vw_trackLoopAction->setCheckable(true); // Allows toggling between on/off icon
    vw_segLoopStartAction = new QAction(QIcon(resolveAssetPath("assets/icons/seg_loop_start.png")), "Set Loop Start", this);
    vw_segLoopEndAction = new QAction(QIcon(resolveAssetPath("assets/icons/seg_loop_end.png")), "Set Loop End", this);
    vw_segLoopClearAction = new QAction(QIcon(resolveAssetPath("assets/icons/seg_loop_clear.png")), "Clear Loop", this);

    // Add actions to toolbar
    vw_toolBar->addAction(vw_rewindAction);
    vw_toolBar->addAction(vw_forwardAction);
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
    connect(vw_rewindAction, &QAction::triggered, this, &VideoWindow::rewind);
    connect(vw_forwardAction, &QAction::triggered, this, &VideoWindow::fastForward);

    // Track looping controls
    connect(vw_trackLoopAction, &QAction::toggled, this, &VideoWindow::updateTrackLoopIcon);
    // Segment looping controls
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
    connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, &VideoWindow::handleMediaStatusChanged);
    connect(vw_player, &QMediaPlayer::errorOccurred, this, &VideoWindow::handleMediaError);
    connect(vw_player, &QMediaPlayer::playbackStateChanged, this, &VideoWindow::updatePlayControls);

    // Slider interaction to prevent jumps while dragging
    connect(vw_progressSlider, &QSlider::sliderPressed, this, &VideoWindow::onProgressSliderPressed);
    connect(vw_progressSlider, &QSlider::sliderReleased, this, &VideoWindow::onProgressSliderReleased);
    // Connect valueChanged for *seeking* only when not being dragged
    connect(vw_progressSlider, &QSlider::valueChanged, this, &VideoWindow::onProgressSliderMoved);

    // In VideoWindow::setupConnections()
    connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, &VideoWindow::updateControlStates);
    connect(vw_player, &QMediaPlayer::playbackStateChanged, this, &VideoWindow::updateControlStates);
    connect(vw_player, &QMediaPlayer::sourceChanged, this, &VideoWindow::updateControlStates);

    // Connect segment loop actions to slots
    bool clearConnectSuccess = connect(vw_segLoopClearAction, &QAction::triggered, this, &VideoWindow::clearSegLoop);
    qDebug() << "[VideoWindow] clearSegLoop action connected:" << (clearConnectSuccess ? "SUCCESS" : "FAIL");

    bool startConnectSuccess = connect(vw_segLoopStartAction, &QAction::triggered, this, &VideoWindow::segLoopStart);
    qDebug() << "[VideoWindow] segLoopStart action connected:" << (startConnectSuccess ? "SUCCESS" : "FAIL");

    bool endConnectSuccess = connect(vw_segLoopEndAction, &QAction::triggered, this, &VideoWindow::segLoopEnd);
    qDebug() << "[VideoWindow] segLoopEnd action connected:" << (endConnectSuccess ? "SUCCESS" : "FAIL");

    // Connect hotkeys
    // Note: Hotkeys should be added as QShortcut or handled in keyPressEvent.
    // Your keyPressEvent is already set up to handle 'C' for clearing the loop.
    // The other loop actions ('S' and 'E') can also be added here.
}

void VideoWindow::updateControlStates() {
    bool loopIsSet = (vw_segLoopStartMs != -1 || vw_segLoopEndMs != -1);

    if (vw_segLoopClearAction) {
        vw_segLoopClearAction->setEnabled(loopIsSet);
        if (loopIsSet) {
            qDebug() << "[VideoWindow] clearSegLoopAction ENABLED. Loop is set.";
        } else {
            qDebug() << "[VideoWindow] clearSegLoopAction DISABLED. No loop set.";
        }
    }
    // ... add logic for other actions here if needed ...
}

/**
 * @brief Sets the media source for the player.
 * @param mediaUrl The URL of the media file.
 */
void VideoWindow::setMedia(const QUrl &mediaUrl) {
    qDebug() << "[VideoWindow] Setting media:" << mediaUrl.toString();
    if (vw_player) {
        vw_player->stop(); // Stop current playback
        // No need for vw_player->setSource(QUrl()); before setting new source
        vw_player->setSource(mediaUrl);
        vw_videoWidget->setVisible(true); // Ensure video widget is visible
        vw_progressSlider->setValue(0); // Reset slider

        // Connect a single-shot connection to get metadata once media is loaded.
        // This lambda will disconnect itself after it's executed once.
        connect(vw_player, &QMediaPlayer::mediaStatusChanged, this, [this, mediaUrl](QMediaPlayer::MediaStatus status) {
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

        // Also, explicitly enable controls when a new source is set.
        updatePlayControls(QMediaPlayer::StoppedState); // Reset to stopped state buttons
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
    } else {
        qWarning() << "[VideoWindow] Cannot play: No valid media source set.";
    }
}

/**
 * @brief Pauses playback.
 */
void VideoWindow::pause() {
    qDebug() << "[VideoWindow] Attempting to pause video.";
    if (vw_player && vw_player->playbackState() == QMediaPlayer::PlayingState) {
        vw_player->pause();
        qDebug() << "[VideoWindow] Playback paused.";
    } else {
        qDebug() << "[VideoWindow] Pause ignored: Not in playing state.";
    }
}

/**
 * @brief Stops playback.
 */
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
    // You might want to update UI elements here based on status
    if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
        // Media is loaded or buffered, can start playing
        // (Play controls are updated via playbackStateChanged signal)
    } else if (status == QMediaPlayer::EndOfMedia) {
        if (vw_trackLoopStartMs != -1 && vw_trackLoopEndMs != -1 && vw_trackLoopAction->isChecked()) {
            // If specific loop is active and full loop toggle is on, loop
            vw_player->setPosition(vw_trackLoopStartMs);
            vw_player->play(); // Restart playing from loop start
            qDebug() << "[VideoWindow] EndOfMedia: Looping back to custom start.";
        } else if (vw_trackLoopAction->isChecked() && vw_player->loops() == QMediaPlayer::Infinite) {
            // Handle infinite loop set by trackLoopAction
            vw_player->play(); // Player should automatically loop if set, but ensure here
            qDebug() << "[VideoWindow] EndOfMedia: Looping for entire media.";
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

    // Now, let's make sure the track loop is disabled when a segment loop is active.
    // Assuming vw_trackLoopAction is a checkable QAction for the whole-track loop.
    if (vw_trackLoopAction && vw_trackLoopAction->isChecked()) {
        vw_trackLoopAction->setChecked(false);
        qDebug() << "[VideoWindow] Toggling off track loop as a segment loop is now active.";
    }
    updateControlStates();
    updateSegLoopLabels();
}

/**
 * @brief Sets the current player position as the loop end point.
 */
void VideoWindow::segLoopEnd() {
    qint64 currentPos = vw_player->position();
    qDebug() << "[VideoWindow] Setting segment loop end to:" << currentPos;
    vw_segLoopEndMs = currentPos;

    // If the start time is not set or is after the new end time, clear it.
    if (vw_segLoopStartMs != -1 && vw_segLoopStartMs > vw_segLoopEndMs) {
        vw_segLoopStartMs = -1;
        qDebug() << "[VideoWindow] Cleared loop start as it was after the new end time.";
    }

    // See comment in segLoopStart() regarding the track loop.
    if (vw_trackLoopAction && vw_trackLoopAction->isChecked()) {
        vw_trackLoopAction->setChecked(false);
        qDebug() << "[VideoWindow] Toggling off track loop as a segment loop is now active.";
    }
    updateControlStates();
    updateSegLoopLabels();
}

/**
 * @brief Clears any active loop points.
 */
void VideoWindow::clearSegLoop() {
    qDebug() << "[VideoWindow] clearSegLoop() called.";

    // Reset loop times to their default state
    vw_segLoopStartMs = -1;
    vw_segLoopEndMs = -1;
    qDebug() << "[VideoWindow] Segment loop times reset.";

    // Update the UI labels to reflect the cleared state
    updateControlStates();
    updateSegLoopLabels();

    // The keyPressEvent works because it directly calls this function.
    // The QAction connection should work if it's set up correctly in setupConnections().
    // We don't need to stop and restart the player here, as resetting the loop times
    // and relying on the positionChanged signal is more efficient and seamless.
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
//        updateTrackLoopLabels(); // Update labels to reflect -1 or actual loop points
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

    // --- Track Loop Logic ---
    // The player's built-in loop functionality should handle the full-track loop
    // if vw_trackLoopAction is checked. We only need to handle the segment loop here.
    // If you're manually looping the whole track, you'd add similar logic here
    // checking `pos >= duration()`.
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
        vw_progressSlider->setEnabled(dur > 0); // Enable slider only if media has duration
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

/**
 * @brief Updates the enabled state of play/pause/stop buttons based on playback state.
 * @param state The current playback state.
 */
void VideoWindow::updatePlayControls(QMediaPlayer::PlaybackState state) {
    bool hasValidSource = vw_player && vw_player->source().isValid();

    vw_playAction->setEnabled(hasValidSource && state != QMediaPlayer::PlayingState);
    vw_pauseAction->setEnabled(hasValidSource && state == QMediaPlayer::PlayingState);
    vw_stopAction->setEnabled(hasValidSource && state != QMediaPlayer::StoppedState);

    // Rewind/Forward also depend on being seekable and having a duration
    bool isSeekable = vw_player && vw_player->isSeekable() && vw_player->duration() > 0;
    vw_rewindAction->setEnabled(isSeekable);
    vw_forwardAction->setEnabled(isSeekable);

    // Loop actions are enabled if media is loaded
    bool isMediaLoaded = hasValidSource;
    vw_trackLoopAction->setEnabled(isMediaLoaded);
    vw_segLoopStartAction->setEnabled(isMediaLoaded);
    vw_segLoopEndAction->setEnabled(isMediaLoaded);
    vw_segLoopClearAction->setEnabled(isMediaLoaded && (vw_segLoopStartMs != -1 || vw_segLoopEndMs != -1 || vw_trackLoopAction->isChecked()));
}

// QObject::eventFilter is not used in this code but is kept in the header for potential future use.
// bool VideoWindow::eventFilter(QObject *obj, QEvent *event) {
//     return QMainWindow::eventFilter(obj, event);
// }
