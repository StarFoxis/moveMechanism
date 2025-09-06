#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // Инициализация
    ui->plotWidget->scale(.55, .55);
    ui->plotWidget->setDrawMode(PlotWidget::LineMode);
    ui->plotWidget->setIntermediatePointsCount(ui->intermediateSpin->value());

    mainTimer = new QTimer(this);
    mainTimer->setInterval(50);

    initConnect();    
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::initConnect() {
    // Подключаем сигналы для прямой
    auto updateLine = [=]() {
        ui->plotWidget->setLinePoints(
            QPointF(ui->x1Spin->value(), ui->y1Spin->value()),
            QPointF(ui->x2Spin->value(), ui->y2Spin->value())
            );
    };
    updateLine();

    connect(ui->x1Spin, &QSpinBox::valueChanged, updateLine);
    connect(ui->y1Spin, &QSpinBox::valueChanged, updateLine);
    connect(ui->x2Spin, &QSpinBox::valueChanged, updateLine);
    connect(ui->y2Spin, &QSpinBox::valueChanged, updateLine);

    connect(ui->intermediateSpin, &QSpinBox::valueChanged, [=](int value) {
        ui->plotWidget->setIntermediatePointsCount(value);
    });

    connect(ui->animationButton, &QPushButton::clicked, [=]() {
        ui->plotWidget->setDrawMode(PlotWidget::LineMode);
        ui->plotWidget->toggleAnimation();
        ui->animationButton->setText(ui->plotWidget->animationInProgress() ? "Остановить анимацию" : "Запустить анимацию");
    });

    connect(ui->speedAnimateSlider, &QSlider::valueChanged, [=](int value) {
        ui->plotWidget->setSpeedAnimate(value);
    });

    // Подключаем сигналы для круга
    connect(ui->radiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), [=](int value) {
        ui->plotWidget->setCircleRadius(value);
    });

    connect(ui->circlePointsSpin, QOverload<int>::of(&QSpinBox::valueChanged), [=](int value) {
        ui->plotWidget->setCirclePointsCount(value);
    });

    connect(ui->circleAnimationButton, &QPushButton::clicked, [=]() {
        ui->plotWidget->setDrawMode(PlotWidget::CircleMode);
        ui->plotWidget->toggleAnimation();
        ui->circleAnimationButton->setText(ui->plotWidget->animationInProgress() ? "Остановить анимацию" : "Запустить анимацию");
    });

    connect(ui->speedAnimateCircleSlider, &QSlider::valueChanged, [=](int value) {
        ui->plotWidget->setSpeedAnimate(value);
    });

    connect(ui->directionCircle1Radio, &QRadioButton::clicked, [=]() {
        int direction = (ui->directionCircle1Radio->isChecked() ? 1 : -1);
        ui->plotWidget->setDirectionCircle(direction);
    });

    connect(ui->directionCircle2Radio, &QRadioButton::clicked, [=]() {
        int direction = (ui->directionCircle1Radio->isChecked() ? 1 : -1);
        ui->plotWidget->setDirectionCircle(direction);
    });

    // Подключаем сигналы для спирали
    connect(ui->turnsSpin, QOverload<int>::of(&QSpinBox::valueChanged), [=](int value) {
        ui->plotWidget->setSpiralParams(ui->spiralRadiusSpin->value(), value, ui->spiralPointsSpin->value());
    });

    connect(ui->spiralPointsSpin, QOverload<int>::of(&QSpinBox::valueChanged), [=](int value) {
        ui->plotWidget->setSpiralParams(ui->spiralRadiusSpin->value(), ui->turnsSpin->value(), value);
    });

    connect(ui->spiralRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), [=](int value) {
        ui->plotWidget->setSpiralParams(value, ui->turnsSpin->value(), ui->spiralPointsSpin->value());
    });

    connect(ui->spiralAnimationButton, &QPushButton::clicked, [=]() {
        ui->plotWidget->setDrawMode(PlotWidget::SpiralMode);
        ui->plotWidget->toggleAnimation();
        ui->spiralAnimationButton->setText(ui->plotWidget->animationInProgress() ? "Остановить анимацию" : "Запустить анимацию");
    });

    connect(ui->speedAnimateSpiralSlider, &QSlider::valueChanged, [=](int value) {
        ui->plotWidget->setSpeedAnimate(value);
    });

    connect(ui->directionSpiral1Radio, &QRadioButton::clicked, [=]() {
        int direction = (ui->directionSpiral1Radio->isChecked() ? 1 : -1);
        ui->plotWidget->setDirectionSpiral(direction);
    });

    connect(ui->directionSpiral2Radio, &QRadioButton::clicked, [=]() {
        int direction = (ui->directionSpiral1Radio->isChecked() ? 1 : -1);
        ui->plotWidget->setDirectionSpiral(direction);
    });

    // Подключаем переключение вкладок
    connect(ui->controlTabs, &QTabWidget::currentChanged, [=](int index) {
        switch (index) {
        case 0:
            ui->plotWidget->setDrawMode(PlotWidget::LineMode);
            break;
        case 1:
            ui->plotWidget->setDrawMode(PlotWidget::CircleMode);
            break;
        case 2:
            ui->plotWidget->setDrawMode(PlotWidget::SpiralMode);
            break;
        }
    });

    // Обновляем текст кнопок при изменении состояния анимации
    connect(ui->plotWidget, &PlotWidget::animationStateChanged, [=](bool running) {
        ui->animationButton->setText(running ? "Остановить анимацию" : "Запустить анимацию");
        ui->circleAnimationButton->setText(running ? "Остановить анимацию" : "Запустить анимацию");
        ui->spiralAnimationButton->setText(running ? "Остановить анимацию" : "Запустить анимацию");
        ui->mechanismButton->setEnabled(!running);
    });

    connect(ui->mechanismButton, &QPushButton::clicked, [&]() {
        if (isMoving) {
            ui->mechanismButton->setText("Начать движение");
            stopMovementMechanism();
        } else {
            ui->mechanismButton->setText("Остановить движение");
            startMovementMechanism();
        }
    });

    connect(mainTimer, SIGNAL(timeout()), this, SLOT(movementMechanism()));
}

