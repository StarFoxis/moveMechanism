#include "plotwidget.h"

PlotWidget::PlotWidget(QWidget *parent)
    : QGraphicsView(parent), drawMode(LineMode),
    isAnimating(false), scaleFactor(1.0), speedAnimate(50),  directionLine(1),
    angle(0), radius(45), circlePointsCount(3), directionCircle(1),
    spiralTurns(2), spiralMaxRadius(45), spiralPointsCount(10), directionSpiral(1) {

    scene = new QGraphicsScene(this);
    setScene(scene);
    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(AnchorUnderMouse);

    // Настройка таймера для анимации
    animationTimer = new QTimer(this);
    connect(animationTimer, &QTimer::timeout, this, &PlotWidget::animate);
    animationTimer->setInterval(speedAnimate);

    // Инициализация сцены - рисуем сетку и оси один раз
    drawGridAndAxes();
}

void PlotWidget::setDrawMode(DrawMode mode) {
    if (drawMode != mode) {
        drawMode = mode;
        redrawStaticElements();
        emit pointsUpdated();
    }
}

void PlotWidget::setLinePoints(const QPointF &p1, const QPointF &p2) {
    if (lineStart != p1 || lineEnd != p2) {
        lineStart = p1;
        lineEnd = p2;
        updateIntermediatePoints();
        redrawStaticElements();
        emit pointsUpdated();
    }
}

void PlotWidget::setIntermediatePointsCount(int count) {
    if (intermediatePointsCount != count) {
        intermediatePointsCount = count;
        updateIntermediatePoints();
        redrawStaticElements();
        emit pointsUpdated();
    }
}

void PlotWidget::setCircleRadius(double r) {
    if (radius != r) {
        radius = r;
        redrawStaticElements();
        emit pointsUpdated();
    }
}

void PlotWidget::setCirclePointsCount(int count) {
    if (circlePointsCount != count) {
        circlePointsCount = count;
        redrawStaticElements();
        emit pointsUpdated();
    }
}

void PlotWidget::setSpiralParams(double maxRadius, int turns, int pointsCount) {
    if (spiralTurns != turns || spiralMaxRadius != maxRadius || spiralPointsCount != pointsCount) {
        spiralTurns = turns;
        spiralMaxRadius = maxRadius;
        spiralPointsCount = pointsCount;
        redrawStaticElements();
        emit pointsUpdated();
    }
}

void PlotWidget::setSpeedAnimate(int speed) {
    speedAnimate = speed;
    animationTimer->setInterval(speedAnimate);
}

void PlotWidget::setDirectionCircle(int direction) {
    directionCircle = direction;
    redrawStaticElements();
    emit pointsUpdated();
}

void PlotWidget::setDirectionSpiral(int direction) {
    directionSpiral = direction;
    redrawStaticElements();
    emit pointsUpdated();
}

void PlotWidget::setMechanismPosition(const QPointF &position) {
    mechanismPosition = position;
    updateMechanismIndicator();
}

void PlotWidget::clearMechanismPosition() {
    mechanismPosition = QPointF();
    updateMechanismIndicator();
}

QPointF PlotWidget::getNextPointForMechanism() {
    if (getAllPoints().empty()) {
        return QPointF();
    }

    if (drawMode == LineMode) {
        // Движение вперед-назад для прямой
        static bool forward = true;

        if (forward) {
            if (mechanismPointIndex < getAllPoints().size() - 1) {
                return getAllPoints()[mechanismPointIndex++];
            } else {
                forward = false;
                return getAllPoints()[mechanismPointIndex--];
            }
        } else {
            if (mechanismPointIndex > 0) {
                return getAllPoints()[mechanismPointIndex--];
            } else {
                forward = true;
                return getAllPoints()[mechanismPointIndex++];
            }
        }
    } else if (drawMode == CircleMode){
        // Циклическое движение для круга и спирали
        if (mechanismPointIndex >= getAllPoints().size()) {
            mechanismPointIndex = 0;
        }
        return getAllPoints()[mechanismPointIndex++];
    } else if (drawMode == SpiralMode){
        // Циклическое движение для круга и спирали
        if (mechanismPointIndex >= getAllPoints().size()) {
            mechanismPointIndex = 0;
        }
        return getAllPoints()[mechanismPointIndex++];
    }

    return QPointF();
}

void PlotWidget::resetMechanismIndex() {
    mechanismPointIndex = 0;
}

