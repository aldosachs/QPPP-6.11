#ifndef UTILS_H
#define UTILS_H

#include <QString>
#include <QDir>

inline QString resolveAssetPath(const QString &relativePath) {
    QString base = "E:/Users/lgoff/AppData/Roaming/QPlayer"; // Hardcoded for testing
    return QDir(base).filePath(relativePath);
}

#endif // UTILS_H
