#include "mainwindow.h"
#include "spinner.h"
#include "overlays.h"

#include <QComboBox>
#include <QDebug>
#include <QEasingCurve>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QParallelAnimationGroup>
#include <QPauseAnimation>
#include <QPlainTextEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QSequentialAnimationGroup>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("AnimationDemo — QPropertyAnimation"));
    resize(900, 620);

    setupUi();

    // Спиннер стартует невидимым (opacity 0) — покажем при первом toggle.
    m_spinner->move((m_stage->width() - m_spinner->width()) / 2,
                    (m_stage->height() - m_spinner->height()) / 2);

    log(QStringLiteral("Готово. Поле-проба справа показывает, что GUI не "
                       "блокируется во время анимаций."));
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    // ---------- Сцена (левая часть) ----------
    m_stage = new QFrame(this);
    m_stage->setFrameShape(QFrame::StyledPanel);
    m_stage->setStyleSheet(
        "QFrame { background: #eef3f7; border: 1px solid #c7d4df; }");

    m_demoBox = new QWidget(m_stage);
    m_demoBox->setFixedSize(90, 90);
    m_demoBox->setStyleSheet(
        "background: #e67e22; border-radius: 8px;");
    m_demoBox->move(20, 20);

    m_spinner = new SpinnerWidget(m_stage);
    m_note = new NotificationWidget(m_stage);

    // ---------- Панель управления (правая часть) ----------
    auto *panel = new QVBoxLayout;
    panel->setSpacing(8);

    auto *title = new QLabel(QStringLiteral("Управление анимациями"), this);
    QFont f = title->font();
    f.setBold(true);
    title->setFont(f);
    panel->addWidget(title);

    auto *easingRow = new QHBoxLayout;
    easingRow->addWidget(new QLabel(QStringLiteral("Кривая:"), this));
    m_easingCombo = new QComboBox(this);
    m_easingCombo->addItems({
        "Linear", "InOutQuad", "InOutCubic",
        "OutCubic", "OutBounce", "OutElastic"
    });
    m_easingCombo->setCurrentText("InOutQuad");
    easingRow->addWidget(m_easingCombo, 1);
    panel->addLayout(easingRow);

    m_spinBtn   = new QPushButton(QStringLiteral("Спиннер: старт/стоп"), this);
    m_colorBtn  = new QPushButton(QStringLiteral("Анимировать цвет"), this);
    m_geomBtn   = new QPushButton(QStringLiteral("Анимация geometry"), this);
    m_groupBtn  = new QPushButton(QStringLiteral("Группы (parallel+seq)"), this);
    m_dialogBtn = new QPushButton(QStringLiteral("Fade-диалог"), this);
    m_noteBtn   = new QPushButton(QStringLiteral("Уведомление"), this);

    panel->addWidget(m_spinBtn);
    panel->addWidget(m_colorBtn);
    panel->addWidget(m_geomBtn);
    panel->addWidget(m_groupBtn);
    panel->addWidget(m_dialogBtn);
    panel->addWidget(m_noteBtn);

    panel->addSpacing(8);
    panel->addWidget(new QLabel(
        QStringLiteral("Поле-проба (печатай во время анимации):"), this));
    m_probeEdit = new QLineEdit(this);
    m_probeEdit->setPlaceholderText(QStringLiteral("Печатайте здесь…"));
    panel->addWidget(m_probeEdit);

    panel->addWidget(new QLabel(QStringLiteral("Лог:"), this));
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    m_log->setMinimumHeight(120);
    panel->addWidget(m_log, 1);

    m_status = new QLabel(QStringLiteral("Статус: ожидание"), this);
    panel->addWidget(m_status);

    // ---------- Компоновка окна ----------
    auto *root = new QHBoxLayout(this);
    root->addWidget(m_stage, 3);

    auto *panelWrap = new QWidget(this);
    panelWrap->setLayout(panel);
    panelWrap->setFixedWidth(320);
    root->addWidget(panelWrap, 1);

    // ---------- Сигналы ----------
    connect(m_spinBtn,   &QPushButton::clicked, this, &MainWindow::toggleSpinner);
    connect(m_colorBtn,  &QPushButton::clicked, this, &MainWindow::animateSpinColor);
    connect(m_geomBtn,   &QPushButton::clicked, this, &MainWindow::animateGeometry);
    connect(m_groupBtn,  &QPushButton::clicked, this, &MainWindow::runGroupDemo);
    connect(m_dialogBtn, &QPushButton::clicked, this, &MainWindow::showDialog);
    connect(m_noteBtn,   &QPushButton::clicked, this, &MainWindow::showNotification);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_spinner && m_stage) {
        m_spinner->move((m_stage->width() - m_spinner->width()) / 2,
                        (m_stage->height() - m_spinner->height()) / 2);
    }
}

QEasingCurve MainWindow::selectedEasing() const
{
    const QString name = m_easingCombo->currentText();
    if (name == "Linear")      return QEasingCurve(QEasingCurve::Linear);
    if (name == "InOutQuad")   return QEasingCurve(QEasingCurve::InOutQuad);
    if (name == "InOutCubic")  return QEasingCurve(QEasingCurve::InOutCubic);
    if (name == "OutCubic")    return QEasingCurve(QEasingCurve::OutCubic);
    if (name == "OutBounce")   return QEasingCurve(QEasingCurve::OutBounce);
    if (name == "OutElastic")  return QEasingCurve(QEasingCurve::OutElastic);
    return QEasingCurve(QEasingCurve::Linear);
}

