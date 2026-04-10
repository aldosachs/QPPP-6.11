#include "playlistwidget.h"
#include "utils.h"
#include <QVBoxLayout>
#include <QFile>
#include <QTextStream>
#include <QDebug>
#include <QDir>
#include <QMap>
#include <QTabWidget>
#include <QListWidgetItem>
#include <QMediaPlayer>
#include <QTimer>
#include <QCoreApplication>
#include <QStringList>
#include <QList>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <qlistwidget.h>

PlaylistWidget::PlaylistWidget(QWidget *parent) : QWidget(parent), m_doubleClickPending(false) {

    QVBoxLayout *layout = new QVBoxLayout(this);
    m_tabWidget = new QTabWidget(this);

    m_listWidget = new QListWidget(this);
    m_tabWidget->addTab(m_listWidget, "Playlist Pieces");

    // add preset loop Tab
    m_selectionList = new QListWidget(this);
    m_tabWidget->addTab(m_selectionList, "Preset Loops");

    layout->addWidget(m_tabWidget);

    QString tabStyle = "QTabBar {background-color: #000000; color:#ffffff;}"
                       "QTabBar::tab:selected {height: 9px; width: 60px;background-color: #505050; color:#d0d0d0;font-size:8pt;}";
    this->m_tabWidget->setStyleSheet(tabStyle);

    connect(m_listWidget, &QListWidget::itemClicked, this, &PlaylistWidget::handleSingleClick);
    connect(m_listWidget, &QListWidget::itemDoubleClicked, this, &PlaylistWidget::handleDoubleClick);
    connect(m_selectionList, &QListWidget::itemClicked, this, &PlaylistWidget::handleLoopSelection);

    // Log the connection completeions startup
    updateTabStyles();
    connect(m_selectionList, &QListWidget::itemSelectionChanged, this, &PlaylistWidget::updateTabStyles);
    qDebug() << "[PlaylistWidget] Connections set up for m_selectionList";
}

void PlaylistWidget::updateTabStyles() {
    m_tabWidget->setStyleSheet(
        "QTabBar::tab {"
        "   background-color: black;"
        "   color: green;"
        "   padding: 1px;"
        "   max-width: 150px;"
        "   width:  130px;"
        "   font-family: Calibri;"
        "   font-size: 10pt;"
        "}"
        "QTabBar::tab:selected {"
        "   padding: 1px;"
        "   background-color: #303030;"
        "   color: lightgreen;"
        "   font-weight: bold;"
        "}"
        "QTabBar::tab:!selected {"
        "   padding: 1px;"
        "   background-color: #201020;"
        "   color: green;"
        "}"
        );
    m_listWidget->setStyleSheet(
        "QListWidget::item {"
        "    max-width: 150px;"
        "    padding: 2px;"
        "    font-size: 10px;"
        "}"
        "QListWidget::item:selected {"
        "    background-color: #3399cc;"
        "    color: white;"
        "}"
        "QListWidget::item:!selected {"
        "    background-color: #f0f0f0;"
        "    color: black;"
        "}"
        );
    m_selectionList->setStyleSheet(
        "QListWidget::item {"
        "    max-width: 150px;"
        "    padding: 2px;"
        "    font-size: 10px;"
        "}"
        "QListWidget::item:selected {"
        "    background-color: #3399cc;"
        "    color: white;"
        "}"
        "QListWidget::item:!selected {"
        "    background-color: #f0f0f0;"
        "    color: black;"
        "}"
        );
    for (int i = 0; i < m_listWidget->count(); ++i) {
        m_listWidget->item(i)->setSizeHint(QSize(150, 20));
    }
    for (int i = 0; i < m_selectionList->count(); ++i) {
        m_selectionList->item(i)->setSizeHint(QSize(150, 20));
    }
}

void PlaylistWidget::nextItem() {
    qDebug() << "[PlaylistWidget] Moving to next item";
    // Logic to select the next item in your playlist (e.g., QList or QTableWidget)
    // Something like:
    // QListWidget *list = findChild<QListWidget*>("yourListWidgetName");
    // if (list) {
    //     int nextRow = (list->currentRow() + 1) % list->count();
    //     list->setCurrentRow(nextRow);
    //     emit itemClicked(list->item(nextRow)); // Adjust signal as needed
    // }
}

