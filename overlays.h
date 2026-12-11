#ifndef OVERLAYS_H
#define OVERLAYS_H

#include <QDialog>
#include <QWidget>

class QLabel;
class QGraphicsOpacityEffect;
class QSequentialAnimationGroup;

class NotificationWidget : public QWidget
{
public:
    explicit NotificationWidget(QWidget *parent = nullptr);
    void showAnimated(const QString &text,
                      int slideMs = 400,
                      int holdMs = 1500,
                      int fadeMs = 350);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QLabel *m_label = nullptr;
    QGraphicsOpacityEffect *m_opacity = nullptr;
    QSequentialAnimationGroup *m_group = nullptr;
};

class FadeDialog : public QDialog
{
public:
    explicit FadeDialog(QWidget *parent = nullptr);
    void showAnimated();
    void fadeOutAndClose();
};

#endif // OVERLAYS_H