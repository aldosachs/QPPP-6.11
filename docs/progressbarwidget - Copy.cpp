#include "progressbarwidget.h"
#include <QTime>

// removed after V008

ProgressBarWidget::ProgressBarWidget(QWidget *parent)
    : QWidget(parent)
{
    // Time slider + labels
    m_elapsedLabel = new QLabel("0:00", this);
    m_progressSlider = new QSlider(Qt::Horizontal, this);
    m_progressSlider->setRange(0, 1000);
    m_durationLabel = new QLabel("0:00", this);

    // styling
    m_elapsedLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_durationLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Layout for time controls
    QHBoxLayout *timeLayout = new QHBoxLayout;
    timeLayout->addWidget(m_elapsedLabel);
    timeLayout->addWidget(m_progressSlider, 1);
    timeLayout->addWidget(m_durationLabel);

    // Final layout
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(timeLayout, 5);
    mainLayout->setContentsMargins(10, 0, 10, 0);

    connect(m_progressSlider, &QSlider::sliderMoved, this, [=](int value) {
        emit sliderMoved(static_cast<qint64>(value));
    });
    connect(m_progressSlider, &QSlider::sliderReleased, this, [=]() {
        emit sliderReleased();
    });

    setLayout(mainLayout);
}

QSlider* ProgressBarWidget::progressSlider() const { return m_progressSlider; }
QLabel* ProgressBarWidget::elapsedLabel() const { return m_elapsedLabel; }
QLabel* ProgressBarWidget::durationLabel() const { return m_durationLabel; }

void ProgressBarWidget::setPosition(qint64 posMs) {
    if (m_progressSlider->isSliderDown()) return;
    const qint64 maxValue = static_cast<qint64>(m_progressSlider->maximum());
    posMs = qBound<qint64>(0, posMs, maxValue);
    m_progressSlider->setValue((posMs * 1000) / qMax(qint64(1), m_progressSlider->maximum()));
    m_elapsedLabel->setText(QTime(0, 0).addMSecs(int(posMs)).toString("m:ss"));
}

void ProgressBarWidget::setDuration(qint64 durMs) {
    m_durationLabel->setText(QTime(0, 0).addMSecs(int(durMs)).toString("m:ss"));
}

void ProgressBarWidget::setRange(int min, int max) {
    m_progressSlider->setRange(min, max);
}
