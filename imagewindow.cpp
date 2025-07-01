#include "imagewindow.h"
#include "screenlayoutmanager.h" // Your ScreenLayoutManager
#include <QVBoxLayout>
#include <QWidget>
#include <QDebug>
#include <QResizeEvent>
#include <QScreen>
#include <QApplication> // For QApplication::primaryScreen()
#include <QTimer>         // For singleShot to defer initial scaling
#include <QFileInfo>      // For QFileInfo to get file name
#include <QGuiApplication> // For QGuiApplication::screens()

ImageWindow::ImageWindow(const QString &imagePath, QWidget *parent)
    : QMainWindow(parent),
    m_imagePath(imagePath),
    m_initialGeometryApplied(false)
{
//    QString currentTitle = windowTitle();
    // no need to reload image if it's already displayed...
    if (windowTitle() == QFileInfo(imagePath).fileName()){
        qDebug () << "Imagewindow::21 " << windowTitle() + " - " + QFileInfo(imagePath).fileName();
        qDebug () << "Imagewindow::22 🚀🚀 image is already set: " + QFileInfo(imagePath).fileName();
        return;
    }

    setWindowTitle("Image Viewer - " + QFileInfo(imagePath).fileName());

    setMinimumSize(720, 1000);

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(false);
    m_scrollArea->setAlignment(Qt::AlignCenter);

    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_scrollArea->setWidget(m_imageLabel);
    layout->addWidget(m_scrollArea);

    setCentralWidget(centralWidget);

    if (!setImage(imagePath)) {
        qWarning() << "[ImageWindow] Failed to load initial image in constructor:" << imagePath;
        m_imageLabel->setText("Failed to load image.");
    }

    if (!m_originalPixmap.isNull() && !m_initialGeometryApplied) {
        applyOptimalWindowGeometry();
        m_initialGeometryApplied = true;
    }

    // QTimer::singleShot for the very first image scaling...
    QTimer::singleShot(0, this, &ImageWindow::scaleImage);

    // The resizeEvent will handle all subsequent scaling after the window is shown and resized.
}


/*
ImageWindow::ImageWindow(const QString &imagePath, QWidget *parent)
    : QMainWindow(parent),
    m_imagePath(imagePath),
    m_initialGeometryApplied(false) // Initialize the flag
{
    setWindowTitle("Image Viewer - " + QFileInfo(imagePath).fileName());
    // setMinimumSize(720, 1000); // You might consider removing this if applyOptimalWindowGeometry will always size it appropriately.
    // Keeping it for now if you want a base minimum.

    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0);

    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(false);
    m_scrollArea->setAlignment(Qt::AlignCenter);

    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_scrollArea->setWidget(m_imageLabel);
    layout->addWidget(m_scrollArea);

    setCentralWidget(centralWidget);

    // 1. Load the initial image data synchronously.
    if (!setImage(imagePath)) {
        qWarning() << "[ImageWindow] Failed to load initial image in constructor:" << imagePath;
        m_imageLabel->setText("Failed to load image.");
    }

    // 2. Immediately apply the optimal geometry based on the loaded image.
    // This happens synchronously DURING construction, BEFORE the window is shown.
    if (!m_originalPixmap.isNull() && !m_initialGeometryApplied) { // Ensure flag is checked
        applyOptimalWindowGeometry();
        m_initialGeometryApplied = true;
    }

    // 3. Defer the *initial scaling* to ensure the viewport is stable.
    // Connect to the QScrollArea's `resized` signal to trigger scaling reliably
    // after its viewport has settled due to geometry changes.
    // This replaces the QTimer::singleShot for scaleImage.
    connect(m_scrollArea->viewport(), &QWidget::resized, this, &ImageWindow::scaleImage, Qt::QueuedConnection);

    // After connecting, manually trigger scaleImage once immediately if window is already sized.
    // This is useful if no resize event happens or if the window is shown directly.
    // The QueuedConnection above will catch subsequent resizes.
    scaleImage(); // Perform an initial scale based on current (might be default) geometry.
} */