void PlotWidget::toggleAnimation() {
    if (isAnimating) {
        stopAnimation();
    } else {
        startAnimation();
    }
}

void PlotWidget::startAnimation() {
    isAnimating = true;
    animationTimer->start();
    emit animationStateChanged(true);
}

void PlotWidget::stopAnimation() {
    for (auto item : dynamicItems) {
        scene->removeItem(item);
        delete item;
    }
    dynamicItems.clear();

    isAnimating = false;
    animationTimer->stop();
    emit animationStateChanged(false);
}

void PlotWidget::wheelEvent(QWheelEvent *event) {
    // Масштабирование с помощью колесика мыши
    double factor = 1.0;
    if (event->angleDelta().y() > 0) {
        factor = 1.1;  // Увеличение
    } else {
        factor = 0.9;  // Уменьшение
    }

    scale(factor, factor);
    scaleFactor *= factor;

    event->accept();
}

void PlotWidget::animate() {
    angle += 0.05;

    if (drawMode == CircleMode) {
        if (angle >= 2 * M_PI) angle -= 2 * M_PI;
    } else if (drawMode == SpiralMode) {
        double maxAngle = 2 * M_PI * spiralTurns;
        if (angle >= maxAngle) {
            angle = 0;
        }
    }

    updateDynamicElements();
    emit pointsUpdated();
}

void PlotWidget::drawGridAndAxes() {
    // Рисование осей координат
    QPen axisPen(Qt::gray, 1);
    scene->addLine(-750, 0, 750, 0, axisPen);
    scene->addLine(0, -750, 0, 750, axisPen);

    // Рисование сетки с шагом 10 единиц (100 пикселей)
    QPen gridPen(Qt::lightGray, 1, Qt::DotLine);
    for (int i = -750; i < 750; i += 10) {
        scene->addLine(i, -750, i, 750, gridPen);
        scene->addLine(-750, i, 750, i, gridPen);
    }
}

void PlotWidget::redrawStaticElements() {
    // Удаляем только статические элементы фигур, но не сетку и оси
    for (auto item : staticItems) {
        scene->removeItem(item);
        delete item;
    }
    staticItems.clear();

    // Отрисовка в зависимости от режима
    switch (drawMode) {
    case LineMode:
        drawLineModeStatic();
        break;
    case CircleMode:
        drawCircleModeStatic();
        break;
    case SpiralMode:
        drawSpiralModeStatic();
        break;
    }

    update();
}

void PlotWidget::drawLineModeStatic() {
    // Рисование прямой
    if (!lineStart.isNull() && !lineEnd.isNull()) {
        QPen linePen(Qt::blue, 2);
        QGraphicsLineItem *line = scene->addLine(lineStart.x() * 10, -lineStart.y() * 10,
                                                 lineEnd.x() * 10, -lineEnd.y() * 10, linePen);
        staticItems.append(line);
    }

    // Рисование промежуточных точек
    for (const auto &point : intermediatePoints) {
        QGraphicsEllipseItem *dot = scene->addEllipse(point.x() * 10 - 4, -point.y() * 10 - 4, 8, 8,
                                                      QPen(Qt::darkGreen), QBrush(Qt::darkGreen));
        // QGraphicsTextItem *text = scene->addText(QString("(%1, %2)").arg(point.x()).arg(point.y()));
        // text->setPos(point.x() * 10 + 5, -point.y() * 10 - 15);
        staticItems.append(dot);
        // staticItems.append(text);
    }

    // Рисование начальных и конечных точек прямой
    if (!lineStart.isNull()) {
        QGraphicsEllipseItem *dot = scene->addEllipse(lineStart.x() * 10 - 4.5, -lineStart.y() * 10 - 4.5, 9, 9,
                                                      QPen(Qt::blue), QBrush(Qt::blue));
        QGraphicsTextItem *text = scene->addText(QString("(%1, %2)").arg(lineStart.x()).arg(lineStart.y()));
        text->setPos(lineStart.x() * 10 + 5, -lineStart.y() * 10 - 15);
        staticItems.append(dot);
        staticItems.append(text);
    }

    if (!lineEnd.isNull()) {
        QGraphicsEllipseItem *dot = scene->addEllipse(lineEnd.x() * 10 - 4.5, -lineEnd.y() * 10 - 4.5, 9, 9,
                                                      QPen(Qt::blue), QBrush(Qt::blue));
        QGraphicsTextItem *text = scene->addText(QString("(%1, %2)").arg(lineEnd.x()).arg(lineEnd.y()));
        text->setPos(lineEnd.x() * 10 + 5, -lineEnd.y() * 10 - 15);
        staticItems.append(dot);
        staticItems.append(text);
    }
}