void MainWindow::log(const QString &line)
{
    m_log->appendPlainText(line);
    qDebug().noquote() << line;
}

// ---------- Слоты ----------

void MainWindow::toggleSpinner()
{
    if (m_spinner->spinning()) {
        m_spinner->stopSpin();
        m_spinner->fadeOut(300);
        m_status->setText(QStringLiteral("Статус: спиннер остановлен"));
        log(QStringLiteral("Спиннер остановлен (fade out)"));
    } else {
        m_spinner->fadeIn(300);
        m_spinner->startSpin();
        m_status->setText(QStringLiteral("Статус: спиннер вращается"));
        log(QStringLiteral("Спиннер запущен (fade in + spin)"));
    }
}

void MainWindow::animateSpinColor()
{
    // Анимируем кастомное свойство spinColor (QColor умеет интерполироваться).
    static const QList<QColor> palette = {
        QColor("#3498db"), QColor("#e74c3c"), QColor("#2ecc71"),
        QColor("#f1c40f"), QColor("#9b59b6")
    };
    static int idx = 0;
    idx = (idx + 1) % palette.size();

    auto *a = new QPropertyAnimation(m_spinner, "spinColor", this);
    a->setDuration(600);
    a->setStartValue(m_spinner->spinColor());
    a->setEndValue(palette.at(idx));
    a->setEasingCurve(selectedEasing());
    a->start(QAbstractAnimation::DeleteWhenStopped);

    log(QStringLiteral("Анимация spinColor -> %1 (кривая: %2)")
            .arg(palette.at(idx).name(), m_easingCombo->currentText()));
}

void MainWindow::animateGeometry()
{
    // Двигаем демо-бокс по «диагонали» сцены туда-обратно.
    const QRect stageRect = m_stage->rect();
    const QRect start = m_demoBox->geometry();
    const QPoint dest(stageRect.width() - m_demoBox->width() - 20,
                      stageRect.height() - m_demoBox->height() - 20);
    const QRect end(dest, m_demoBox->size());

    auto *a = new QPropertyAnimation(m_demoBox, "geometry", this);
    a->setDuration(900);
    a->setStartValue(start);
    a->setEndValue(end);
    a->setEasingCurve(selectedEasing());
    a->start(QAbstractAnimation::DeleteWhenStopped);

    log(QStringLiteral("Анимация geometry (кривая: %1)")
            .arg(m_easingCombo->currentText()));
}

void MainWindow::runGroupDemo()
{
    // sequential( parallel(pos+size), pause, parallel(обратно) )
    const QRect stageRect = m_stage->rect();
    const QRect start = m_demoBox->geometry();

    const QPoint targetPos(stageRect.width() - m_demoBox->width() - 20, 20);
    const QSize  targetSize(140, 140);
    const QRect  target(targetPos, targetSize);

    auto *seq = new QSequentialAnimationGroup(this);

    // 1. Параллельно: позиция + размер.
    auto *par1 = new QParallelAnimationGroup;

    auto *posAnim = new QPropertyAnimation(m_demoBox, "pos");
    posAnim->setDuration(700);
    posAnim->setStartValue(start.topLeft());
    posAnim->setEndValue(targetPos);
    posAnim->setEasingCurve(QEasingCurve::InOutQuad);

    auto *sizeAnim = new QPropertyAnimation(m_demoBox, "size");
    sizeAnim->setDuration(700);
    sizeAnim->setStartValue(start.size());
    sizeAnim->setEndValue(targetSize);
    sizeAnim->setEasingCurve(QEasingCurve::OutCubic);

    par1->addAnimation(posAnim);
    par1->addAnimation(sizeAnim);

    // 2. Пауза.
    auto *pause = new QPauseAnimation(500);

    // 3. Параллельно обратно.
    auto *par2 = new QParallelAnimationGroup;

    auto *posBack = new QPropertyAnimation(m_demoBox, "pos");
    posBack->setDuration(700);
    posBack->setStartValue(targetPos);
    posBack->setEndValue(start.topLeft());
    posBack->setEasingCurve(QEasingCurve::InOutQuad);

    auto *sizeBack = new QPropertyAnimation(m_demoBox, "size");
    sizeBack->setDuration(700);
    sizeBack->setStartValue(targetSize);
    sizeBack->setEndValue(start.size());
    sizeBack->setEasingCurve(QEasingCurve::InOutQuad);

    par2->addAnimation(posBack);
    par2->addAnimation(sizeBack);

    seq->addAnimation(par1);
    seq->addAnimation(pause);
    seq->addAnimation(par2);

    connect(seq, &QSequentialAnimationGroup::finished, this, [this] {
        log(QStringLiteral("Групповая анимация завершена"));
        m_status->setText(QStringLiteral("Статус: группа отработала"));
    });

    seq->start(QAbstractAnimation::DeleteWhenStopped);

    log(QStringLiteral("Группа: parallel(pos+size) → pause(500) → parallel(назад)"));
}

void MainWindow::showDialog()
{
    if (!m_dialog)
        m_dialog = new FadeDialog(this);
    m_dialog->showAnimated();
    log(QStringLiteral("FadeDialog показан (windowOpacity 0->1)"));
}

void MainWindow::showNotification()
{
    m_note->showAnimated(
        QStringLiteral("Анимация свойства работает без блокировки GUI."));
    log(QStringLiteral("Уведомление: slide → pause → fade"));
}