/* ImageWindow::ImageWindow(const QString &imagePath, QWidget *parent)
    : QMainWindow(parent),
    m_imagePath(imagePath),
    m_initialGeometryApplied(false) // Initialize the flag
{
    // Set window title, including the image file name for better identification
    setWindowTitle("Image Viewer - " + QFileInfo(imagePath).fileName());
    setMinimumSize(720, 1000); // Consider if these minimums are always appropriate

    // Setup central widget and layout
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0); // No wasted space around the scroll area

    // Setup scroll area
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(false);    // IMPORTANT: QLabel manages its own size, scroll area handles overflow
    m_scrollArea->setAlignment(Qt::AlignCenter); // Center the image within the scroll area's viewport

    // Setup image label
    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter); // Center the pixmap within the label
    m_scrollArea->setWidget(m_imageLabel);       // Place label inside scroll area
    layout->addWidget(m_scrollArea);

    setCentralWidget(centralWidget);

    // Load the initial image. This must happen before applyOptimalWindowGeometry().
    if (!setImage(imagePath)) {
        qWarning() << "[ImageWindow] Failed to load initial image in constructor:" << imagePath;
        m_imageLabel->setText("Failed to load image."); // Display error text
    }

    // Defer the initial scaling and geometry adjustment slightly.
    // This is crucial to ensure the window's internal layout is stable
    // before calculating optimal geometry and scaling the image.
    QTimer::singleShot(0, this, [this]() {
        if (!m_initialGeometryApplied) { // Ensure this only runs once for initial setup
            applyOptimalWindowGeometry();
            m_initialGeometryApplied = true;
        }
        scaleImage(); // Always scale after geometry is set
    });
} */

// Function to load and display a new image.
// This function does NOT adjust the window's geometry.
// It assumes the window's geometry is already set (either initially or by user).
bool ImageWindow::setImage(const QString &imagePath) {
    // Optimization: If the path is the same and pixmap is already loaded, just re-scale
    if (m_imagePath == imagePath && !m_originalPixmap.isNull()) {
        qDebug() << "[ImageWindow] Image already loaded at path:" << imagePath << ". Re-scaling.";
        scaleImage(); // Just re-scale in case the window size changed externally
        return true;
    }

    m_imagePath = imagePath; // Update the stored image path
    m_originalPixmap = QPixmap(m_imagePath); // Load the new image into m_originalPixmap

    if (m_originalPixmap.isNull()) {
        qWarning() << "[ImageWindow] Failed to load image:" << m_imagePath;
        m_imageLabel->clear(); // Clear the label if image failed to load
        return false;
    }
    qDebug() << "[ImageWindow] Image loaded successfully, original size:" << m_originalPixmap.size();

    // After loading the new image, scale it to fit the current window/scroll area.
    scaleImage();
    return true;
}

