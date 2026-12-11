#include "spinner.h"
#include <QDebug>
#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QPaintEvent>
#include <QPainter>
#include <QPropertyAnimation>

SpinnerWidget::SpinnerWidget(QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(96, 96);

    m_opacity = new QGraphicsOpacityEffect(this);
    setGraphicsEffect(m_opacity);
    m_opacity->setOpacity(0.0);

    m_spinAnim = new QPropertyAnimation(this, "angle", this);
    m_spinAnim->setStartValue(0);
    m_spinAnim->setEndValue(360);
    m_spinAnim->setDuration(1200);
    m_spinAnim->setLoopCount(-1);
    m_spinAnim->setEasingCurve(QEasingCurve::Linear);

    qDebug() << "[CREATE] SpinnerWidget";
}

void SpinnerWidget::setAngle(int a)
{
    m_angle = a;
    update();
}

void SpinnerWidget::setSpinColor(const QColor &c)
{
    m_spinColor = c;
    update();
}

void SpinnerWidget::startSpin()
{
    m_spinAnim->start();
    qDebug() << "[SPIN] start (angle 0->360, Linear, loop=-1)";
}

void SpinnerWidget::stopSpin()
{
    m_spinAnim->stop();
    qDebug() << "[SPIN] stop";
}

bool SpinnerWidget::spinning() const
{
    return m_spinAnim->state() == QAbstractAnimation::Running;
}

void SpinnerWidget::fadeIn(int ms)
{
    auto *a = new QPropertyAnimation(m_opacity, "opacity", this);
    a->setDuration(ms);
    a->setStartValue(m_opacity->opacity());
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::OutQuad);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void SpinnerWidget::fadeOut(int ms)
{
    auto *a = new QPropertyAnimation(m_opacity, "opacity", this);
    a->setDuration(ms);
    a->setStartValue(m_opacity->opacity());
    a->setEndValue(0.0);
    a->setEasingCurve(QEasingCurve::OutQuad);
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

void SpinnerWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.save();
    p.translate(rect().center());
    p.rotate(m_angle);

    const int radius = 34;
    const int dot = 8;

    for (int i = 0; i < 12; ++i) {
        p.save();
        p.rotate(i * 30);
        QColor c = m_spinColor;
        c.setAlpha(40 + (215 * i) / 11);
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(QRect(-dot / 2, -radius - dot / 2, dot, dot));
        p.restore();
    }
    p.restore();
}