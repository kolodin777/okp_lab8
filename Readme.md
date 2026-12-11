# Лабораторная работа №8 - Анимированный индикатор загрузки

## Цель работы

Освоить механизм анимации свойств в Qt через `QPropertyAnimation`: анимировать
свойства виджетов (размер, положение, прозрачность, цвет), использовать
`QEasingCurve` для плавности, объединять анимации в группы и создать кастомный
виджет-спиннер. Понять связь анимаций с системой свойств (`Q_PROPERTY`) и
причину неблокирующего характера анимаций.

---

## Что реализовано

Приложение **AnimationDemo**: сцена с демо-боксом и спиннером, панель
управления, поле-проба (доказывает отзывчивость GUI), лог.

| Кнопка | Действие |
|---|---|
| Спиннер: старт/стоп | `fadeIn`/`fadeOut` через `QGraphicsOpacityEffect` + бесконечное вращение `angle 0→360` |
| Анимировать цвет | анимация кастомного свойства `spinColor` |
| Анимация geometry | демо-бокс движется с выбранной `QEasingCurve` |
| Группы | `sequential( parallel(pos+size), pause, parallel(обратно) )` |
| Fade-диалог | появление/исчезновение через `windowOpacity` |
| Уведомление | выезд справа → пауза → fade → `hide()` |

Кривые в комбобоксе: `Linear`, `InOutQuad`, `InOutCubic`, `OutCubic`,
`OutBounce`, `OutElastic`.

### Структура

```
AnimationDemo.pro
main.cpp
spinner.h / spinner.cpp          # кастомный спиннер
overlays.h / overlays.cpp        # уведомление + fade-диалог
mainwindow.h / mainwindow.cpp    # сцена, панель, слоты
README.md
```

---

## Краткая теория

**QAbstractAnimation / QPropertyAnimation.** Все анимации Qt — наследники
`QAbstractAnimation` (состояния `Stopped/Paused/Running`, `duration()`,
`loopCount()` (`-1` — бесконечно), сигнал `finished()`). `QPropertyAnimation`
интерполирует именованное свойство объекта от `startValue` до `endValue` и на
каждом тике вызывает сеттер. Работает для типов, которые `QVariant` умеет
смешивать: `int`, `double`, `QRect`, `QPoint`, `QSize`, `QColor`.

**Q_PROPERTY и метаобъекты.** Анимация ищет свойство через
`target->metaObject()->property(...)`. Свойство видно метаобъекту, только если
объявлено `Q_PROPERTY` и класс содержит `Q_OBJECT` (макросы обрабатывает MOC).
Нужны READ и WRITE; `NOTIFY` опционален. Если свойства нет — в рантайме
предупреждение `QPropertyAnimation: You're trying to animate a non-existing
property`, анимация молча не работает (не ошибка сборки). Сеттер обязан звать
`update()`, иначе значение меняется, а виджет не перерисовывается.

**Стандартные свойства и прозрачность.** Анимируются `geometry`, `pos`, `size`,
`minimumSize`, `maximumSize`, `windowOpacity`. `windowOpacity` — только для
окон верхнего уровня. Для дочерних виджетов — `QGraphicsOpacityEffect` с
анимацией `"opacity"`.

**QEasingCurve.** Задаёт форму движения, не длительность: `Linear` (равномерно),
`InOutQuad`/`InOutCubic` (разгон-торможение), `OutBounce` (отскок),
`OutElastic` (упругость), `OutCubic` (быстрый выезд с доводкой).

**Группы.** `QParallelAnimationGroup` (одновременно), `QSequentialAnimationGroup`
(по очереди), `QPauseAnimation` (пауза). Группа владеет дочерними анимациями.

**Неблокирующий механизм.** Единый таймер `QUnifiedTimer` в цикле событий
~60 Гц продвигает активные анимации на тик, вызывает сеттеры, возвращает
управление. Между тиками поток свободен. Блокирующий `for + QThread::msleep`
наоборот замораживает GUI.

---

## Ключевые фрагменты кода

**Спиннер — свойства:**
```cpp
Q_OBJECT
Q_PROPERTY(int angle READ angle WRITE setAngle)
Q_PROPERTY(QColor spinColor READ spinColor WRITE setSpinColor)
...
void setAngle(int a) { m_angle = a; update(); }   // update() обязателен
```

**Бесконечное вращение:**
```cpp
m_spinAnim = new QPropertyAnimation(this, "angle", this);
m_spinAnim->setStartValue(0);
m_spinAnim->setEndValue(360);
m_spinAnim->setLoopCount(-1);
m_spinAnim->setEasingCurve(QEasingCurve::Linear);
```

**Прозрачность дочернего виджета (не windowOpacity):**
```cpp
m_opacity = new QGraphicsOpacityEffect(this);
setGraphicsEffect(m_opacity);
auto *a = new QPropertyAnimation(m_opacity, "opacity", this);
a->start(QAbstractAnimation::DeleteWhenStopped);
```

**Цепочка уведомления:**
```cpp
m_group->clear();
m_group->addAnimation(slide);   // geometry
m_group->addAnimation(new QPauseAnimation(holdMs));
m_group->addAnimation(fade);    // opacity эффекта
m_group->start();
connect(m_group, &QSequentialAnimationGroup::finished, this, [this]{ hide(); });
```

**Групповая анимация:**
```cpp
seq: [ parallel(pos+size) ] -> [ QPauseAnimation(500) ] -> [ parallel(обратно) ]
```

---

## Скриншоты

