#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>

class TransportControlWidget : public QWidget {
    Q_OBJECT

public:
    explicit TransportControlWidget(QWidget *parent = nullptr);

    QSlider *progressSlider() const;
    QSlider *volumeSlider() const;
    QLabel *elapsedLabel() const;
    QLabel *durationLabel() const;

private:
    QSlider *m_progressSlider;
    QSlider *m_volumeSlider;
    QLabel *m_elapsedLabel;
    QLabel *m_durationLabel;
    QLabel *m_volumeLabel;
    QLabel *m_volumeMinLabel;
    QLabel *m_volumeMaxLabel;
};
