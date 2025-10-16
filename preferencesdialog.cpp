#include "preferencesdialog.h"
#include <QLabel>
#include <QSpinBox>
#include <QLineEdit>
#include <QComboBox>
#include <QDir>
#include <QFormLayout>
#include <QFileDialog>
#include <QDebug>

PreferencesDialog::PreferencesDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Preferences"));
    
    // Use a main vertical layout for the dialog
    auto mainLayout = new QVBoxLayout(this);
    
    // 1. Tab Widget
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->addTab(createGeneralTab(), tr("General"));
    m_tabWidget->addTab(createDisplayTab(), tr("Display"));
    // Add more tabs as needed...
    
    mainLayout->addWidget(m_tabWidget);
    
    // 2. Standard Buttons (OK, Cancel, Apply)
    auto buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch(); // Pushes buttons to the right
    
    auto okButton = new QPushButton(tr("OK"));
    auto cancelButton = new QPushButton(tr("Cancel"));
    auto applyButton = new QPushButton(tr("Apply"));
    
    buttonLayout->addWidget(okButton);
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(applyButton);
    
    mainLayout->addLayout(buttonLayout);
    
    // Connect slots
    connect(okButton, &QPushButton::clicked, this, &PreferencesDialog::saveSettings);
    connect(okButton, &QPushButton::clicked, this, &PreferencesDialog::accept); // Closes the dialog
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject); // Closes the dialog
    connect(applyButton, &QPushButton::clicked, this, &PreferencesDialog::applySettings);
    
    // Load existing settings when the dialog is opened
    loadSettings();
}

PreferencesDialog::~PreferencesDialog() = default;

// --- Tab Creation Functions ---

QWidget *PreferencesDialog::createGeneralTab() {
    auto generalWidget = new QWidget();
    auto layout = new QFormLayout(generalWidget);
    
    // Dummy Setting 1: folder_to_resources (QSettings key: "paths/resourceFolder")
    auto pathLineEdit = new QLineEdit();
    auto browseButton = new QPushButton(tr("Browse..."));
    auto pathLayout = new QHBoxLayout();
    pathLayout->addWidget(pathLineEdit);
    pathLayout->addWidget(browseButton);
    
    layout->addRow(tr("Resource Folder:"), pathLayout);
    
    // Action to select folder
    connect(browseButton, &QPushButton::clicked, this, [=]() {
        QString folder = QFileDialog::getExistingDirectory(this, tr("Select Resource Folder"), pathLineEdit->text());
        if (!folder.isEmpty()) {
            pathLineEdit->setText(QDir::toNativeSeparators(folder));
        }
    });

    // Store the widget reference for later reading
    pathLineEdit->setObjectName("general_resource_path"); 

    // Add stretch to keep controls at the top
    layout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    return generalWidget;
}

QWidget *PreferencesDialog::createDisplayTab() {
    auto displayWidget = new QWidget();
    auto layout = new QFormLayout(displayWidget);
    
    // Dummy Setting 2: number_of_screens (QSettings key: "display/screenCount")
    auto screenCountSpinBox = new QSpinBox();
    screenCountSpinBox->setRange(1, 4);
    screenCountSpinBox->setObjectName("display_screen_count");
    layout->addRow(tr("Number of Screens:"), screenCountSpinBox);
    
    // Dummy Setting 3: app_layout (QSettings key: "display/layoutOrientation")
    auto layoutComboBox = new QComboBox();
    layoutComboBox->addItem("Portrait");
    layoutComboBox->addItem("Landscape");
    layoutComboBox->setObjectName("display_orientation");
    layout->addRow(tr("App Layout:"), layoutComboBox);

    // Add stretch to keep controls at the top
    layout->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));

    return displayWidget;
}

// --- Settings Handling ---

QVariant PreferencesDialog::readSetting(const QString& key, const QVariant& defaultValue) {
    QSettings settings;
    return settings.value(key, defaultValue);
}

void PreferencesDialog::writeSetting(const QString& key, const QVariant& value) {
    QSettings settings;
    settings.setValue(key, value);
    settings.sync(); // Force write to disk immediately
}

void PreferencesDialog::loadSettings() {
    // General Tab
    auto resourcePathEdit = findChild<QLineEdit*>("general_resource_path");
    if (resourcePathEdit) {
        resourcePathEdit->setText(readSetting("paths/resourceFolder", QDir::currentPath()).toString());
    }
    
    // Display Tab
    auto screenCountSpinBox = findChild<QSpinBox*>("display_screen_count");
    if (screenCountSpinBox) {
        screenCountSpinBox->setValue(readSetting("display/screenCount", 1).toInt());
    }
    
    auto orientationCombo = findChild<QComboBox*>("display_orientation");
    if (orientationCombo) {
        QString savedOrientation = readSetting("display/layoutOrientation", "Landscape").toString();
        orientationCombo->setCurrentText(savedOrientation);
    }
    
    qDebug() << "[Preferences] Settings loaded into dialog.";
}

void PreferencesDialog::applySettings() {
    // This slot is typically called when "Apply" is pressed. 
    // It saves the settings AND applies them *without* closing the dialog.
    
    // --- SAVE SETTINGS TO QSettings ---
    
    // General Tab
    auto resourcePathEdit = findChild<QLineEdit*>("general_resource_path");
    if (resourcePathEdit) {
        writeSetting("paths/resourceFolder", resourcePathEdit->text());
    }
    
    // Display Tab
    auto screenCountSpinBox = findChild<QSpinBox*>("display_screen_count");
    if (screenCountSpinBox) {
        writeSetting("display/screenCount", screenCountSpinBox->value());
    }
    
    auto orientationCombo = findChild<QComboBox*>("display_orientation");
    if (orientationCombo) {
        writeSetting("display/layoutOrientation", orientationCombo->currentText());
    }
    
    qDebug() << "[Preferences] Settings applied (saved to QSettings).";
    
    // --- APPLY SETTINGS TO APP ---
    // You may need to emit a signal here to notify MainWindow (or other parts of the app)
    // that settings have changed and they need to re-read them and update the UI.
    // e.g., emit settingsUpdated(); (You'd need to add a signal to the class header)
}

void PreferencesDialog::saveSettings() {
    // This slot is called when "OK" is pressed. It applies settings and then closes.
    applySettings(); // Save and apply
}
