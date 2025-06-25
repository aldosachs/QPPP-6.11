#include "mainwindow.h"
#include "videowindow.h"
#include "imagewindow.h"
#include "playlistwidget.h"
#include "utils.h"
#include "screenlayoutmanager.h"
#include <QVBoxLayout>
#include <QApplication>
#include <QLabel>
#include <QString>
#include <QMediaPlayer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSettings>
#include <QMediaMetaData>
#include <QHBoxLayout>
#include <QFileInfo>
#include <QFileDialog>
#include <QDebug>
#include <QTimer>
#include <QMessageBox>
#include <qmenubar.h>
#include <qstatusbar.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_player(new QMediaPlayer(this)), m_audioOutput(new QAudioOutput(this)),
            m_videoWindow(nullptr), m_imageWindow(nullptr), m_loopStartMs(-1),
            m_loopEndMs(-1), m_currentBaseName("") {

    setWindowTitle("QPlayerV009");
    auto& applayoutManager = ScreenLayoutManager::instance();

#if defined(DEVELOPMENT_TESTING)
    applayoutManager.overrideDualMonitor(true);
#else
    applayoutManager.detectScreens();
#endif

    if (applayoutManager.isSingleMonitor()) {
        setGeometry(5, 35, 1020, 520);
        qDebug() << "[MainWindow l.35] -> app single screen = (5, 35, 960, 520)";
    } else {
        setGeometry(1940, 35, 1020, 520);
        qDebug() << "[MainWindow l.39] -> app dual screen = (1940, 35, 960, 520)";
    }

    QIcon icon(resolveAssetPath("assets/icons/QP-icon.png"));
    setWindowIcon(icon);
    qDebug() << "[MainWindow] icon set - path:" << resolveAssetPath("assets/icons/QP-icon.png");

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QCoreApplication::setOrganizationName("AldoMusic");
    QCoreApplication::setApplicationName("QPlayerV008");

    QSettings settings;
    QString savedStyle = settings.value("theme/lastStyle").toString();

    if (!savedStyle.isEmpty() && QFile::exists(savedStyle)) {
        loadStyleSheetFromFile(savedStyle);
    } else {
        QString fallbackStyle = resolveAssetPath("assets/styles/Adaptic.qss");
        if (QFile::exists(fallbackStyle)) {
            loadStyleSheetFromFile(fallbackStyle);
        } else {
            qDebug() << "[Theme] No saved or fallback style found. Using default Qt styling.";
        }
    }

    createMenus();
    m_player->setAudioOutput(m_audioOutput);

    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    m_controlBar = new QToolBar(this);
    m_controlBar->setIconSize(QSize(30, 30));
    QActionGroup *audioGroup = new QActionGroup(this);
    m_audioFull = new QAction("Full", this);
    m_audioBkg = new QAction("Bkg", this);
    m_audioSplit = new QAction("Split", this);
    m_audio90pc = new QAction("90%", this);
    m_audioFull->setIcon(QIcon(resolveAssetPath("assets/icons/fulltrack.png")));
    m_audioBkg->setIcon(QIcon(resolveAssetPath("assets/icons/backingtrack.png")));
    m_audioSplit->setIcon(QIcon(resolveAssetPath("assets/icons/splittrack.png")));
    m_audio90pc->setIcon(QIcon(resolveAssetPath("assets/icons/90pctrack.png")));
    m_audioFull->setCheckable(true);
    m_audioBkg->setCheckable(true);
    m_audioSplit->setCheckable(true);
    m_audio90pc->setCheckable(true);
    m_audioFull->setChecked(true);
    audioGroup->addAction(m_audioFull);
    audioGroup->addAction(m_audioBkg);
    audioGroup->addAction(m_audioSplit);
    audioGroup->addAction(m_audio90pc);
    m_controlBar->addActions(audioGroup->actions());
    m_controlBar->addSeparator();

    QActionGroup *imageGroup = new QActionGroup(this);
    m_imageStandard = new QAction("Standard", this);
    m_imageStandard->setIcon(QIcon(resolveAssetPath("assets/icons/playlist.png")));
    m_imageLeadsheet = new QAction("Leadsheet", this);
    m_imageLeadsheet->setIcon(QIcon(resolveAssetPath("assets/icons/leadsheet.png")));
    m_imageChordsheet = new QAction("Chordsheet", this);
    m_imageChordsheet->setIcon(QIcon(resolveAssetPath("assets/icons/chordsheet.png")));
    m_imageGuidetones = new QAction("Guidetones", this);
    m_imageGuidetones->setIcon(QIcon(resolveAssetPath("assets/icons/piano.png")));
    m_imageScalepatterns = new QAction("Scalepatterns", this);
    m_imageScalepatterns->setIcon(QIcon(resolveAssetPath("assets/icons/livemusic.png")));
    m_imageStandard->setCheckable(true);
    m_imageLeadsheet->setCheckable(true);
    m_imageChordsheet->setCheckable(true);
    m_imageGuidetones->setCheckable(true);
    m_imageScalepatterns->setCheckable(true);
    m_imageStandard->setChecked(true);
    imageGroup->addAction(m_imageStandard);
    imageGroup->addAction(m_imageLeadsheet);
    imageGroup->addAction(m_imageChordsheet);
    imageGroup->addAction(m_imageGuidetones);
    imageGroup->addAction(m_imageScalepatterns);
    m_controlBar->addActions(imageGroup->actions());

    m_controlBar->addSeparator();

    QActionGroup *playlistGroup = new QActionGroup(this);
    m_openplaylistfolder = new QAction("Open play list...", this);
    m_openplaylistfolder->setIcon(QIcon(resolveAssetPath("assets/icons/openplaylist.png")));
    m_jazz = new QAction("Jazz guitar practice", this);
    m_jazz->setIcon(QIcon(resolveAssetPath("assets/icons/jazz.png")));
    m_beatles = new QAction("Beatles playlist", this);
    m_beatles->setIcon(QIcon(resolveAssetPath("assets/icons/beatles.png")));
    m_msb1 = new QAction("MSB 1", this);
    m_msb1->setIcon(QIcon(resolveAssetPath("assets/icons/msb1.png")));
    m_msb2 = new QAction("MSB 2", this);
    m_msb2->setIcon(QIcon(resolveAssetPath("assets/icons/msb2.png")));
    m_msb3 = new QAction("MSB 3", this);
    m_msb3->setIcon(QIcon(resolveAssetPath("assets/icons/msb3.png")));
    m_msb4 = new QAction("MSB 4", this);
    m_msb4->setIcon(QIcon(resolveAssetPath("assets/icons/msb4.png")));
    m_msb5 = new QAction("MSB 5", this);
    m_msb5->setIcon(QIcon(resolveAssetPath("assets/icons/msb5.png")));
    m_openplaylistfolder->setCheckable(true);
    m_jazz->setCheckable(true);
    m_beatles->setCheckable(true);
    m_msb1->setCheckable(true);
    m_msb2->setCheckable(true);
    m_msb3->setCheckable(true);
    m_msb4->setCheckable(true);
    m_msb5->setCheckable(true);
    playlistGroup->addAction(m_openplaylistfolder);
    playlistGroup->addAction(m_jazz);
    playlistGroup->addAction(m_beatles);
    playlistGroup->addAction(m_msb1);
    playlistGroup->addAction(m_msb2);
    playlistGroup->addAction(m_msb3);
    playlistGroup->addAction(m_msb4);
    playlistGroup->addAction(m_msb5);
    m_controlBar->addActions(playlistGroup->actions());

    m_controlBar->addSeparator();

    QActionGroup *settingsGroup = new QActionGroup(this);
    m_loadstems = new QAction("Load stems from folder", this);
    m_loadstems->setIcon(QIcon(resolveAssetPath("assets/icons/equalizer_64.png")));
    settingsGroup->addAction(m_loadstems);
    m_settings = new QAction("Settings", this);
    m_settings->setIcon(QIcon(resolveAssetPath("assets/icons/settings.png")));
    settingsGroup->addAction(m_settings);
    m_styles = new QAction("Select a theme", this);
    m_styles->setIcon(QIcon(resolveAssetPath("assets/icons/themes.png")));
    settingsGroup->addAction(m_styles);
    m_controlBar->addActions(settingsGroup->actions());
    m_controlBar->addSeparator();

    mainLayout->addWidget(m_controlBar);

    QHBoxLayout *contentLayout = new QHBoxLayout();

    QWidget *leftPanel = new QWidget(this);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);

    m_fileInfoList = new QListWidget(this);
    leftLayout->addWidget(m_fileInfoList, 1);

    QWidget *faderPanel = new QWidget(this);
    QHBoxLayout *faderLayout = new QHBoxLayout(faderPanel);

    QWidget *masterPanel = new QWidget(this);
    QVBoxLayout *masterLayout = new QVBoxLayout(masterPanel);
    masterPanel->setStyleSheet(
        "color: #226622; "
        "background-color: #f0f0f0; "
        "border: 2px solid #444; "
        "border-radius: 5px; "
        "padding: 5px;"
        );
    m_faderLabels[0] = new QLabel("Master", this);
    m_masterFader = new QSlider(Qt::Vertical, this);
    m_masterFader->setRange(0, 100);
    m_masterFader->setValue(70);
    masterLayout->addWidget(m_faderLabels[0]);
    masterLayout->addWidget(m_masterFader);

    faderLayout->addWidget(masterPanel, 1);

    QWidget *stemsPanel = new QWidget(this);
    QHBoxLayout *stemsLayout = new QHBoxLayout(stemsPanel);
    stemsPanel->setStyleSheet(
        "color: #222255;"
        "background-color: #d0d0d0; "
        "border: 1px solid #3399cc; "
        "border-radius: 4px; "
        "padding: 4px;"
        );
    for (int i = 0; i < 6; ++i) {
        QWidget *stemWrapper = new QWidget(this);
        QVBoxLayout *stemLayout = new QVBoxLayout(stemWrapper);
        m_faderLabels[i + 1] = new QLabel("-" + QString::number(i + 1) + "-", this);
        m_stemFaders[i] = new QSlider(Qt::Vertical, this);
        m_stemFaders[i]->setRange(0, 100);
        m_stemFaders[i]->setValue(70);
        m_stemFaders[i]->setEnabled(false);
        stemLayout->addWidget(m_faderLabels[i + 1]);
        stemLayout->addWidget(m_stemFaders[i]);
        stemsLayout->addWidget(stemWrapper);
    }
    faderLayout->addWidget(stemsPanel, 4);
    leftLayout->addWidget(faderPanel, 2);
    contentLayout->addWidget(leftPanel, 3);

    m_playlistWidget = new PlaylistWidget(this);
    m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/QP-playlist.txt"));
    contentLayout->addWidget(m_playlistWidget, 7);
    mainLayout->addLayout(contentLayout);

    m_playbar = new QToolBar(this);
    m_playbar->setIconSize(QSize(16, 16));
    m_rewindButton = new QAction(QIcon(resolveAssetPath("assets/icons/rewind.png")), "Rewind 5s", this);
    m_forwardButton = new QAction(QIcon(resolveAssetPath("assets/icons/forward.png")), "Forward 5s", this);
    m_playButton = new QAction(QIcon(resolveAssetPath("assets/icons/play.png")), "Play Audio", this);
    m_pauseButton = new QAction(QIcon(resolveAssetPath("assets/icons/pause.png")), "Pause Audio", this);
    m_stopButton = new QAction(QIcon(resolveAssetPath("assets/icons/stop.png")), "Stop Audio", this);
    m_loopButton = new QAction(QIcon(resolveAssetPath("assets/icons/loop_off.png")), "Loop Audio", this);
    m_loopStartButton = new QAction(QIcon(resolveAssetPath("assets/icons/loop_start.png")), "Set Loop Start", this);
    m_loopEndButton = new QAction(QIcon(resolveAssetPath("assets/icons/loop_end.png")), "Set Loop End", this);
    m_loopClearButton = new QAction(QIcon(resolveAssetPath("assets/icons/loop_clear.png")), "Clear Loop", this);
    m_loopButton->setCheckable(true);
    m_playbar->addAction(m_rewindButton);
    m_playbar->addAction(m_forwardButton);
    m_playbar->addAction(m_playButton);
    m_playbar->addAction(m_pauseButton);
    m_playbar->addAction(m_stopButton);
    m_playbar->addAction(m_loopButton);
    m_playbar->addSeparator();

    m_playbar->addAction(m_loopStartButton);
    m_playbar->addAction(m_loopEndButton);
    m_playbar->addAction(m_loopClearButton);
    m_playbar->addSeparator();

    m_loopStartLabel = new QLabel("00:00", this);
    m_loopEndLabel = new QLabel("00:00", this);
    m_loopStartLabel->setStyleSheet("color: grey; font-size: 10px;");
    m_loopEndLabel->setStyleSheet("color: grey; font-size: 10px;");
    QVBoxLayout *m_labelLayout = new QVBoxLayout;
    m_labelLayout->addWidget(m_loopStartLabel);
    m_labelLayout->addWidget(m_loopEndLabel);
    m_labelLayout->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    QWidget *m_labelWidget = new QWidget;
    m_labelWidget->setLayout(m_labelLayout);
    m_playbar->addWidget(m_labelWidget);
    m_playbar->addSeparator();

    m_elapsedLabel = new QLabel("0:00", this);
    m_progressSlider = new QSlider(Qt::Horizontal, this);
    m_progressSlider->setRange(0, 1000);
    m_progressSlider->setFixedWidth(200);
    m_progressSlider->setEnabled(false);
    m_durationLabel = new QLabel("0:00", this);

    m_progressSlider->setStyleSheet("QSlider::handle { background: #666; }");
    m_progressSlider->setStyleSheet(
        "QSlider::groove:horizontal {"
        "    background: #333;"
        "    height: 4px;"
        "    border-radius: 2px;"
        "}"
        "QSlider::handle:horizontal {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #66f, stop:1 #44d);"
        "    border: 1px solid #222;"
        "    width: 12px;"
        "    height: 12px;"
        "    border-radius: 6px;"
        "    margin: -4px 0;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #88f, stop:1 #66d);"
        "}"
        );
    m_elapsedLabel->setStyleSheet("color: #ccc;");
    m_durationLabel->setStyleSheet("color: #ccc;");

    m_elapsedLabel->setFixedWidth(40);
    m_durationLabel->setFixedWidth(40);
    m_progressSlider->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto *progressWidget = new QWidget(this);
    auto *progressLayout = new QHBoxLayout(progressWidget);
    progressLayout->setContentsMargins(0, 0, 0, 0);
    progressLayout->setSpacing(4);
    progressLayout->addWidget(m_elapsedLabel);
    progressLayout->addWidget(m_progressSlider);
    progressLayout->addWidget(m_durationLabel);
    progressLayout->addStretch(1);
    m_playbar->addWidget(progressWidget);
    mainLayout->addWidget(m_playbar);

    m_statusBar = new QStatusBar(this);
    setStatusBar(m_statusBar);

    connect(m_openplaylistfolder, &QAction::triggered, this, &MainWindow::openPlaylist);
    connect(m_jazz, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/JGP1-jazz-guitar-practice.txt"));
    });
    connect(m_beatles, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/Beatles-playlist.txt"));
    });
    connect(m_msb1, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/MSB1-playlist.txt"));
    });
    connect(m_msb2, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/MSB2-playlist.txt"));
    });
    connect(m_msb3, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/MSB3-playlist.txt"));
    });
    connect(m_msb4, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/MSB4-playlist.txt"));
    });
    connect(m_msb5, &QAction::triggered, this, [=]() {
        m_playlistWidget->loadPlaylist(resolveAssetPath("assets/playlists/MSB5-playlist.txt"));
    });
    connect(m_playButton, &QAction::triggered, this, &MainWindow::playMedia);
    connect(m_pauseButton, &QAction::triggered, this, &MainWindow::pauseMedia);
    connect(m_stopButton, &QAction::triggered, this, &MainWindow::stopMedia);
    connect(m_loopButton, &QAction::toggled, this, [this](bool checked) {
        m_player->setLoops(checked ? -1 : 1);
        if (m_currentMode == AudioMode::Stems) {
            for (auto *player : m_stemPlayers) player->setLoops(checked ? -1 : 1);
        }
        if (checked) {
            m_loopStartMs = -1;
            m_loopEndMs = -1;
            qDebug() << "[MainWindow] Full looping enabled";
        } else {
            qDebug() << "[MainWindow] Full looping disabled";
        }
    });
    connect(m_loopButton, &QAction::toggled, this, &MainWindow::updateLoopIcon);
    connect(m_loopStartButton, &QAction::triggered, this, &MainWindow::setLoopStart);
    connect(m_loopEndButton, &QAction::triggered, this, &MainWindow::setLoopEnd);
    connect(m_loopClearButton, &QAction::triggered, this, &MainWindow::clearLoop);
    connect(m_rewindButton, &QAction::triggered, this, &MainWindow::rewind);
    connect(m_forwardButton, &QAction::triggered, this, &MainWindow::fastForward);

    connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
        if (!m_isSeeking && m_player->duration() > 0 && m_currentMode != AudioMode::Stems) {
            m_progressSlider->setValue((pos * 1000) / m_player->duration());
            m_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));
        }
    });
    connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
        if (m_currentMode != AudioMode::Stems) {
            m_durationLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(dur)).toString("m:ss"));
            m_progressSlider->setEnabled(dur > 0);
        }
    });
    connect(m_player, &QMediaPlayer::positionChanged, this, &MainWindow::checkLoopPosition);

    connect(m_playlistWidget, &PlaylistWidget::mediaLoaded, this, &MainWindow::loadMediaWithoutPlaying);
    connect(m_playlistWidget, &PlaylistWidget::mediaSelected, this, &MainWindow::loadMedia);
    connect(m_masterFader, &QSlider::valueChanged, this, [this](int value) {
        m_audioOutput->setVolume(value / 100.0);
        if (m_currentMode == AudioMode::Stems) {
            for (auto *output : m_stemAudioOutputs) output->setVolume(value / 100.0);
        }
        qDebug() << "[MainWindow] Master volume set to:" << value;
    });

    connect(this, &MainWindow::updatePresetLoopsSignal, m_playlistWidget, &PlaylistWidget::updatePresetLoops);
    connect(this, &MainWindow::clearPresetLoopsSignal, m_playlistWidget, [this]() {
        m_playlistWidget->m_selectionList->clear();
    });
    connect(m_playlistWidget, &PlaylistWidget::loopSelected, this, &MainWindow::applyLoopSelection);

    connect(m_progressSlider, &QSlider::sliderPressed, this, [this]() {
        m_isSeeking = true;
    });

    connect(m_progressSlider, &QSlider::sliderReleased, this, [this]() {
        qint64 duration = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0]->duration() : m_player->duration();
        if (duration > 0) {
            qint64 newPos = (m_progressSlider->value() * duration) / 1000;
            m_player->setPosition(newPos);
            if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
                for (auto *player : m_stemPlayers) player->setPosition(newPos);
            }
        }
        m_isSeeking = false;
    });

    connect(m_progressSlider, &QSlider::sliderMoved, this, [this](int value) {
        qint64 duration = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0]->duration() : m_player->duration();
        qint64 pos = (value * duration) / 1000;
        m_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));
    });

    connect(m_playlistWidget, &PlaylistWidget::loopSelected, this, &MainWindow::applyLoopSelection);
    connect(this, &MainWindow::stemPlayersChanged, this, [this]() {
        if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
            disconnect(m_player, &QMediaPlayer::positionChanged, this, nullptr);
            disconnect(m_player, &QMediaPlayer::durationChanged, this, nullptr);
            connect(m_stemPlayers[0], &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
                if (!m_isSeeking && m_stemPlayers[0]->duration() > 0) {
                    m_progressSlider->setValue((pos * 1000) / m_stemPlayers[0]->duration());
                    m_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));
                }
            });
            connect(m_stemPlayers[0], &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
                if (dur > 0) {
                    m_progressSlider->setRange(0, 1000);
                    m_durationLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(dur)).toString("m:ss"));
                    m_progressSlider->setEnabled(true);
                }
            });
            for (auto *player : m_stemPlayers) {
                connect(player, &QMediaPlayer::positionChanged, this, &MainWindow::checkLoopPosition);
            }
        } else {
            disconnect(m_stemPlayers[0], &QMediaPlayer::positionChanged, this, nullptr);
            disconnect(m_stemPlayers[0], &QMediaPlayer::durationChanged, this, nullptr);
            connect(m_player, &QMediaPlayer::positionChanged, this, [this](qint64 pos) {
                if (!m_isSeeking && m_player->duration() > 0) {
                    m_progressSlider->setValue((pos * 1000) / m_player->duration());
                    m_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));
                }
            });
            connect(m_player, &QMediaPlayer::durationChanged, this, [this](qint64 dur) {
                m_durationLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(dur)).toString("m:ss"));
                m_progressSlider->setEnabled(dur > 0);
            });
        }
    });

    connect(audioGroup, &QActionGroup::triggered, this, &MainWindow::selectAudioMode);
    connect(imageGroup, &QActionGroup::triggered, this, &MainWindow::selectImageType);
    connect(m_player, &QMediaPlayer::errorOccurred, this, [](QMediaPlayer::Error error, const QString &errorString) {
        qWarning() << "[MainWindow] Media error:" << error << errorString;
    });
    connect(m_styles, &QAction::triggered, this, [this]() {
        QString fileName = QFileDialog::getOpenFileName(
            this,
            "Select a QSS theme",
            resolveAssetPath("assets/styles/"),
            "Style Sheets (*.qss)"
            );
        if (!fileName.isEmpty()) {
            loadStyleSheetFromFile(fileName);
        }
    });
    connect(m_loadstems, &QAction::triggered, this, &MainWindow::loadStems);
    m_statusBar->showMessage("Ready");

    setFocusPolicy(Qt::StrongFocus);
}

