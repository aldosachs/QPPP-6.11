// ScreenLayoutManager.cpp

#include "screenlayoutmanager.h"

ScreenLayoutManager::ScreenLayoutManager(QObject *parent)
    : QObject(parent), m_dualMonitor(true), m_overrideActive(false), m_overrideValue(true)
{}

ScreenLayoutManager& ScreenLayoutManager::instance() {
    static ScreenLayoutManager manager;
    return manager;
}

void ScreenLayoutManager::detectScreens() {
    if (m_overrideActive) return;
    m_singleMonitor = (QGuiApplication::screens().count() == 1);
}

void ScreenLayoutManager::overrideDualMonitor(bool overrideFlag) {
    m_overrideActive = true;
    m_overrideValue = overrideFlag;
    m_dualMonitor = overrideFlag;
}

bool ScreenLayoutManager::isSingleMonitor() const {
    // this will be true for a single monitor, and when 'dual monitor' is being overridden
    return m_singleMonitor;

}