void PlaylistWidget::loadPlaylist(const QString &playlistPath) {
    resetPlaylistWidgets();

    QFile file(playlistPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[PlaylistWidget] Failed to open playlist:" << playlistPath;
        return;
    }

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith("#")) continue;

        QStringList parts = line.split("/");
        if (parts.size() != 2) {
            qWarning() << "[PlaylistWidget] Invalid playlist entry:" << line;
            continue;
        }

        QString folder = parts[0];
        QString fileName = parts[1];
        QString piecePath = QString("assets/playlists/pieces/%1/%2").arg(folder, fileName);

        QString fullPath = resolveAssetPath(piecePath);
        qDebug() << "[PlaylistWidget:146:loadPlaylist] Piece--> " << fullPath;
        if (!QFile::exists(fullPath)) {
            qWarning() << "[PlaylistWidget:148] File not found:" << fullPath;
            continue;
        }

        QListWidgetItem *item = new QListWidgetItem(fileName, m_listWidget);
        item->setData(Qt::UserRole, piecePath);
        // No loop count here—handled by updatePresetLoops
    }
    file.close();
    // Trigger preset loop update for the first item (or all if needed)
    if (m_listWidget->count() > 0) {
        QString firstPiecePath = m_listWidget->item(0)->data(Qt::UserRole).toString();
        updatePresetLoops(firstPiecePath); // Update loops for the first piece
    }
    updateTabStyles();
    emit playlistLoaded(); // Signal MainWindow
}
void PlaylistWidget::resetPlaylistWidgets() {
    if (m_resettingWidgets) return;
    m_resettingWidgets = true;

    // Clear playlist widgets - go back to a restart state...
    m_selectionList->clear();
    m_listWidget->clear();

    // Update the tab title for the Preset Loops tab (index 1)
    updateTabStyles();
    QString tabText;
    tabText = QString("Playlist Pieces");
    m_tabWidget->setTabText(0, tabText);
    tabText = QString("🔈 No Preset Loops");
    m_tabWidget->setTabText(1, tabText);
    // Focus "Playlist Pieces" tab (index 0)
    m_tabWidget->setCurrentIndex(0);
    m_resettingWidgets = false;
    // and after playlistwidgets are reset, clean up m_player ui in mainwindow
    emit requestClearMainUi();
    qDebug() << "[PlaylistWidget::resetPlaylistWidgets] -> triggered & complete...";
}

void PlaylistWidget::updatePresetLoops(const QString &mediaPath) {
    m_selectionList->clear(); // Reset the list
    int loopCount = 0; // Initialized to 0. This is what you need to update!

    QFileInfo fileInfo(mediaPath);
    QString baseName = fileInfo.completeBaseName();
    QString folderPath = fileInfo.absolutePath();
    QString relativePath = folderPath.mid(folderPath.indexOf("assets/playlists/pieces/"));
    QString loopFilePath = resolveAssetPath(relativePath + "/" + baseName + ".loops.json");
    qDebug() << "[PlaylistWidget] Loading loop data from:" << loopFilePath;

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

                    // get the size of the array and update loopCount
                    loopCount = loops.size();

                    for (const QJsonValue &loopValue : loops) {
                        QJsonObject loopObj = loopValue.toObject();
                        QString loopId = loopObj["loop_id"].toString();
                        QString description = loopObj["loop_description"].toString();
                        QString itemText = description + " (ID: " + loopId + ")";
                        QListWidgetItem *item = new QListWidgetItem(itemText, m_selectionList);
                        item->setData(Qt::UserRole, loopObj); // Store QJsonObject in the item
                        qDebug() << "[PlaylistWidget] Added loop item:" << itemText;
                    }
                }
            }
        }
    }

    // Now, loopCount will have the correct value from the JSON array size
    qDebug() << "loopCount = " << loopCount;

    QString tabText;
    m_hasPresetLoops = (loopCount > 0); // Correctly set m_hasPresetLoops

    if (m_hasPresetLoops) {
        tabText = QString("🔁 %1 Preset Loops ").arg(loopCount);
        m_tabWidget->setStyleSheet(
            "QTabBar::tab {"
            "    background-color: darkgray;"
            "    color: green;"
            "    padding: 2px;"
            "    max-width: 150px;"
            "    width:  130px;"
            "    font-family: Calibri;"
            "    font-size: 10pt;"
            "}"
            "QTabBar::tab:selected {"
            "    padding: 1px;"
            "    background-color: #606060;"
            "    color: lightgreen;"
            "    font-weight: bold;"
            "}"
            "QTabBar::tab:!selected {"
            "    padding: 1px;"
            "    background-color: #201020;"
            "    color: green;"
            "}"
            );
    } else {
        // This sets a msg if no loops are found.
        tabText = QString("-> No Preset Loops <-");
        // can reset the stylesheet here if needed
        // m_tabWidget->setStyleSheet("");
    }

    // update the tab title for the 'Preset Loops' tab (index 1)
    m_tabWidget->setTabText(1, tabText);
    updateTabStyles();
}