MainWindow::~MainWindow() {
    if (m_videoWindow) delete m_videoWindow;
    if (m_imageWindow) delete m_imageWindow;
    delete m_player;
    delete m_audioOutput;
    qDeleteAll(m_stemPlayers);
    qDeleteAll(m_stemAudioOutputs);
    delete m_controlBar;
    delete m_playbar;
    delete m_statusBar;
    for (int i = 0; i < 7; ++i) delete m_faderLabels[i];
    for (int i = 0; i < 6; ++i) delete m_stemFaders[i];
    delete m_playlistWidget;
}

void MainWindow::loadStyleSheetFromFile(const QString &filePath) {
    QFile file(filePath);
    qDebug() << "[MW l.466] loadstylesheet called with: " << filePath;
    if (!QApplication::instance()) return;
    qApp->setStyleSheet(QString());
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(file.readAll());
        qApp->setStyleSheet(styleSheet);

        QSettings settings;
        settings.setValue("theme/lastStyle", filePath);

        qDebug() << "[Theme] Loaded:" << filePath;
    } else {
        qDebug() << "[Theme] Failed to load:" << filePath;
    }
}

void MainWindow::playMedia() {
    qDebug() << "[MainWindow] Playing media";
    if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
        for (auto *player : m_stemPlayers) player->play();
    } else {
        if (m_player->error() == QMediaPlayer::NoError && m_player->mediaStatus() == QMediaPlayer::LoadedMedia) {
            if (m_player->playbackState() != QMediaPlayer::PlayingState) {
                m_player->play();
                m_statusBar->showMessage("Playing: " + m_currentBaseName);
            } else {
                qDebug() << "[MainWindow] Already playing";
            }
        } else {
            qWarning() << "[MainWindow] Cannot play due to error or invalid state:" << m_player->errorString();
            m_statusBar->showMessage("Error: Cannot play media - " + m_player->errorString());
        }
    }
}

