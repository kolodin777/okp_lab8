#include "overlays.h"
#include <QDebug>
#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QPaintEvent>
#include <QPainter>
#include <QPauseAnimation>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSequentialAnimationGroup>
#include <QVBoxLayout>

// --- NotificationWidget ---

NotificationWidget::NotificationWidget(QWidget *parent)
    : QWidget(parent)
{
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(12, 10, 12, 10);

    m_label = new QLabel(this);
    m_label->setWordWrap(true);
    m_label->setFixedWidth(236);
    m_label->setStyleSheet(QStringLiteral("color: white;"));
    lay->addWidget(m_label);

    m_opacity = new QGraphicsOpacityEffect(this);
    setGraphicsEffect(m_opacity);
    m_opacity->setOpacity(0.0);

    m_group = new QSequentialAnimationGroup(this);
    connect(m_group, &QSequentialAnimationGroup::finished, this, [this] {
        hide();
        qDebug() << "[NOTIFY] группа завершена, уведомление скрыто";
    });

    qDebug() << "[CREATE] NotificationWidget";
}

void NotificationWidget::showAnimated(const QString &text,
                                      int slideMs, int holdMs, int fadeMs)
{
    if (!parentWidget())
        return;

    m_label->setText(text);

    const int h = m_label->sizeHint().height() + 20;
    setFixedSize(260, h);

    const QRect target(parentWidget()->width() - width() - 12, 12, width(), h);
    const QRect offscreen(parentWidget()->width(), 12, width(), h);

    setGeometry(offscreen);
    m_opacity->setOpacity(1.0);
    raise();
    show();

    m_group->clear();

    auto *slide = new QPropertyAnimation(this, "geometry");
    slide->setDuration(slideMs);
    slide->setStartValue(offscreen);
    slide->setEndValue(target);
    slide->setEasingCurve(QEasingCurve::OutCubic);

    auto *pause = new QPauseAnimation(holdMs);

    auto *fade = new QPropertyAnimation(m_opacity, "opacity");
    fade->setDuration(fadeMs);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InQuad);

    m_group->addAnimation(slide);
    m_group->addAnimation(pause);
    m_group->addAnimation(fade);
    m_group->start();

    qDebug() << "[NOTIFY] показ: slide" << slideMs
             << "mc, hold" << holdMs << "mc, fade" << fadeMs << "mc";
}

void NotificationWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(44, 62, 80, 235));
    p.drawRoundedRect(rect(), 10, 10);
}

// --- FadeDialog ---

FadeDialog::FadeDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Диалог с плавным появлением"));

    auto *lay = new QVBoxLayout(this);
    auto *label = new QLabel(
        QStringLiteral("Я появился через анимацию windowOpacity.\n"
                       "Нажми «Закрыть» — увидишь плавное исчезновение."),
        this);
    auto *ok = new QPushButton(QStringLiteral("Закрыть (fade out)"), this);

    lay->addWidget(label);
    lay->addWidget(ok);

    connect(ok, &QPushButton::clicked, this, &FadeDialog::fadeOutAndClose);

    qDebug() << "[CREATE] FadeDialog";
}

void FadeDialog::showAnimated()
{
    setWindowOpacity(0.0);
    show();

    auto *a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(400);
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    a->setEasingCurve(QEasingCurve::InOutQuad);
    a->start(QAbstractAnimation::DeleteWhenStopped);

    qDebug() << "[DIALOG] fade in (windowOpacity 0->1)";
}

void FadeDialog::fadeOutAndClose()
{
    auto *a = new QPropertyAnimation(this, "windowOpacity", this);
    a->setDuration(300);
    a->setStartValue(windowOpacity());
    a->setEndValue(0.0);
    a->setEasingCurve(QEasingCurve::OutQuad);
    connect(a, &QPropertyAnimation::finished, this, [this] {
        hide();
        setWindowOpacity(1.0);
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);

    qDebug() << "[DIALOG] fade out (windowOpacity ->0)";
}