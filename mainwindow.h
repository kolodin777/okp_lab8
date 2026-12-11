#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QEasingCurve>

class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;
class QHBoxLayout;
class SpinnerWidget;
class NotificationWidget;
class FadeDialog;

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void toggleSpinner();
    void animateSpinColor();
    void animateGeometry();
    void runGroupDemo();
    void showDialog();
    void showNotification();

private:
    void setupUi();
    void log(const QString &line);
    QEasingCurve selectedEasing() const;

    QFrame *m_stage = nullptr;
    QWidget *m_demoBox = nullptr;
    SpinnerWidget *m_spinner = nullptr;
    NotificationWidget *m_note = nullptr;
    FadeDialog *m_dialog = nullptr;

    QComboBox *m_easingCombo = nullptr;
    QLineEdit *m_probeEdit = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QLabel *m_status = nullptr;

    QPushButton *m_spinBtn = nullptr;
    QPushButton *m_colorBtn = nullptr;
    QPushButton *m_geomBtn = nullptr;
    QPushButton *m_groupBtn = nullptr;
    QPushButton *m_dialogBtn = nullptr;
    QPushButton *m_noteBtn = nullptr;
};

#endif // MAINWINDOW_H