void MainWindow::pauseMedia() {
    qDebug() << "[MainWindow] Pausing media";
    if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
        for (auto *player : m_stemPlayers) player->pause();
    } else {
        if (m_player->playbackState() == QMediaPlayer::PlayingState) {
            m_player->pause();
            m_statusBar->showMessage("Paused: " + m_currentBaseName);
        } else {
            qDebug() << "[MainWindow] Pause ignored: Not in playing state";
        }
    }
}

void MainWindow::stopMedia() {
    qDebug() << "[MainWindow] Stopping media";
    if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
        for (auto *player : m_stemPlayers) player->stop();
    } else {
        if (m_player->playbackState() != QMediaPlayer::StoppedState) {
            m_player->stop();
            m_statusBar->showMessage("Stopped: " + m_currentBaseName);
        } else {
            qDebug() << "[MainWindow] Stop ignored: Already stopped";
        }
    }
}

void MainWindow::setLoopStart() {
    if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
        m_loopStartMs = m_stemPlayers[0]->position();
    } else {
        m_loopStartMs = m_player->position();
    }
    m_loopButton->setChecked(false);
    qDebug() << "[MainWindow] Loop start set to:" << m_loopStartMs << "ms";
    updatemLoopLabels();
}

void MainWindow::setLoopEnd() {
    qint64 end = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0]->position() : m_player->position();
    if (end > m_loopStartMs && m_loopStartMs != -1) {
        m_loopEndMs = end;
        m_loopButton->setChecked(false);
        qDebug() << "[MainWindow] Loop end set to:" << m_loopEndMs << "ms";
    } else {
        qDebug() << "[MainWindow] Invalid loop end, ignored";
    }
    updatemLoopLabels();
}

