// ScreenLayoutManager.cpp

#include "screenlayoutmanager.h"

ScreenLayoutManager::ScreenLayoutManager(QObject *parent)
    : QObject(parent), m_dualMonitor(false), m_overrideActive(false)
    //, m_overrideValue(false)
{}

ScreenLayoutManager& ScreenLayoutManager::instance() {
    static ScreenLayoutManager manager;
    return manager;
}

void ScreenLayoutManager::detectScreens() {
    if (m_overrideActive) {
        return;
    }
    m_singleMonitor = (QGuiApplication::screens().count() == 1);
    m_dualMonitor = (QGuiApplication::screens().count() == 2);
    qDebug() << "\nDetect screens --> m_singleMonitor = " << (QGuiApplication::screens().count() == 1);
    qDebug() << "\nDetect screens --> m_dualMonitor = " << (QGuiApplication::screens().count() == 2);
}

void ScreenLayoutManager::overrideDualMonitor(bool overrideFlag) {
    if (overrideFlag) {
        m_dualMonitor = false;
        m_singleMonitor = true;
        m_overrideActive = true;
        qDebug() << ">>> Single Monitor on override flag true...";
    } else {
        m_dualMonitor = true;
        m_singleMonitor = false;
        m_overrideActive = false;
        qDebug() << ">>> No monitor override(s) active...";
    }
}

bool ScreenLayoutManager::isSingleMonitor() const {
    // this will be true for a single monitor, and when 'dual monitor' is being overridden
    return m_singleMonitor;

}