void MainWindow::startMovementMechanism() {
    isMoving = true;
    mainTimer->start();
    ui->plotWidget->resetMechanismIndex();
    currentPosition = requestNextPoint();
    currentTarget = requestNextPoint().toPoint();
    ui->controlTabs->setEnabled(false);
}

void MainWindow::stopMovementMechanism() {
    isMoving = false;
    mainTimer->stop();
    ui->plotWidget->resetMechanismIndex();
    ui->plotWidget->clearMechanismPosition();
    currentPosition = QPoint(0, 0);
    ui->controlTabs->setEnabled(true);
}

QPointF MainWindow::requestNextPoint() {
    return ui->plotWidget->getNextPointForMechanism();
}

void MainWindow::movementMechanism() {
    qDebug() << currentPosition << currentTarget;

    // Вычисляем направление движения
    QPointF directionVec = currentTarget - currentPosition;
    double distance = sqrt(directionVec.x() * directionVec.x() + directionVec.y() * directionVec.y());

    // Если достигли цели, запрашиваем следующую точку
    if (distance < 0.5) {
        // Сообщаем основному окну о достижении цели
        emit ui->plotWidget->mechanismTargetReached();

        // Запрашиваем следующую точку
        currentTarget = requestNextPoint();

        // Если точка  равна (0, 0), останавливаемся
        // if (currentTarget.isNull()) {
        //     qDebug() << currentTarget;
        //     stopMovementMechanism();
        // }
    } else {
        // Двигаемся к цели
        QPointF step = directionVec * 0.25; // Скорость движения
        currentPosition += step;

        // Сообщаем основному окну о новом положении
        ui->plotWidget->setMechanismPosition(currentPosition);
        emit ui->plotWidget->mechanismPositionUpdated(currentPosition);
    }
}