void MainWindow::updatemLoopLabels() {
    if (m_loopStartLabel && m_loopEndLabel) {
        if (m_loopStartMs != -1) {
            m_loopStartLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(m_loopStartMs)).toString("m:ss"));
            m_loopStartLabel->setStyleSheet("color: black; font-size: 10px;"); // Black when set
        } else {
            m_loopStartLabel->setText("00:00");
            m_loopStartLabel->setStyleSheet("color: grey; font-size: 10px;"); // Grey when unset
        }
        if (m_loopEndMs != -1) {
            m_loopEndLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(m_loopEndMs)).toString("m:ss"));
            m_loopEndLabel->setStyleSheet("color: black; font-size: 10px;"); // Black when set
        } else {
            m_loopEndLabel->setText("00:00");
            m_loopEndLabel->setStyleSheet("color: grey; font-size: 10px;"); // Grey when unset
        }
    }
}

void MainWindow::clearLoop() {
    m_loopStartMs = -1;
    m_loopEndMs = -1;
    qDebug() << "[MainWindow] Loop cleared";
    updatemLoopLabels();
}

void MainWindow::rewind() {
    qint64 pos = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0]->position() - 5000 : m_player->position() - 5000;
    if (m_currentMode == AudioMode::Stems) {
        for (auto *player : m_stemPlayers) player->setPosition(pos < 0 ? 0 : pos);
    } else {
        m_player->setPosition(pos < 0 ? 0 : pos);
    }
    qDebug() << "[MainWindow] Rewind to:" << ((m_currentMode == AudioMode::Stems) ? m_stemPlayers[0]->position() : m_player->position()) << "ms";
}

void MainWindow::fastForward() {
    qint64 pos = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0]->position() + 5000 : m_player->position() + 5000;
    qint64 duration = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0]->duration() : m_player->duration();
    if (m_currentMode == AudioMode::Stems) {
        for (auto *player : m_stemPlayers) player->setPosition(pos > duration ? duration : pos);
    } else {
        m_player->setPosition(pos > duration ? duration : pos);
    }
    qDebug() << "[MainWindow] Fast-forward to:" << ((m_currentMode == AudioMode::Stems) ? m_stemPlayers[0]->position() : m_player->position()) << "ms";
}

void MainWindow::updateLoopIcon(bool checked) {
    m_loopButton->setIcon(QIcon(resolveAssetPath(checked ? "assets/icons/loop_on.png" : "assets/icons/loop_off.png")));
}

void MainWindow::selectAudioMode() {
    if (m_audioFull->isChecked()) {
        m_currentMode = AudioMode::Full;
        updateStemFaders(false);
        qDebug() << "[MainWindow] Audio mode: Full track";
    } else if (m_audioBkg->isChecked()) {
        m_currentMode = AudioMode::Backing;
        updateStemFaders(false);
        qDebug() << "[MainWindow] Audio mode: Backing track";
    } else if (m_audioSplit->isChecked()) {
        m_currentMode = AudioMode::Split;
        updateStemFaders(false);
        qDebug() << "[MainWindow] Audio mode: Split stereo";
    } else if (m_audio90pc->isChecked()) {
        m_currentMode = AudioMode::NinetyPercent;
        updateStemFaders(false);
        qDebug() << "[MainWindow] Audio mode: 90% speed";
    } else {
        m_currentMode = AudioMode::Stems;
        updateStemFaders(true);
        qDebug() << "[MainWindow] Audio mode: Stems";
    }
    if (m_currentMode != AudioMode::Stems) {
        loadMedia(m_currentAudioPath, m_currentVideoPath, m_currentImagePath, m_currentAssetPaths);
    }
}

void MainWindow::selectImageType() {
    QString imagePath = m_currentImagePath;
    qDebug() << "[MainWindow] Initial imagePath:" << imagePath;

    if (m_imageLeadsheet->isChecked() && !m_currentAssetPaths.isEmpty()) {
        for (const QString &assetPath : m_currentAssetPaths) {
            if (assetPath.contains("_leadsheet")) {
                imagePath = assetPath;
                break;
            }
        }
    } else if (m_imageChordsheet->isChecked() && !m_currentAssetPaths.isEmpty()) {
        for (const QString &assetPath : m_currentAssetPaths) {
            if (assetPath.contains("_chordsheet")) {
                imagePath = assetPath;
                break;
            }
        }
    } else if (m_imageGuidetones->isChecked() && !m_currentAssetPaths.isEmpty()) {
        for (const QString &assetPath : m_currentAssetPaths) {
            if (assetPath.contains("_guidetones")) {
                imagePath = assetPath;
                break;
            }
        }
    } else if (m_imageScalepatterns->isChecked() && !m_currentAssetPaths.isEmpty()) {
        for (const QString &assetPath : m_currentAssetPaths) {
            if (assetPath.contains("_scalepatterns")) {
                imagePath = assetPath;
                break;
            }
        }
    }

    if (!imagePath.isEmpty() && QFile::exists(resolveAssetPath(imagePath))) {
        if (m_imageWindow) {
            m_imageWindow->close();
            delete m_imageWindow;
            m_imageWindow = nullptr;
        }
        openImageWindow(resolveAssetPath(imagePath));
    } else {
        qDebug() << "[MainWindow] No valid image found for:" << imagePath;
        m_statusBar->showMessage("Error: Image not found");
        if (m_imageWindow) {
            m_imageWindow->close();
            delete m_imageWindow;
            m_imageWindow = nullptr;
        }
    }
}

void MainWindow::openPlaylist() {
    QString filePath = QFileDialog::getOpenFileName(this, "Open Playlist",
                        resolveAssetPath("assets/playlists"), "Playlist Files (*.txt)");
    if (!filePath.isEmpty()) {
        m_playlistWidget->loadPlaylist(filePath);
        qDebug() << "[MainWindow] Opened playlist:" << filePath;
    }
}

void MainWindow::createMenus() {
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    QAction *openAction = fileMenu->addAction(QIcon(resolveAssetPath("assets/icons/playlist.png")),
                                              tr("&Open Playlist"), this, &MainWindow::openPlaylist);
    QAction *loadstemsAction = fileMenu->addAction(QIcon(resolveAssetPath("assets/icons/equalizer_16.png")),
                                                   tr("&Load Stems"), this, &MainWindow::loadStems);
    QAction *exitAction = fileMenu->addAction(QIcon(resolveAssetPath("assets/icons/exit.png")),
                                              tr("E&xit"), this, &MainWindow::close);

    QMenu *settingsMenu = menuBar()->addMenu(tr("&Settings"));
    QAction *prefsAction = settingsMenu->addAction(QIcon(resolveAssetPath("assets/icons/settings.png")),
                                                   tr("&Preferences"), this, []() {
                                                       qDebug() << "[MainWindow] Preferences clicked";
                                                   });

    themesAction = settingsMenu->addAction(
        QIcon(resolveAssetPath("assets/icons/themes.png")),
        tr("&Themes"),
        this,
        [this]() {
            QString fileName = QFileDialog::getOpenFileName(
                this,
                "Select a QSS theme",
                resolveAssetPath("assets/styles/"),
                "Style Sheets (*.qss)"
                );
            if (!fileName.isEmpty()) {
                loadStyleSheetFromFile(fileName);
            }
        }
        );

    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));
    QAction *helpAction = helpMenu->addAction(QIcon(resolveAssetPath("assets/icons/help.png")), tr("Help"), this, []() {
        qDebug() << "[MainWindow] Help clicked";
    });
    QAction *aboutAction = helpMenu->addAction(QIcon(resolveAssetPath("assets/icons/about.png")), tr("About"), this, [this]() {
        QMessageBox::about(this, "About QPlayer", "QPlayer\nVersion 0.0.9\nA multimedia player for musicians.");
    });
}

void MainWindow::openVideoWindow(const QString &videoPath) {
    if (m_videoWindow) {
        m_videoWindow->close();
        delete m_videoWindow;
    }

    m_videoWindow = new VideoWindow(this);
    m_videoWindow->setWindowTitle("Video: " + QFileInfo(videoPath).fileName());
    m_videoWindow->setMedia(QUrl::fromLocalFile(videoPath));
    m_videoWindow->show();
}

