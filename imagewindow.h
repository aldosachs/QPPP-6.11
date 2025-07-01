#ifndef IMAGEWINDOW_H
#define IMAGEWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QString>
#include <QScrollArea>
#include <QPixmap> // Ensure QPixmap is included

class ImageWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit ImageWindow(const QString &imagePath, QWidget *parent = nullptr);

    // This function now primarily loads a new image and updates its display.
    // It does NOT set the window's initial geometry.
    bool setImage(const QString &imagePath);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    // Helper to calculate and apply the optimal window geometry based on image and screen layout.
    // This should ideally be called once during initial setup.
    void applyOptimalWindowGeometry();

    // Scales the m_originalPixmap to fit the current viewport size and updates m_imageLabel.
    void scaleImage();

    // Member variables
    QString m_imagePath;         // Path to the currently loaded image
    QLabel *m_imageLabel;        // The label displaying the image
    QScrollArea *m_scrollArea;   // Scroll area to contain the image label
    QPixmap m_originalPixmap;    // Stores the full-resolution image for scaling
    bool m_initialGeometryApplied; // Flag to ensure geometry is applied only once initially
};

#endif // IMAGEWINDOW_H
