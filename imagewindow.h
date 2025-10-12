#ifndef IMAGEWINDOW_H
#define IMAGEWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QString>
#include <QScrollArea>
#include <QPixmap>

class ImageWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit ImageWindow(const QString &imagePath, QWidget *parent = nullptr);

    bool setImage(const QString &imagePath);

    // ✨ NEW PUBLIC GETTER ✨
    QString imagePath() const { return m_imagePath; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void applyOptimalWindowGeometry();
    void scaleImage();

    QString m_imagePath;
    QLabel *m_imageLabel;
    QScrollArea *m_scrollArea;
    QPixmap m_originalPixmap;
    bool m_initialGeometryApplied;
    bool i_singleMonitor;
};

#endif // IMAGEWINDOW_H