void MainWindow::openImageWindow(const QString &imagePath) {
    if (m_imageWindow) {
        m_imageWindow->close();
        delete m_imageWindow;
        m_imageWindow = nullptr;
    }
    m_imageWindow = new ImageWindow(imagePath);
    m_imageWindow->setWindowTitle("Image: " + QFileInfo(imagePath).fileName());

    QImage img(resolveAssetPath(imagePath));
    if (img.width() > img.height()) {
        m_imageWindow->setGeometry(300, 600, 800, 600);
    } else {
        m_imageWindow->setGeometry(1100, 100, 720, 1000);
    }
    if (!m_imageWindow->loadImage()) {
        qWarning() << "[MainWindow] Failed to load image in ImageWindow:" << imagePath;
        delete m_imageWindow;
        m_imageWindow = nullptr;
        return;
    }
    m_imageWindow->setAttribute(Qt::WA_DeleteOnClose);
    connect(m_imageWindow, &QObject::destroyed, this, &MainWindow::resetImageWindow);
    m_imageWindow->show();
}

void MainWindow::resetVideoWindow() {
    m_videoWindow = nullptr;
    qDebug() << "[MainWindow] Video window reset";
}

void MainWindow::resetImageWindow() {
    m_imageWindow = nullptr;
    qDebug() << "[MainWindow] Image window reset";
}

void MainWindow::updateFileInfo(const QString &filePath, const QString &audioPath, const QStringList &assetPaths) {
    m_fileInfoList->clear();
    QFileInfo fileInfo(resolveAssetPath(filePath));
    if (!audioPath.isEmpty()) {
        m_fileInfoList->addItem("🎶 Audio: " + QFileInfo(audioPath).fileName());
    }
    if (!assetPaths.isEmpty()) {
        for (const QString &assetPath : assetPaths) {
            m_fileInfoList->addItem("🖼️Image: " + QFileInfo(assetPath).fileName());
        }
    }
    if (fileInfo.suffix().toLower() == "mp3" || fileInfo.suffix().toLower() == "mp4") {
        QMediaPlayer tempPlayer;
        tempPlayer.setSource(QUrl::fromLocalFile(resolveAssetPath(filePath)));
        connect(&tempPlayer, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
            int seconds = duration / 1000;
            m_fileInfoList->addItem(QString("Duration: %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
        });
    }
}

void MainWindow::resetMediaState() {
    qDebug() << "[MainWindow] Resetting media state";
    // Reset loop settings
    m_loopStartMs = -1;
    m_loopEndMs = -1;
    m_loopStartLabel->setText("00:00");
    m_loopEndLabel->setText("00:00");
    m_loopButton->setChecked(false);

    // Disconnect only stem-related signals to avoid breaking m_player
    for (auto *player : m_stemPlayers) {
        disconnect(player, &QMediaPlayer::positionChanged, this, nullptr);
        disconnect(player, &QMediaPlayer::durationChanged, this, nullptr);
    }

    // Cleanup image and video windows
    if (m_imageWindow) {
        m_imageWindow->close();
        delete m_imageWindow;
        m_imageWindow = nullptr;
        qDebug() << "[MainWindow] Image window closed";
    }
    if (m_videoWindow) {
        m_videoWindow->close();
        delete m_videoWindow;
        m_videoWindow = nullptr;
        qDebug() << "[MainWindow] Video window closed";
    }

    // Reset stems faders
    updateStemFaders(false);
    for (int i = 0; i < 6; ++i) {
        m_stemFaders[i]->setValue(70); // Reset to default value
        m_faderLabels[i + 1]->setText("Track " + QString::number(i + 1));
    }

    // Reinitialize main player and audio output
    m_player->stop();
    m_player->setSource(QUrl());
    m_audioOutput->setVolume(0.7); // Reset to default volume
    m_progressSlider->setValue(0);
    m_elapsedLabel->setText("0:00");
    m_durationLabel->setText("0:00");
    m_progressSlider->setEnabled(false);

    // Ensure mode is set appropriately (reset to default if needed)
    if (m_currentMode == AudioMode::Stems) {
        m_currentMode = AudioMode::Full; // Default back to full audio mode
        m_audioFull->setChecked(true);
    }
}



void MainWindow::loadLoopData(const QString &mediaPath) {
    QFileInfo fileInfo(mediaPath);
    QString baseName = fileInfo.completeBaseName();
    QString folderPath = fileInfo.absolutePath();
    QString relativePath = folderPath.mid(folderPath.indexOf("assets/playlists/pieces/"));
    QString loopFilePath = resolveAssetPath(relativePath + "/" + baseName + ".loops.json");
    qDebug() << "[MainWindow] Loading loop data from:" << loopFilePath;

    if (QFile::exists(loopFilePath)) {
        QFile loopFile(loopFilePath);
        if (loopFile.open(QIODevice::ReadOnly)) {
            QByteArray data = loopFile.readAll();
            loopFile.close();

            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (!doc.isNull() && doc.isObject()) {
                QJsonObject jsonObj = doc.object();
                QString loadedPieceName = jsonObj["piece_name"].toString();
                if (loadedPieceName == baseName) {
                    QJsonArray loops = jsonObj["loops"].toArray();
                    for (const QJsonValue &loopValue : loops) {
                        QJsonObject loopObj = loopValue.toObject();
                        QString loopId = loopObj["loop_id"].toString();
                        QString description = loopObj["loop_description"].toString();
                        qint64 startTime = loopObj["loop_start_time"].toInt();
                        qint64 endTime = loopObj["loop_end_time"].toInt();
                        qDebug() << "[MainWindow] Loaded loop:" << loopId << description << startTime << endTime;
                        // No immediate application—let PlaylistWidget handle it
                    }
                }
            }
        }
    }
}

void MainWindow::applyLoopSelection(const qint64 startTime, const qint64 endTime) {
    qDebug() << "[MainWindow] applyLoopSelection triggered:" << startTime << "-" << endTime;
    if (m_player->error() != QMediaPlayer::NoError) {
        qWarning() << "[MainWindow] Player error:" << m_player->errorString();
        m_statusBar->showMessage("Error: Player not ready - " + m_player->errorString());
        return;
    }
    m_loopStartMs = startTime;
//    m_loopStartLabel->setStyleSheet("color: black; font-size: 10px;");
    m_loopEndMs = endTime;
//    m_loopEndLabel->setStyleSheet("color: black; font-size: 10px;");
    m_loopStartLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(startTime)).toString("m:ss"));
    m_loopEndLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(endTime)).toString("m:ss"));

    QFileInfo audioInfo(m_currentAudioPath);
    QFileInfo videoInfo(m_currentVideoPath);
    bool isVideo = !m_currentVideoPath.isEmpty() && videoInfo.suffix().toLower() == "mp4";
    bool isAudio = !m_currentAudioPath.isEmpty() && audioInfo.suffix().toLower() == "mp3";

    if (isAudio || m_currentMode == AudioMode::Stems) {
        QMediaPlayer* primaryPlayer = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0] : m_player;
        disconnect(primaryPlayer, &QMediaPlayer::positionChanged, this, nullptr);
        connect(primaryPlayer, &QMediaPlayer::positionChanged, this, [this, primaryPlayer](qint64 pos) {
            if (!m_isSeeking && primaryPlayer->duration() > 0) {
                int value = (pos * 1000) / primaryPlayer->duration();
                m_progressSlider->setValue(value);
                m_elapsedLabel->setText(QTime(0, 0).addMSecs(static_cast<int>(pos)).toString("m:ss"));
            }
            checkLoopPosition(pos); // Handle loop within the same slot
        });
        if (primaryPlayer->playbackState() == QMediaPlayer::PlayingState || primaryPlayer->playbackState() == QMediaPlayer::PausedState) {
            primaryPlayer->setPosition(startTime);
            primaryPlayer->play();
        }
        qDebug() << "[MainWindow] Applied loop to audio/stem player:" << startTime << "-" << endTime;
    } else if (isVideo && m_videoWindow) {
        m_videoWindow->setLoop(startTime, endTime);
        qDebug() << "[MainWindow] Delegated loop to video player:" << startTime << "-" << endTime;
    } else {
        qDebug() << "[MainWindow] No matching media or player not ready, playbackState:" << m_player->playbackState();
    }
}

void MainWindow::checkLoopPosition(qint64 position) {
    if (m_loopStartMs != -1 && m_loopEndMs != -1 && position >= m_loopEndMs) {
        QMediaPlayer* primaryPlayer = (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) ? m_stemPlayers[0] : m_player;
        if (primaryPlayer) {
            primaryPlayer->setPosition(m_loopStartMs);
            qDebug() << "[MainWindow] Looping" << (m_currentMode == AudioMode::Stems ? "stem" : "audio") << "back to:" << m_loopStartMs;
            if (m_currentMode == AudioMode::Stems) {
                for (auto* player : m_stemPlayers) {
                    if (player != primaryPlayer) player->setPosition(m_loopStartMs);
                }
            }
        }
    }
}

