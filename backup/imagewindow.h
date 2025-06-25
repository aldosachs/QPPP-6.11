#ifndef IMAGEWINDOW_H
#define IMAGEWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QString>
#include <QScrollArea>

class ImageWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit ImageWindow(const QString &imagePath, QWidget *parent = nullptr);
    bool loadImage();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void updateImageScaling();
    QString m_imagePath;
    QLabel *m_imageLabel;
    QScrollArea *m_scrollArea;
    QPixmap m_pixmap;
    QPixmap m_originalPixmap;
    void scaleImage();
};

#endif // IMAGEWINDOW_H