// Helper to calculate and apply the optimal window geometry.
// This function encapsulates your "clever layout" logic.
void ImageWindow::applyOptimalWindowGeometry() {
    if (m_originalPixmap.isNull()) {
        qWarning() << "[ImageWindow] Cannot apply optimal geometry: No image loaded.";
        return;
    }

    QSize imageSize = m_originalPixmap.size();
    QScreen *primaryScreen = QGuiApplication::primaryScreen();
    if (!primaryScreen) {
        qWarning() << "[ImageWindow] Could not get primary screen for geometry adjustment.";
        // Fallback: If no screen, default to a sensible size without specific placement
        resize(qMin(1280, imageSize.width()), qMin(900, imageSize.height()));
        return;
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
        qDebug() << "[ImageWindow] Image is Landscape. Applying landscape window geometry.";
        // Set window to 95% of screen's available width/height
        windowWidth = static_cast<int>(0.95 * screenWidth);
        windowHeight = static_cast<int>(0.95 * screenHeight);

        // Adjust dimensions to maintain aspect ratio of the image
        QSize scaledImageSize = imageSize.scaled(windowWidth, windowHeight, Qt::KeepAspectRatio);
        windowWidth = scaledImageSize.width();
        windowHeight = scaledImageSize.height();

        auto& imglayoutManager = ScreenLayoutManager::instance(); // Get your singleton instance
#if defined(DEVELOPMENT_TESTING)
        imglayoutManager.overrideDualMonitor(false); // Simulate a monitor number for testing
#else
        imglayoutManager.detectScreens(); // Detect actual screen setup
#endif

        if (imglayoutManager.isSingleMonitor()) {
            // Set up layout for single monitor (example coordinates)
            windowX = (screenWidth - windowWidth) / 2; // Center horizontally
            windowY = (screenHeight - windowHeight) / 2; // Center vertically
            qDebug() << "[ImageWindow] Single monitor detected. Centering window.";
        } else {
            // Configure for screen 1 in dual-monitor layout (example coordinates for left screen)
            // Assuming primary screen is the left one for typical dual setup
            windowX = 5;
            windowY = 35;
            qDebug() << "[ImageWindow] Dual monitor detected. Placing on primary screen (left).";
        }

    } else {
        // Portrait image (or square, handled as portrait for this logic)
        qDebug() << "[ImageWindow] Image is Portrait (or Square). Applying portrait window geometry.";
        // Use geometry approx. [930,35, width set by aspect ratio after height is calculated, 0.9*available height]
        windowY = 35;
        windowHeight = static_cast<int>(0.975 * screenHeight);

        // Calculate width based on aspect ratio after height is calculated
        QSize scaledImageSize = imageSize.scaled(QWIDGETSIZE_MAX, windowHeight, Qt::KeepAspectRatio);
        windowWidth = scaledImageSize.width();

        // Position at a specific X coordinate for portrait on a dual monitor setup (e.g., right monitor)
        // This might need refinement based on your exact dual-monitor layout
        windowX = availableGeometry.x() + screenWidth - windowWidth - 50; // Place on the right side of the primary screen, or if it's dual, try second screen.
        // This logic assumes `availableGeometry.x()` is 0 for the primary screen.
        // For a truly second screen placement, you'd need QGuiApplication::screens()[1]->geometry().x()
        // If you want to place it specifically on the *second* monitor, you'd need to check
        // if QGuiApplication::screens().count() > 1 and then use QGuiApplication::screens()[1]->geometry().x()
        // For simplicity, let's just make sure it stays within the current primary screen for now
        // if (ScreenLayoutManager::instance().isDualMonitor() && QGuiApplication::screens().count() > 1) {
        //     windowX = QGuiApplication::screens()[1]->geometry().x() + (QGuiApplication::screens()[1]->geometry().width() - windowWidth) / 2;
        //     windowY = QGuiApplication::screens()[1]->geometry().y() + 35;
        // } else {
        //     windowX = (screenWidth - windowWidth) / 2; // Default to center if single monitor
        // }
        qDebug() << "[ImageWindow] Attempting to place portrait image at X:" << windowX;
    }

    // Ensure scaling doesn't push parts off-screen
    // These checks ensure the calculated window won't extend beyond the primary screen's available area.
    if (windowX < availableGeometry.x()) windowX = availableGeometry.x();
    if (windowY < availableGeometry.y()) windowY = availableGeometry.y();
    if (windowX + windowWidth > availableGeometry.x() + screenWidth) {
        windowWidth = (availableGeometry.x() + screenWidth) - windowX;
    }
    if (windowY + windowHeight > availableGeometry.y() + screenHeight) {
        windowHeight = (availableGeometry.y() + screenHeight) - windowY;
    }

    // Apply the calculated window geometry
    setGeometry(windowX, windowY, windowWidth, windowHeight);
    qDebug() << "[ImageWindow] Window geometry set to:" << windowX << "," << windowY << "," << windowWidth << "," << windowHeight;
}


// This function is now the single point for displaying the scaled image.
void ImageWindow::scaleImage() {
    if (m_originalPixmap.isNull()) {
        m_imageLabel->clear(); // Clear the label if no image is loaded
        return;
    }

    // Get the size of the scroll area's viewport (the visible content area)
    QSize viewportSize = m_scrollArea->viewport()->size();

    // Fallback for when viewport size might not be fully determined yet (e.g., early in construction)
    // We deduct some margin to account for potential scrollbars or window borders/frames.
    if (viewportSize.width() <= 0 || viewportSize.height() <= 0) {
        viewportSize = this->size() - QSize(20, 20); // Fallback to window size minus typical margins
        if (viewportSize.width() <= 0 || viewportSize.height() <= 0) {
            qDebug() << "[ImageWindow] Invalid viewport or window size for scaling. Skipping scale.";
            return; // Cannot scale with invalid target size
        }
    }

    // Scale the original pixmap to fit the viewport, maintaining aspect ratio.
    QPixmap scaledPixmap = m_originalPixmap.scaled(viewportSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    // Set the scaled pixmap to the label
    m_imageLabel->setPixmap(scaledPixmap);

    // IMPORTANT: Resize the QLabel itself to match the scaled pixmap's size.
    // This is crucial because m_scrollArea->setWidgetResizable(false) means
    // the label will not automatically fill the scroll area, but will take its
    // preferred size (which is the size of its pixmap).
    m_imageLabel->resize(scaledPixmap.size());

    qDebug() << "[ImageWindow] Image scaled to viewport size:" << scaledPixmap.size();
}

// This event is triggered whenever the window is resized.
void ImageWindow::resizeEvent(QResizeEvent *event) {
    // Always call the base class implementation first.
    QMainWindow::resizeEvent(event);

    // Re-scale the image to fit the new window size.
    // This makes the image responsive to window resizing.
    scaleImage();
}