void MainWindow::loadMedia(const QString &audioPath, const QString &videoPath, const QString &imagePath, const QStringList &assetPaths) {
    static QTimer debounceTimer;
    if (debounceTimer.isActive()) {
        qDebug() << "[MainWindow] Debouncing loadMedia call";
        return;
    }
    debounceTimer.setSingleShot(true);
    debounceTimer.start(300); // 300ms debounce
    QTimer::singleShot(310, this, [this, audioPath, videoPath, imagePath, assetPaths]() {
        m_currentBaseName = QFileInfo(audioPath.isEmpty() ? videoPath : audioPath).baseName().split("_")[0];
        qDebug() << "[MainWindow] Loading media - audio:" << audioPath << "video:" << videoPath << "imagePath:" << imagePath << "assets:" << assetPaths;

        QString resolvedAudioPath = resolveAssetPath(audioPath);
        QString resolvedVideoPath = resolveAssetPath(videoPath);

        // Check for preset loops before setting up media
        m_hasPresetLoops = false;
        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in audio:" << audioPath;
            }
        }
        if (!videoPath.isEmpty() && !m_hasPresetLoops) {
            loadLoopData(videoPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in video:" << videoPath;
            }
        }

        // Update file info list
        m_fileInfoList->clear();
        QFileInfo fileInfo(resolveAssetPath(audioPath.isEmpty() ? videoPath : audioPath));
        if (!audioPath.isEmpty()) {
            m_fileInfoList->addItem("🎶 Audio: " + QFileInfo(audioPath).fileName());
        }
        if (m_hasPresetLoops) {
            m_fileInfoList->addItem("ℹ️ Preset loops available - Check Preset Loops tab!");
            qDebug() << "[MainWindow] Added preset loops message to fileInfoList";
        }
        if (!assetPaths.isEmpty()) {
            for (const QString &assetPath : assetPaths) {
                m_fileInfoList->addItem("🖼️ Image: " + QFileInfo(assetPath).fileName());
            }
        }
        if (fileInfo.suffix().toLower() == "mp3" || fileInfo.suffix().toLower() == "mp4") {
            QMediaPlayer tempPlayer;
            QString mediaPath = audioPath.isEmpty() ? videoPath : audioPath;
            tempPlayer.setSource(QUrl::fromLocalFile(resolveAssetPath(mediaPath)));
            connect(&tempPlayer, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
                int seconds = duration / 1000;
                m_fileInfoList->addItem(QString("Duration: %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
                qDebug() << "[MainWindow] Added duration to fileInfoList:" << seconds;
            }, Qt::QueuedConnection);
        }

        // Stop and clear existing players/windows after setting up new media
        m_player->stop();
        m_player->setSource(QUrl());
        qDeleteAll(m_stemPlayers);
        qDeleteAll(m_stemAudioOutputs);
        m_stemPlayers.clear();
        m_stemAudioOutputs.clear();
        updateStemFaders(false);

        if (m_videoWindow && !videoPath.isEmpty() && videoPath == m_currentVideoPath) {
            qDebug() << "[MainWindow] Same video path, skipping reset:" << videoPath;
        } else {
            if (m_videoWindow) {
                m_videoWindow->close();
                delete m_videoWindow;
                m_videoWindow = nullptr;
            }
            if (m_imageWindow) {
                m_imageWindow->close();
                delete m_imageWindow;
                m_imageWindow = nullptr;
            }
        }

        if (m_currentMode != AudioMode::Stems) {
            if (!audioPath.isEmpty()) {
                qDebug() << "[MainWindow] Setting audio source:" << resolvedAudioPath;
                m_player->setSource(QUrl::fromLocalFile(resolvedAudioPath));
                m_player->play(); // Play audio immediately
            }
            if (!videoPath.isEmpty() && videoPath != m_currentVideoPath) {
                qDebug() << "[MainWindow] Creating video window for:" << resolvedVideoPath;
                m_currentVideoPath = videoPath;
                openVideoWindow(resolvedVideoPath);
                // Attempt play with increased delay and error handling
                QTimer::singleShot(1000, this, [this, resolvedVideoPath]() {
                    if (m_videoWindow) {
                        QMediaPlayer::MediaStatus status = m_videoWindow->mediaStatus();
                        qDebug() << "[MainWindow] Video status after 1000ms:" << status;
                        if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
                            qDebug() << "[MainWindow] Playing video after load check:" << resolvedVideoPath;
                            m_videoWindow->play();
                        } else if (status == QMediaPlayer::InvalidMedia) {
                            qWarning() << "[MainWindow] Video failed to load, error:" << m_videoWindow->vw_player->errorString();
                            m_statusBar->showMessage("Error: Video failed to load - " + m_videoWindow->vw_player->errorString());
                        }
                    }
                });
            }
        }

        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath); // Parse but don’t apply
            emit updatePresetLoopsSignal(audioPath); // Trigger tab population
        } else if (!videoPath.isEmpty()) {
            loadLoopData(videoPath); // Parse but don’t apply
            emit updatePresetLoopsSignal(videoPath); // Trigger tab population
        }

        if (!imagePath.isEmpty() && QFile::exists(resolveAssetPath(imagePath))) {
            openImageWindow(resolveAssetPath(imagePath));
        }

        m_currentAudioPath = audioPath;
        m_currentVideoPath = videoPath;
        m_currentImagePath = imagePath;
        m_currentAssetPaths = assetPaths;
        updateFileInfo(audioPath.isEmpty() ? videoPath : audioPath, audioPath, assetPaths);
        m_statusBar->showMessage("Playing: " + m_currentBaseName);
    });
}

void MainWindow::loadMediaWithoutPlaying(const QString &audioPath, const QString &videoPath,
                                         const QString &imagePath, const QStringList &assetPaths) {
    static QTimer debounceTimer;
    if (debounceTimer.isActive()) {
        qDebug() << "[MainWindow] Debouncing loadMediaWithoutPlaying call";
        return;
    }

    debounceTimer.setSingleShot(true);
    debounceTimer.start(300); // 300ms debounce
    QTimer::singleShot(310, this, [this, audioPath, videoPath, imagePath, assetPaths]() {
        m_currentBaseName = QFileInfo(audioPath.isEmpty() ? videoPath : audioPath).baseName().split("_")[0];
        qDebug() << "[MainWindow] Loading media without playing - audio:" << audioPath << "video:" << videoPath << "imagePath:" << imagePath << "assets:" << assetPaths;

        // Check for preset loops before clearing file info
        m_hasPresetLoops = false;
        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in audio:" << audioPath;
            }
        }
        if (!videoPath.isEmpty() && !m_hasPresetLoops) {
            loadLoopData(videoPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in video:" << videoPath;
            }
        }

        // Update file info list
        m_fileInfoList->clear();
        QFileInfo fileInfo(resolveAssetPath(audioPath.isEmpty() ? videoPath : audioPath));
        if (!audioPath.isEmpty()) {
            m_fileInfoList->addItem("🎶 Audio: " + QFileInfo(audioPath).fileName());
        }
        if (m_hasPresetLoops) {
            m_fileInfoList->addItem("ℹ️ Preset loops available - Check Preset Loops tab!");
            qDebug() << "[MainWindow] Added preset loops message to fileInfoList";
        }
        if (!assetPaths.isEmpty()) {
            for (const QString &assetPath : assetPaths) {
                m_fileInfoList->addItem("🖼️ Image: " + QFileInfo(assetPath).fileName());
            }
        }
        if (fileInfo.suffix().toLower() == "mp3" || fileInfo.suffix().toLower() == "mp4") {
            QMediaPlayer tempPlayer;
            QString mediaPath = audioPath.isEmpty() ? videoPath : audioPath;
            tempPlayer.setSource(QUrl::fromLocalFile(resolveAssetPath(mediaPath)));
            connect(&tempPlayer, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
                int seconds = duration / 1000;
                m_fileInfoList->addItem(QString("Duration: %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
                qDebug() << "[MainWindow] Added duration to fileInfoList:" << seconds;
            }, Qt::QueuedConnection);
        }

        QString resolvedAudioPath = resolveAssetPath(audioPath);
        QString resolvedVideoPath = resolveAssetPath(videoPath);

        // Stop and clear existing players/windows
        m_player->stop();
        m_player->setSource(QUrl());
        qDeleteAll(m_stemPlayers);
        qDeleteAll(m_stemAudioOutputs);
        m_stemPlayers.clear();
        m_stemAudioOutputs.clear();
        updateStemFaders(false);

        if (m_videoWindow && (videoPath.isEmpty() || videoPath != m_currentVideoPath)) {
            m_videoWindow->close();
            delete m_videoWindow;
            m_videoWindow = nullptr;
            qDebug() << "[MainWindow] Closed existing video window due to path change or emptiness";
        }
        if (m_imageWindow) {
            m_imageWindow->close();
            delete m_imageWindow;
            m_imageWindow = nullptr;
        }

        if (m_currentMode != AudioMode::Stems) {
            if (!audioPath.isEmpty()) {
                qDebug() << "[MainWindow] Setting audio source:" << resolvedAudioPath;
                m_player->setSource(QUrl::fromLocalFile(resolvedAudioPath));
            }
            if (!videoPath.isEmpty() && videoPath != m_currentVideoPath) {
                qDebug() << "[MainWindow] Creating video window for:" << resolvedVideoPath;
                m_currentVideoPath = videoPath;
                openVideoWindow(resolvedVideoPath);
            }
        }

        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath);
        } else if (!videoPath.isEmpty()) {
            loadLoopData(videoPath);
        }

        if (!imagePath.isEmpty() && QFile::exists(resolveAssetPath(imagePath))) {
            qDebug() << "[MainWindow] Creating image window for:" << imagePath;
            openImageWindow(resolveAssetPath(imagePath));
        } else if (!assetPaths.isEmpty()) {
            for (const QString &assetPath : assetPaths) {
                if (assetPath.endsWith(".png") || assetPath.endsWith(".jpg")) {
                    qDebug() << "[MainWindow] Creating image window for:" << assetPath;
                    openImageWindow(resolveAssetPath(assetPath));
                    break;
                }
            }
        }

        m_currentAudioPath = audioPath;
        m_currentVideoPath = videoPath;
        m_currentImagePath = imagePath;
        m_currentAssetPaths = assetPaths;
        updateFileInfo(audioPath.isEmpty() ? videoPath : audioPath, audioPath, assetPaths);
        m_statusBar->showMessage("Ready: " + m_currentBaseName);
    });
}

