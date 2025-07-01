#include "imagewindow.h"
#include "screenlayoutmanager.h"
#include <QVBoxLayout>
#include <QWidget>
#include <QLabel>
#include <QPixmap>
#include <QDebug>
#include <QScrollArea>
#include <QResizeEvent>
#include <QScreen>
#include <QApplication>
#include <QTimer>

ImageWindow::ImageWindow(const QString &imagePath, QWidget *parent) : QMainWindow(parent), m_imagePath(imagePath) {

    setWindowTitle("Image Viewer" + imagePath);
    setMinimumSize(720, 1000);

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);

    layout->setContentsMargins(0, 0, 0, 0); // don't allow wasted space

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(false);     // Allow scrollbars for large images
    m_scrollArea->setAlignment(Qt::AlignCenter); // Center the content in the scroll area
    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_scrollArea->setWidget(m_imageLabel);
    layout->addWidget(m_scrollArea);

    setCentralWidget(centralWidget);

    QPixmap pixmap(m_imagePath);
    if (pixmap.isNull()) {
        qWarning() << "[ImageWindow] Failed to load image:" << m_imagePath;
        return;
    }

    m_originalPixmap = pixmap; // Store the original for resizing
    qDebug() << "[ImageWindow] Original image size:" << m_originalPixmap.size();

    // Set initial window size (50% of screen)
    QScreen *screen = QApplication::primaryScreen();
    QSize screenSize = screen->availableGeometry().size();
    int defaultWidth = screenSize.width() * 0.5;
    int defaultHeight = screenSize.height() * 0.5;
    resize(defaultWidth, defaultHeight);
    qDebug() << "[ImageWindow] Window size set to:" << size();

    // Defer scaling until the window is fully laid out
    QTimer::singleShot(0, this, [this]() {
        scaleImage();
    });
}

bool ImageWindow::loadImage() {
    m_pixmap = QPixmap(m_imagePath);
    if (m_pixmap.isNull()) {
        qWarning() << "[ImageWindow] Failed to load image:" << m_imagePath;
        return false;
    }
    qDebug() << "[ImageWindow] Original image size:" << m_pixmap.size();

    QSize imageSize = m_pixmap.size();
    QScreen *primaryScreen = QGuiApplication::primaryScreen();
    if (!primaryScreen) {
        qWarning() << "[ImageWindow] Could not get primary screen.";
        return false; // Or handle error appropriately
    }

    // Use availableGeometry() to get the screen area not occupied by taskbars, etc.
    QRect availableGeometry = primaryScreen->availableGeometry();
    int screenWidth = availableGeometry.width();
    int screenHeight = availableGeometry.height();

    int windowX = 0;
    int windowY = 0;
    int windowWidth = 0;
    int windowHeight = 0;

    // Determine if the image is landscape or portrait
    if (imageSize.width() > imageSize.height()) {
        // Landscape image
        qDebug() << "[ImageWindow] Image is Landscape.";
        // Set out image at 95% of the screen
        windowWidth = static_cast<int>(0.95 * screenWidth);
        windowHeight = static_cast<int>(0.95 * screenHeight);

        // Adjust dimensions to maintain aspect ratio of the image
        QSize scaledImageSize = imageSize.scaled(windowWidth, windowHeight, Qt::KeepAspectRatio);
        windowWidth = scaledImageSize.width();
        windowHeight = scaledImageSize.height();

        // set for testing in "screenlayoutmanager.h"...
        auto& imglayoutManager = ScreenLayoutManager::instance();

        #if defined(DEVELOPMENT_TESTING)
            imglayoutManager.overrideDualMonitor(false); // Simulate a monitor number
        #else
            imglayoutManager.detectScreens();
        #endif

        if (imglayoutManager.isSingleMonitor()) {
        // Set up layout for single monitor
            windowX = 150;
            windowY = 150;
        } else {
        // Configure for all of screen 1 in dual-monitor layout
            windowX = 5;
            windowY = 35;
        }

    } else {
        // Portrait image (or square, handled as portrait for this logic)
        qDebug() << "[ImageWindow] Image is Portrait (or Square).";
        // Use geometry approx. [930,35, width set by aspect ratio after height is calculated, 0.9*available height]
        windowY = 35;
        windowHeight = static_cast<int>(0.975 * screenHeight);

        // Calculate width based on aspect ratio after height is calculated
        QSize scaledImageSize = imageSize.scaled(QWIDGETSIZE_MAX, windowHeight, Qt::KeepAspectRatio);
        windowWidth = scaledImageSize.width();

        // Position at 930 or what ever works best...
        windowX = 1020;
    }

    // Ensure scaling doesn't push parts off-screen with smaller percentages.
    if (windowX + windowWidth > screenWidth) {
        windowWidth = screenWidth - windowX;
    }
    if (windowY + windowHeight > screenHeight) {
        windowHeight = screenHeight - windowY;
    }

    // Set the window geometry
    setGeometry(windowX, windowY, windowWidth, windowHeight);
    qDebug() << "[ImageWindow] Window geometry set to:" << windowX << "," << windowY << "," << windowWidth << "," << windowHeight;

    // This is important for the image to be displayed correctly within the new window size
    updateImageScaling();
    return true;
}

void ImageWindow::updateImageScaling() {
    if (m_pixmap.isNull()) return;

    // Get the original image size
    QSize imageSize = m_pixmap.size();

    // Use the full pixmap size and let scrollbars handle overflow
    m_imageLabel->setPixmap(m_pixmap);
    m_imageLabel->adjustSize();

    qDebug() << "[ImageWindow] Image set to original size:" << imageSize;
}

void ImageWindow::scaleImage() {
    if (m_originalPixmap.isNull()) return;

    // Use the scroll area's viewport size, adjusted for margins
    QSize targetSize = m_scrollArea->viewport()->size();
    // Account for scrollbars and margins
    targetSize -= QSize(20, 20); // Approximate scrollbar width/height
    if (targetSize.width() <= 0 || targetSize.height() <= 0) {
        targetSize = this->size() - QSize(40, 40); // Fallback to window size minus margins
    }

    QPixmap scaledPixmap = m_originalPixmap.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    m_imageLabel->setPixmap(scaledPixmap);
    m_imageLabel->resize(scaledPixmap.size()); // Adjust label to scaled size
    qDebug() << "[ImageWindow] Image scaled to:" << scaledPixmap.size();
}

void ImageWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    scaleImage();
}