void PlotWidget::drawCircleModeStatic() {
    // Рисование окружности
    QPen circlePen(Qt::blue, 2);
    QGraphicsEllipseItem *circle = scene->addEllipse(directionCircle * -radius * 10,
                                                     directionCircle * -radius * 10,
                                                     directionCircle * radius * 2 * 10,
                                                     directionCircle * radius * 2 * 10, circlePen);
    staticItems.append(circle);

    // Рисование точек окружности
    QPen pointsPen(Qt::darkGreen);
    QBrush pointsBrush(Qt::darkGreen);
    auto circlePoints = getCirclePoints();
    for (const auto &point : circlePoints) {
        QGraphicsEllipseItem *dot = scene->addEllipse(point.x() * 10 - 4, -point.y() * 10 - 4, 8, 8, pointsPen, pointsBrush);
        staticItems.append(dot);
    }
}

void PlotWidget::drawSpiralModeStatic() {
    // Рисование спирали
    QPen spiralPen(Qt::blue, 2);
    double maxAngle = 2 * M_PI * spiralTurns;

    // Рисуем спираль отрезками
    int numSegments = spiralPointsCount;
    for (int i = 0; i < numSegments; ++i) {
        double a1 = maxAngle * i / numSegments;
        double a2 = maxAngle * (i + 1) / numSegments;

        // Радиус увеличивается от 0 до spiralMaxRadius
        double r1 = spiralMaxRadius * (a1 / maxAngle);
        double r2 = spiralMaxRadius * (a2 / maxAngle);

        double x1 = r1 * cos(a1);
        double y1 = r1 * sin(a1);
        double x2 = r2 * cos(a2);
        double y2 = r2 * sin(a2);

        QGraphicsLineItem *segment = scene->addLine(directionSpiral * x1 * 10,
                                                    directionSpiral * -y1 * 10,
                                                    directionSpiral * x2 * 10,
                                                    directionSpiral * -y2 * 10, spiralPen);
        staticItems.append(segment);
    }

    // Рисование точек спирали
    QPen pointsPen(Qt::darkGreen);
    QBrush pointsBrush(Qt::darkGreen);
    auto spiralPoints = getSpiralPoints();
    for (const auto &point : spiralPoints) {
        QGraphicsEllipseItem *dot = scene->addEllipse(point.x() * 10 - 4, -point.y() * 10 - 4, 8, 8, pointsPen, pointsBrush);
        staticItems.append(dot);
    }
}

void PlotWidget::updateDynamicElements() {
    // Удаляем старые динамические элементы
    for (auto item : dynamicItems) {
        scene->removeItem(item);
        delete item;
    }
    dynamicItems.clear();

    // Отрисовка динамических элементов в зависимости от режима
    switch (drawMode) {
    case LineMode:
        if (isAnimating && !getAllLinePoints().empty()) {
            static int animIndex = 0;
            animIndex = (animIndex + 1) % getAllLinePoints().size();
            QPointF currentPos = getAllLinePoints()[animIndex];

            QGraphicsEllipseItem *dot = scene->addEllipse(currentPos.x() * 10 - 4.5, -currentPos.y() * 10 - 4.5, 9, 9,
                                                          QPen(Qt::red), QBrush(Qt::red));
            dynamicItems.append(dot);
        }
        break;

    case CircleMode:
        if (isAnimating) {
            static int animIndex = 0;
            animIndex = (animIndex + 1) % getCirclePoints().size();
            QPointF currentPos = getCirclePoints()[animIndex];

            QGraphicsEllipseItem *dot = scene->addEllipse(currentPos.x() * 10 - 4.5, -currentPos.y() * 10 - 4.5, 9, 9,
                                                          QPen(Qt::red), QBrush(Qt::red));
            dynamicItems.append(dot);

            // Отображение координат
            QGraphicsTextItem *text = scene->addText(
                QString("Координаты: (%1, %2)")
                    .arg(currentPos.x(), 0, 'f', 1)
                    .arg(currentPos.y(), 0, 'f', 1)
                );
            text->setPos(10, 10);
            dynamicItems.append(text);
        }
        break;

    case SpiralMode:
        if (isAnimating) {
            static int animIndex = 0;
            animIndex = (animIndex + 1) % getSpiralPoints().size();
            QPointF currentPos = getSpiralPoints()[animIndex];

            QGraphicsEllipseItem *dot = scene->addEllipse(currentPos.x() * 10 - 4.5, -currentPos.y() * 10 - 4.5, 9, 9,
                                                          QPen(Qt::red), QBrush(Qt::red));
            dynamicItems.append(dot);

            // Отображение координат
            QGraphicsTextItem *text = scene->addText(
                QString("Координаты: (%1, %2)")
                    .arg(currentPos.x(), 0, 'f', 1)
                    .arg(currentPos.y(), 0, 'f', 1)
                );
            text->setPos(10, 10);
            dynamicItems.append(text);
        }
        break;
    }
}