/* void MainWindow::loadMedia(const QString &audioPath, const QString &videoPath, const QString &imagePath, const QStringList &assetPaths) {
    static QTimer debounceTimer;
    if (debounceTimer.isActive()) {
        qDebug() << "[MainWindow] Debouncing loadMedia call";
        return;
    }
    debounceTimer.setSingleShot(true);
    debounceTimer.start(300); // 300ms debounce
    QTimer::singleShot(310, this, [this, audioPath, videoPath, imagePath, assetPaths]() {
        resetMediaState();

    m_currentBaseName = QFileInfo(audioPath.isEmpty() ? videoPath : audioPath).baseName().split("_")[0];
    qDebug() << "[MainWindow] Loading media - audio:" << audioPath << "video:" << videoPath << "imagePath:" << imagePath << "assets:" << assetPaths;

    QString resolvedAudioPath = resolveAssetPath(audioPath);
    QString resolvedVideoPath = resolveAssetPath(videoPath);

    if (m_videoWindow && !videoPath.isEmpty() && videoPath == m_currentVideoPath) {
        qDebug() << "[MainWindow] Same video path, skipping reset:" << videoPath;
    } else {
        resetMediaState();
    }
    // Check for preset loops before clearing file info
        m_hasPresetLoops = false;
        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in audio:" << audioPath;
            }
        }
        if (!videoPath.isEmpty() && !m_hasPresetLoops) { // Only check if not already set
            loadLoopData(videoPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in video:" << videoPath;
            }
        }

        // Update file info list
        m_fileInfoList->clear();
        QFileInfo fileInfo(resolveAssetPath(audioPath.isEmpty() ? videoPath : audioPath));
        if (!audioPath.isEmpty()) {
            m_fileInfoList->addItem("🎶 Audio: " + QFileInfo(audioPath).fileName());
        }
        if (m_hasPresetLoops) {
            m_fileInfoList->addItem("ℹ️ Preset loops available - Check Preset Loops tab!");
            qDebug() << "[MainWindow] Added preset loops message to fileInfoList";
        }
        if (!assetPaths.isEmpty()) {
            for (const QString &assetPath : assetPaths) {
                m_fileInfoList->addItem("🖼️ Image: " + QFileInfo(assetPath).fileName());
            }
        }
        if (fileInfo.suffix().toLower() == "mp3" || fileInfo.suffix().toLower() == "mp4") {
            QMediaPlayer tempPlayer;
            QString mediaPath = audioPath.isEmpty() ? videoPath : audioPath;
            tempPlayer.setSource(QUrl::fromLocalFile(resolveAssetPath(mediaPath)));
            connect(&tempPlayer, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
                int seconds = duration / 1000;
                m_fileInfoList->addItem(QString("Duration: %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
                qDebug() << "[MainWindow] Added duration to fileInfoList:" << seconds;
            }, Qt::QueuedConnection);
        }

    m_player->stop();
    m_player->setSource(QUrl());
    qDeleteAll(m_stemPlayers);
    qDeleteAll(m_stemAudioOutputs);
    m_stemPlayers.clear();
    m_stemAudioOutputs.clear();
    updateStemFaders(false);

    if (m_currentMode != AudioMode::Stems) {
        if (m_videoWindow && (videoPath.isEmpty() || videoPath != m_currentVideoPath)) {
            m_videoWindow->close();
            delete m_videoWindow;
            m_videoWindow = nullptr;
        }

        if (!audioPath.isEmpty()) {
            qDebug() << "[MainWindow] Setting audio source:" << resolvedAudioPath;
            m_player->setSource(QUrl::fromLocalFile(resolvedAudioPath));
            QTimer::singleShot(100, this, [this]() {
                if (m_player->error() == QMediaPlayer::NoError && m_player->mediaStatus() == QMediaPlayer::LoadedMedia) {
                    m_player->play();
                }
            });
        }
        if (!videoPath.isEmpty() && videoPath != m_currentVideoPath) {
            qDebug() << "[MainWindow] Creating video window for:" << resolvedVideoPath;
            m_currentVideoPath = videoPath;
            openVideoWindow(resolvedVideoPath);
            QTimer::singleShot(500, this, [this]() {
                if (m_videoWindow && !m_videoWindow->isHidden()) {
                    m_videoWindow->play();
                }
            });
        }
    }

    if (!audioPath.isEmpty()) {
        loadLoopData(audioPath); // Parse but don’t apply
        emit updatePresetLoopsSignal(audioPath); // Trigger tab population
    } else if (!videoPath.isEmpty()) {
        loadLoopData(videoPath); // Parse but don’t apply
        emit updatePresetLoopsSignal(videoPath); // Trigger tab population
    }

    if (!imagePath.isEmpty() && QFile::exists(resolveAssetPath(imagePath))) {
        openImageWindow(resolveAssetPath(imagePath));
    }

    m_currentAudioPath = audioPath;
    m_currentVideoPath = videoPath;
    m_currentImagePath = imagePath;
    m_currentAssetPaths = assetPaths;
    updateFileInfo(audioPath.isEmpty() ? videoPath : audioPath, audioPath, assetPaths);
    m_statusBar->showMessage("Playing: " + m_currentBaseName);
    });
}

void MainWindow::loadMediaWithoutPlaying(const QString &audioPath, const QString &videoPath,
                             const QString &imagePath, const QStringList &assetPaths) {
    static QTimer debounceTimer;
    if (debounceTimer.isActive()) {
        qDebug() << "[MainWindow] Debouncing loadMediaWithoutPlaying call";
        return;
    }

    debounceTimer.setSingleShot(true);
    debounceTimer.start(300); // 300ms debounce
    QTimer::singleShot(310, this, [this, audioPath, videoPath, imagePath, assetPaths]() {
        resetMediaState();

        // Check for preset loops before clearing file info
        m_hasPresetLoops = false;
        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in audio:" << audioPath;
            }
        }
        if (!videoPath.isEmpty() && !m_hasPresetLoops) { // Only check if not already set
            loadLoopData(videoPath);
            if (m_hasPresetLoops) {
                qDebug() << "[MainWindow] Preset loops detected in video:" << videoPath;
            }
        }

        // Update file info list
        m_fileInfoList->clear();
        QFileInfo fileInfo(resolveAssetPath(audioPath.isEmpty() ? videoPath : audioPath));
        if (!audioPath.isEmpty()) {
            m_fileInfoList->addItem("🎶 Audio: " + QFileInfo(audioPath).fileName());
        }
        if (m_hasPresetLoops) {
            m_fileInfoList->addItem("ℹ️ Preset loops available - Check Preset Loops tab!");
            qDebug() << "[MainWindow] Added preset loops message to fileInfoList";
        }
        if (!assetPaths.isEmpty()) {
            for (const QString &assetPath : assetPaths) {
                m_fileInfoList->addItem("🖼️ Image: " + QFileInfo(assetPath).fileName());
            }
        }
        if (fileInfo.suffix().toLower() == "mp3" || fileInfo.suffix().toLower() == "mp4") {
            QMediaPlayer tempPlayer;
            QString mediaPath = audioPath.isEmpty() ? videoPath : audioPath;
            tempPlayer.setSource(QUrl::fromLocalFile(resolveAssetPath(mediaPath)));
            connect(&tempPlayer, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
                int seconds = duration / 1000;
                m_fileInfoList->addItem(QString("Duration: %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
                qDebug() << "[MainWindow] Added duration to fileInfoList:" << seconds;
            }, Qt::QueuedConnection);
        }

        // Set m_currentBaseName (fixing newBaseName typo)
        m_currentBaseName = QFileInfo(audioPath.isEmpty() ? videoPath : audioPath).baseName().split("_")[0];
        qDebug() << "[MainWindow] Set m_currentBaseName to:" << m_currentBaseName;

        QString resolvedAudioPath = resolveAssetPath(audioPath);
        QString resolvedVideoPath = resolveAssetPath(videoPath);

        // Stop and clear all players
        m_player->stop();
        m_player->setSource(QUrl());
        qDeleteAll(m_stemPlayers);
        qDeleteAll(m_stemAudioOutputs);
        m_stemPlayers.clear();
        m_stemAudioOutputs.clear();
        updateStemFaders(false); // Disable faders when not in stems mode

        if (m_currentMode != AudioMode::Stems) {
            // Handle video window only if path changed or empty
            if (m_videoWindow && (videoPath.isEmpty() || videoPath != m_currentVideoPath)) {
                m_videoWindow->close();
                delete m_videoWindow;
                m_videoWindow = nullptr;
                qDebug() << "[MainWindow] Closed existing video window due to path change or emptiness";
            }

            if (!audioPath.isEmpty()) {
                qDebug() << "[MainWindow] Setting audio source:" << resolvedAudioPath;
                m_player->setSource(QUrl::fromLocalFile(resolvedAudioPath));
            }
            if (!videoPath.isEmpty() && videoPath != m_currentVideoPath) {
                qDebug() << "[MainWindow] Creating video window for:" << resolvedVideoPath;
                m_currentVideoPath = videoPath;
                openVideoWindow(resolvedVideoPath);
            }
        } else {
            qDebug() << "[MainWindow] Stems mode active, deferring to loadStems";
        }

        // Load loop data after media setup
        if (!audioPath.isEmpty()) {
            loadLoopData(audioPath);
        } else if (!videoPath.isEmpty()) {
            loadLoopData(videoPath);
        }

        if (!imagePath.isEmpty() && QFile::exists(resolveAssetPath(imagePath))) {
            qDebug() << "[MainWindow] Creating image window for:" << imagePath;
            openImageWindow(resolveAssetPath(imagePath));
        } else if (!assetPaths.isEmpty()) {
            for (const QString &assetPath : assetPaths) {
                if (assetPath.endsWith(".png") || assetPath.endsWith(".jpg")) {
                    qDebug() << "[MainWindow] Creating image window for:" << assetPath;
                    openImageWindow(resolveAssetPath(assetPath));
                    break;
                }
            }
        }

        m_currentAudioPath = audioPath;
        m_currentVideoPath = videoPath;
        m_currentImagePath = imagePath;
        m_currentAssetPaths = assetPaths;
        updateFileInfo(audioPath.isEmpty() ? videoPath : audioPath, audioPath, assetPaths);
        m_statusBar->showMessage("Ready: " + m_currentBaseName);
    });
}  */

