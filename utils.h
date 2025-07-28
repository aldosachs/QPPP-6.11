#ifndef UTILS_H
#define UTILS_H

#include <QString>
#include <QDir>


inline QString resolveAssetPath(const QString &relativePath) {
    QString base = "D:/Users/aldos/AppData/Roaming/QPlayer";
// Hardcoded for testing
//    QString base = "C:/Users/aldos/AppData/Roaming/QPlayer";
//    QString base = "E:/";
    return QDir(base).filePath(relativePath);
}

#endif // UTILS_H
