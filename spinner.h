#ifndef SPINNER_H
#define SPINNER_H

#include <QColor>
#include <QWidget>

class QPropertyAnimation;
class QGraphicsOpacityEffect;

class SpinnerWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int angle READ angle WRITE setAngle)
    Q_PROPERTY(QColor spinColor READ spinColor WRITE setSpinColor)

public:
    explicit SpinnerWidget(QWidget *parent = nullptr);

    int angle() const { return m_angle; }
    void setAngle(int a);

    QColor spinColor() const { return m_spinColor; }
    void setSpinColor(const QColor &c);

    void startSpin();
    void stopSpin();
    bool spinning() const;

    void fadeIn(int ms = 300);
    void fadeOut(int ms = 300);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_angle = 0;
    QColor m_spinColor = QColor("#3498db");
    QPropertyAnimation *m_spinAnim = nullptr;
    QGraphicsOpacityEffect *m_opacity = nullptr;
};

#endif // SPINNER_H