void MainWindow::keyPressEvent(QKeyEvent *event) {
    if (event->isAutoRepeat()) {
        event->ignore();
        return;
    }

    switch (event->key()) {
    case Qt::Key_A:
    case Qt::Key_Z:
    case Qt::Key_Space:
        if (m_currentMode == AudioMode::Stems && !m_stemPlayers.isEmpty()) {
            for (auto *player : m_stemPlayers) {
                if (player->playbackState() == QMediaPlayer::PlayingState) {
                    player->pause();
                } else {
                    player->play();
                }
            }
        } else {
            if (m_player->playbackState() == QMediaPlayer::PlayingState) {
                m_player->pause();
                qDebug() << "[MainWindow] Audio paused via" << event->text();
            } else {
                m_player->play();
                qDebug() << "[MainWindow] Audio played via" << event->text();
            }
        }
        break;
    default:
        QMainWindow::keyPressEvent(event);
        break;
    }
}

void MainWindow::updateStemFaders(bool enable) {
    for (int i = 0; i < 6; ++i) {
        m_stemFaders[i]->setEnabled(enable);
        if (enable && i < m_stemPlayers.size()) {
            m_stemFaders[i]->setValue(m_stemPlayers[i]->audioOutput() ? m_stemPlayers[i]->audioOutput()->volume() * 100 : 70);
        }
    }
}

void MainWindow::loadStems() {
    QStringList fileNames = QFileDialog::getOpenFileNames(this, "Load Stem Files",
                        resolveAssetPath("assets/stems"), "Audio Files (*.wav)");
    if (fileNames.isEmpty()) return;

    qDeleteAll(m_stemPlayers);
    qDeleteAll(m_stemAudioOutputs);
    m_stemPlayers.clear();
    m_stemAudioOutputs.clear();

    m_currentMode = AudioMode::Stems;
    m_audioFull->setChecked(false);
    m_audioBkg->setChecked(false);
    m_audioSplit->setChecked(false);
    m_audio90pc->setChecked(false);
    updateStemFaders(true);

    // Get folder path and name from the first file
    if (!fileNames.isEmpty()) {
        QFileInfo firstFileInfo(fileNames[0]);
        QString folderPath = firstFileInfo.absolutePath();
        QString folderName = firstFileInfo.dir().dirName();
        qDebug() << "[MainWindow] Loading stems from folder:" << folderPath << "Folder name:" << folderName;

        // Check for image with folder name
        QString imagePath = folderPath + "/" + folderName + ".png";
        if (!QFile::exists(imagePath)) {
            imagePath = folderPath + "/" + folderName + ".jpg";
        }
        if (QFile::exists(imagePath)) {
            qDebug() << "[MainWindow] Found image for stems:" << imagePath;
            openImageWindow(imagePath);
        } else {
            qDebug() << "[MainWindow] No image found for folder:" << folderName;
            if (m_imageWindow) {
                m_imageWindow->close();
                delete m_imageWindow;
                m_imageWindow = nullptr;
            }
        }

        // Load stem files
        for (int i = 0; i < qMin(fileNames.size(), 6); ++i) {
            QFileInfo fileInfo(fileNames[i]);
            QString baseName = fileInfo.fileName();
            if (!baseName.endsWith(".wav")) continue;

            QAudioOutput *audioOutput = new QAudioOutput(this);
            QMediaPlayer *player = new QMediaPlayer(this);
            player->setAudioOutput(audioOutput);
            player->setSource(QUrl::fromLocalFile(fileNames[i]));
            m_stemPlayers.append(player);
            m_stemAudioOutputs.append(audioOutput);

            m_faderLabels[i + 1]->setText(QString::number(i + 1) + "\n" + baseName);
            connect(m_stemFaders[i], &QSlider::valueChanged, this, [this, player, audioOutput, i](int value) {
                if (player && player->audioOutput()) player->audioOutput()->setVolume(value / 100.0);
                qDebug() << "[MainWindow] Stem" << i << "volume set to:" << value;
            });
        }

        for (int i = fileNames.size(); i < 6; ++i) {
            m_faderLabels[i + 1]->setText("Track " + QString::number(i + 1));
        }

        for (int i = 0; i < m_stemPlayers.size(); ++i) {
            if (m_stemPlayers[i] && m_stemPlayers[i]->audioOutput()) {
                m_stemPlayers[i]->audioOutput()->setVolume(m_masterFader->value() / 100.0);
            }
        }

        emit stemPlayersChanged(); // Trigger progress bar update
        m_statusBar->showMessage("Loaded " + QString::number(m_stemPlayers.size()) + " stems");
    }
}