void PlaylistWidget::handleLoopSelection(QListWidgetItem *item) {
    static QTimer debounceTimer;
    if (debounceTimer.isActive()) {
        qDebug() << "[PlaylistWidget] Debouncing handleLoopSelection";
        return;
    }
    debounceTimer.setSingleShot(true);
    debounceTimer.start(300); // 300ms debounce

    qDebug() << "[PlaylistWidget] handleLoopSelection triggered for item:" << item->text();
    QVariant data = item->data(Qt::UserRole);
    if (data.isValid() && data.canConvert<QJsonObject>()) {
        QJsonObject loopObj = data.toJsonObject();
        qint64 startTime = loopObj["loop_start_time"].toInt();
        qint64 endTime = loopObj["loop_end_time"].toInt();
        emit loopSelected(startTime, endTime);
        qDebug() << "[PlaylistWidget] Selected loop:" << startTime << "-" << endTime;
    } else {
        qDebug() << "[PlaylistWidget] Invalid data for item:" << item->text();
    }
}

void PlaylistWidget::loadPlaylistFromFile(const QString &playlistPath) {
    m_listWidget->clear();
    QDir playlistsDir(resolveAssetPath("assets/playlists"));
    QStringList playlistFiles = playlistsDir.entryList(QStringList() << "*.txt", QDir::Files | QDir::NoDotAndDotDot);
    for (const QString &file : playlistFiles) {
        m_listWidget->addItem(file);
    }
}

void PlaylistWidget::handleSingleClick(QListWidgetItem *item) {
    QString piecePath = item->data(Qt::UserRole).toString();
    if (!piecePath.isEmpty()) {
        qDebug() << "[PlaylistWidget:86:handleSingleClick] Piece--> " << piecePath;
        scanForMedia(piecePath);
        qDebug() << "[PlaylistWidget:89:handleSingleClick] m_currentImagePath--> " << m_currentImagePath;
    }
}

void PlaylistWidget::handleDoubleClick(QListWidgetItem *item) {
    static QTimer debounceTimer;
    if (debounceTimer.isActive()) {
        qDebug() << "[PlaylistWidget] Debouncing double click";
        return;
    }
    debounceTimer.setSingleShot(true);
    debounceTimer.start(300); // 300ms debounce
}

