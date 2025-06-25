#include "transportcontrolwidget.h"

TransportControlWidget::TransportControlWidget(QWidget *parent)
    : QWidget(parent)
{
    // Time slider + labels
    m_elapsedLabel = new QLabel("0:00", this);
    m_progressSlider = new QSlider(Qt::Horizontal, this);
    m_progressSlider->setRange(0, 1000);
    m_durationLabel = new QLabel("0:00", this);

    // Volume slider + labels
    m_volumeLabel = new QLabel("Vol", this);
    m_volumeMinLabel = new QLabel("0", this);
    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setRange(0, 10);
    m_volumeSlider->setValue(8);
    m_volumeMaxLabel = new QLabel("10", this);

    // Layout for time controls
    QHBoxLayout *timeLayout = new QHBoxLayout;
    timeLayout->addWidget(m_elapsedLabel);
    timeLayout->addWidget(m_progressSlider, 1);
    timeLayout->addWidget(m_durationLabel);

    // Layout for volume controls
    QHBoxLayout *volLayout = new QHBoxLayout;
    volLayout->setContentsMargins(15, 0, 0, 0);  // 15px gap from progress slider
    volLayout->addWidget(m_volumeLabel);
    volLayout->addWidget(m_volumeMinLabel);
    volLayout->addWidget(m_volumeSlider);
    volLayout->addWidget(m_volumeMaxLabel);

    // Final layout
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->addLayout(timeLayout, 5);
    mainLayout->addLayout(volLayout, 2);
    mainLayout->setContentsMargins(10, 0, 10, 0);
    setLayout(mainLayout);
}

QSlider* TransportControlWidget::progressSlider() const { return m_progressSlider; }
QSlider* TransportControlWidget::volumeSlider() const { return m_volumeSlider; }
QLabel* TransportControlWidget::elapsedLabel() const { return m_elapsedLabel; }
QLabel* TransportControlWidget::durationLabel() const { return m_durationLabel; }
