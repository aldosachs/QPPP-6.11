#ifndef PREFERENCESDIALOG_H
#define PREFERENCESDIALOG_H

#include <QDialog>
#include <QTabWidget>
#include <QSettings>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

class PreferencesDialog : public QDialog {
    Q_OBJECT

public:
    explicit PreferencesDialog(QWidget *parent = nullptr);
    ~PreferencesDialog() override;

private slots:
    void applySettings();
    void saveSettings();
    void loadSettings();

private:
    // UI elements
    QTabWidget *m_tabWidget;
    
    // Pages/Widgets for each tab
    QWidget *createGeneralTab();
    QWidget *createDisplayTab();
    
    // Dummy settings fields (declarations only for this example)
    // You'll replace these with actual UI components (like QSpinBox, QComboBox, QLineEdit, etc.)
    
    // Helper function to read/write a specific setting using QSettings
    QVariant readSetting(const QString& key, const QVariant& defaultValue = QVariant());
    void writeSetting(const QString& key, const QVariant& value);
};

#endif // PREFERENCESDIALOG_H