void PlaylistWidget::scanForMedia(const QString &filePath) {
    QFileInfo fileInfo(filePath);
    QString fullBaseName = fileInfo.completeBaseName(); // e.g., "Autumn leaves"
    QString folderPath = resolveAssetPath(fileInfo.path()); // Absolute path to directory
    QString audioPath, videoPath, imagePath;
    QStringList assetPaths;

    QMap<QString, QString> audioVariants; // Map of mode -> file path

    qDebug() << "[PlaylistWidget] Scanning for media - filePath:" << filePath
             << "fullBaseName:" << fullBaseName
             << "folderPath:" << folderPath;

    QDir dir(folderPath);
    if (!dir.exists()) {
        qWarning() << "[PlaylistWidget] Directory does not exist:" << folderPath;
        return;
    }
    dir.setFilter(QDir::Files | QDir::NoDotAndDotDot);

    // Check for audio or video
    if (fileInfo.suffix().toLower() == "mp3") {
        audioPath = filePath;
        audioVariants["full"] = filePath;
    } else if (fileInfo.suffix().toLower() == "mp4") {
        videoPath = filePath;
    }
    // Scan for audio variants
    QStringList audioFilters = {
        fullBaseName + ".mp3",  // assume the [base name+.mp3] is the full track (no need for the redundant "_full" extension)
        fullBaseName + "_backing.mp3",
        fullBaseName + "_split.mp3",
        fullBaseName + "_90pc.mp3"
    };

    dir.setNameFilters(audioFilters);
    QFileInfoList audioFiles = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &audioFile : audioFiles) {
        QString audioFilePath = audioFile.absoluteFilePath().replace(QDir::currentPath() + "/", "");
        QString fileName = audioFile.fileName();
        qDebug() << "[PlaylistWidget] Found audio file " << fileName << "->" << audioFilePath;

        // Determine audio type from filename
        if (fileName.contains(".mp3")) {   // assume the [base name+.mp3] is the full track, other types have [base name+_type.mp3] naming...
            audioVariants["full"] = audioFilePath;
            qDebug() << "[PlaylistWidget] Found audio variant:" << fileName << "->" << audioFilePath;
        } else if (fileName.contains("_backing.mp3")) {
            audioVariants["backing"] = audioFilePath;
            qDebug() << "[PlaylistWidget] Found audio variant:" << fileName << "->" << audioFilePath;
        } else if (fileName.contains("_split.mp3")) {
            audioVariants["split"] = audioFilePath;
            qDebug() << "[PlaylistWidget] Found audio variant:" << fileName << "->" << audioFilePath;
        } else if (fileName.contains("_90pc.mp3")) {
            audioVariants["90pc"] = audioFilePath;
            qDebug() << "[PlaylistWidget] Found audio variant:" << fileName << "->" << audioFilePath;
        }

        // qDebug() << "[PlaylistWidget] Found audio variant:" << fileName << "->" << audioFilePath;
    }

    // Reset filters for image scanning
    dir.setNameFilters(QStringList());

    // Check for default image
    if (!audioPath.isEmpty() || !videoPath.isEmpty()) {
        QString defaultImageFilename = fileInfo.fileName();
        defaultImageFilename.replace(".mp3", ".png").replace(".mp4", ".png");
        if (dir.exists(defaultImageFilename)) {
            imagePath = fileInfo.path() + "/" + defaultImageFilename; // Relative path
        } else {
            defaultImageFilename.replace(".png", ".jpg");
            if (dir.exists(defaultImageFilename)) {
                imagePath = fileInfo.path() + "/" + defaultImageFilename;
            }
        }
        qDebug() << "[PlaylistWidget] Default image checked:" << defaultImageFilename
                 << "Result:" << imagePath;
    }


    // Check for variant images
    QStringList filters = {
        fullBaseName + "_leadsheet.png", fullBaseName + "_leadsheet.jpg",
        fullBaseName + "_chordsheet.png", fullBaseName + "_chordsheet.jpg",
        fullBaseName + "_guidetones.png", fullBaseName + "_guidetones.jpg",
        fullBaseName + "_scalepatterns.png", fullBaseName + "_scalepatterns.jpg"
    };
    dir.setNameFilters(filters);
    QFileInfoList assetFiles = dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &assetFile : assetFiles) {
        QString assetPath = assetFile.absoluteFilePath().replace(QDir::currentPath() + "/", "");
        assetPaths << assetPath;
        qDebug() << "[PlaylistWidget] Found variant asset:" << assetPath;
    }

    // Store results and emit signal
    m_currentAudioPath = audioPath;
    m_currentVideoPath = videoPath;
    m_currentImagePath = imagePath;
    m_currentAssetPaths = assetPaths;

    // Store audio variants
    m_currentAudioVariants = audioVariants;

    qDebug() << "[PlaylistWidget] Audio:" << audioPath
             << "Video:" << videoPath
             << "Image:" << imagePath
             << "Assets:" << assetPaths;

    // emit mediaLoaded(audioPath, videoPath, imagePath, assetPaths);
    emit mediaLoaded(audioPath, videoPath, imagePath, assetPaths, audioVariants);
}
