#pragma once

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>

// removed after V008
class ProgressBarWidget : public QWidget {
    Q_OBJECT

public:
    explicit ProgressBarWidget(QWidget *parent = nullptr);

    QSlider *progressSlider() const;
    QLabel *elapsedLabel() const;
    QLabel *durationLabel() const;

signals:
    void sliderMoved(qint64 newPosition);
    void sliderReleased();

public slots:
    void setPosition(qint64 posMs);
    void setDuration(qint64 durMs);
    void setRange(int min, int max);

private:
    QSlider *m_progressSlider;
    QLabel *m_elapsedLabel;
    QLabel *m_durationLabel;

};
