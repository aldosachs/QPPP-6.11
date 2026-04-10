// ScreenLayoutManager.h

#ifndef SCREENLAYOUTMANAGER_H
#define SCREENLAYOUTMANAGER_H

#include <QObject>
#include <QScreen>
#include <QGuiApplication>

#define DEVELOPMENT_TESTING false;  // simulate single monitor when more
                                    // than one monitors are present???

#define HARD_CODED_SINGLE_MONITOR false; // force single monitor mode

class ScreenLayoutManager : public QObject
{
    Q_OBJECT

public:
    static ScreenLayoutManager& instance();

    void detectScreens(); // Dynamic detection
    void overrideDualMonitor(bool overrideFlag); // Manual override

    bool isSingleMonitor() const;

private:
    explicit ScreenLayoutManager(QObject *parent = nullptr);
    ScreenLayoutManager(const ScreenLayoutManager&) = delete;
    ScreenLayoutManager& operator=(const ScreenLayoutManager&) = delete;

    bool m_dualMonitor;
    bool m_singleMonitor;
    bool m_overrideActive;
    bool m_overrideValue;
};

#endif // SCREENLAYOUTMANAGER_H