| Что | Файл |
|---|---|
| Главное окно, спиннер вращается | `docs/main.png` |
| OutBounce / OutElastic | `docs/easing.png` |
| Групповая анимация | `docs/group.png` |
| Fade-диалог | `docs/dialog.png` |
| Уведомление | `docs/notification.png` |

---

## Контрольные вопросы и ответы

**1. Что такое QPropertyAnimation и чем она отличается от QAbstractAnimation?**
`QAbstractAnimation` — базовый класс-машина состояний (Stopped/Paused/Running,
`duration`, `loopCount`, `finished()`). `QPropertyAnimation` — его специализация,
которая интерполирует значение именованного свойства объекта между
`startValue` и `endValue` и на каждом тике вызывает сеттер через метаобъект.

**2. Зачем нужно Q_PROPERTY для анимации?**
`QPropertyAnimation` ищет свойство по имени через `metaObject()->property(...)`.
В метаобъект свойство попадает только при объявлении макросом `Q_PROPERTY`
(обрабатывает MOC). Без него анимация не найдёт свойство и молча не будет
работать (рантайм-предупреждение).

**3. Обязателен ли Q_OBJECT в классе с анимируемым свойством?**
Да. Без `Q_OBJECT` MOC не обработает класс, `Q_PROPERTY` не зарегистрируется в
метаобъекте, и анимация не найдёт свойство. Это рантайм-проблема (предупреждение),
а не ошибка компиляции/линковки.

**4. Какие требования к анимируемому свойству?**
Наличие READ и WRITE (анимация пишет значение на каждом тике). `NOTIFY`
опционален (нужен для привязок, не для анимации). Сеттер обязан вызывать
`update()` (или эквивалент), иначе виджет не перерисуется.

**5. Почему у дочернего виджета не работает windowOpacity?**
`windowOpacity` — свойство окна верхнего уровня (`QDialog`, `QWindow`,
топ-левел `QWidget`). Для дочерних виджетов прозрачность делается через
`QGraphicsOpacityEffect` и анимацию его свойства `"opacity"`.

**6. Что задаёт QEasingCurve?**
Форму отображения «линейный прогресс времени → прогресс значения». Влияет на
характер движения (равномерно, разгон-торможение, отскок, упругость), но не на
длительность. Ставится через `setEasingCurve(...)`.

**7. Чем отличаются QParallelAnimationGroup и QSequentialAnimationGroup?**
`QParallel` запускает дочерние анимации одновременно, `QSequential` — по
очереди. Обе являются `QAbstractAnimation`, могут вкладываться друг в друга,
владеют добавленными анимациями (удаляют их с собой) и имеют сигнал `finished()`.

**8. Зачем нужен QPauseAnimation?**
Это «пустая» анимация-пауза заданной длительности. Используется как элемент
последовательности, чтобы сделать задержку между анимациями (например,
в уведомлении: выезд → пауза → fade).

**9. Что делает QAbstractAnimation::DeleteWhenStopped?**
Анимация удаляет себя автоматически после завершения. Применяется к
одноразовым анимациям, чтобы не управлять памятью вручную.

**10. Почему анимации не блокируют GUI-поток?**
Внутри каркаса работает единый таймер `QUnifiedTimer` в цикле событий: ~60 Гц
он продвигает активные анимации на тик, вызывает сеттеры (те планируют
`update()`), и возвращает управление циклу событий. Между тиками поток свободен
— обрабатываются клавиши, мышь, таймеры, сеть. Поэтому спиннер не мешает
печатать в поле рядом.

**11. Почему блокирующий цикл `for + QThread::msleep` — антипаттерн?**
Он занимает GUI-поток на всё время цикла: события не обрабатываются, окно не
перерисовывается и не отвечает. Анимация свойств, наоборот, меняет данные
маленькими порциями из цикла событий, не занимая поток.

**12. Какие типы можно анимировать через QPropertyAnimation?**
Любые, которые `QVariant` умеет смешивать: `int`, `double`, `QRect`, `QPoint`,
`QSize`, `QColor`, `QPointF` и т. п. Поэтому одним механизмом анимируются
геометрия, цвет и прозрачность.

**13. Что произойдёт, если в paintEvent поставить qDebug?**
`paintEvent` вызывается каждый кадр (и при каждом `update()` из сеттера), лог
затопит консоль и затормозит UI. Поэтому `qDebug` в `paintEvent` не ставят.

**14. Зачем перед пересборкой цепочки вызывать `m_group->clear()`?**
Группа владеет дочерними анимациями. Без `clear()` при повторном показе
уведомления старые анимации останутся и будут конфликтовать с новыми.

**15. Что будет, если в сеттере кастомного свойства забыть `update()`?**
Значение свойства будет меняться, а виджет не перерисуется — визуально
«ничего не происходит» (спиннер вращается в невидимом состоянии). Это одна из
самых частых ошибок в ЛР.

---

## Вывод

Освоен механизм анимации свойств Qt: `QPropertyAnimation` через метаобъектную
систему (`Q_PROPERTY` + `Q_OBJECT` + READ/WRITE + `update()` в сеттере),
`QEasingCurve` для формы движения, группы `QParallelAnimationGroup` /
`QSequentialAnimationGroup` / `QPauseAnimation`, различие `windowOpacity` и
`QGraphicsOpacityEffect`. Создан кастомный спиннер с двумя свойствами
(`angle`, `spinColor`), реализованы плавные появление/исчезновение диалога и
уведомления, групповая анимация и выбор кривой. Поле-проба подтверждает, что
анимации не блокируют GUI-поток: они продвигаются единым таймером в цикле
событий, а не занятым потоком.