void PlotWidget::updateIntermediatePoints() {
    intermediatePoints.clear();

    if (lineStart.isNull() || lineEnd.isNull() || intermediatePointsCount <= 0) {
        return;
    }

    // Вычисляем промежуточные точки на прямой
    double dx = (lineEnd.x() - lineStart.x()) / (intermediatePointsCount + 1);
    double dy = (lineEnd.y() - lineStart.y()) / (intermediatePointsCount + 1);

    for (int i = 1; i <= intermediatePointsCount; ++i) {
        double x = lineStart.x() + dx * i;
        double y = lineStart.y() + dy * i;
        intermediatePoints.emplace_back(x, y);
    }
}

void PlotWidget::updateMechanismIndicator() {
    // Удаляем старый индикатор
    if (mechanismIndicator) {
        QGraphicsEllipseItem * textMechanismIndicator = static_cast<QGraphicsEllipseItem *>(dynamicItems.last());
        dynamicItems.removeAll(textMechanismIndicator);
        dynamicItems.removeAll(mechanismIndicator);
        scene->removeItem(textMechanismIndicator);
        scene->removeItem(mechanismIndicator);
        delete textMechanismIndicator;
        delete mechanismIndicator;
        mechanismIndicator = nullptr;
    }

    // Рисуем новый индикатор, если позиция установлена
    if (!mechanismPosition.isNull()) {
        mechanismIndicator = scene->addEllipse(
            mechanismPosition.x() * 10 - 4,
            -mechanismPosition.y() * 10 - 4,
            8, 8,
            QPen(Qt::yellow, 2),
            QBrush(Qt::yellow)
            );

        // Добавляем текст с координатами
        QGraphicsTextItem *text = scene->addText(
            QString("(%1, %2)").arg((int)mechanismPosition.x()).arg((int)mechanismPosition.y())
            );
        text->setPos(mechanismPosition.x() * 10 + 10, -mechanismPosition.y() * 10 - 15);
        text->setDefaultTextColor(Qt::darkYellow);

        // Добавляем в динамические элементы для последующего удаления
        dynamicItems.append(mechanismIndicator);
        dynamicItems.append(text);
    }
}

bool PlotWidget::animationInProgress() const {
    return isAnimating;
}

// Метод для получения всех точек
QVector<QPointF> PlotWidget::getAllPoints() const {
    switch (drawMode) {
    case LineMode:
        return getAllLinePoints();
    case CircleMode:
        return getCirclePoints();
    case SpiralMode:
        return getSpiralPoints();
    }
    return QVector<QPointF>();
}

QVector<QPointF> PlotWidget::getAllLinePoints() const {
    QVector<QPointF> points;
    if (!lineStart.isNull()) points.push_back(lineStart);
    points.append(intermediatePoints);
    if (!lineEnd.isNull()) points.push_back(lineEnd);
    return points;
}

QVector<QPointF> PlotWidget::getCirclePoints() const {
    QVector<QPointF> points;
    for (int i = 0; i < circlePointsCount; ++i) {
        double a = 2 * M_PI * i / circlePointsCount;
        double x = directionCircle * radius * cos(a);
        double y = directionCircle * radius * sin(a);
        points.emplace_back(x, y);
    }
    return points;
}

QVector<QPointF> PlotWidget::getSpiralPoints() const {
    QVector<QPointF> points;
    double maxAngle = 2 * M_PI * spiralTurns;
    for (int i = 0; i <= spiralPointsCount; ++i) {
        double a = maxAngle * i / spiralPointsCount;
        double r = spiralMaxRadius * (a / maxAngle); // Радиус от 0 до spiralMaxRadius
        double x = directionSpiral * r * cos(a);
        double y = directionSpiral * r * sin(a);
        points.emplace_back(x, y);
    }
    return points;
}
