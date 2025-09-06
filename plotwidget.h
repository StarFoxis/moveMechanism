#ifndef PLOTWIDGET_H
#define PLOTWIDGET_H

#include <QTimer>
#include <QWheelEvent>
#include <QGraphicsView>
#include <QGraphicsTextItem>

class PlotWidget: public QGraphicsView
{
    Q_OBJECT
public:
    enum DrawMode {
        LineMode,
        CircleMode,
        SpiralMode
    };

    explicit PlotWidget(QWidget *parent = nullptr);

    void setDrawMode(DrawMode mode);
    void setLinePoints(const QPointF &p1, const QPointF &p2);
    void setIntermediatePointsCount(int count);
    void setCircleRadius(double r);
    void setCirclePointsCount(int count);
    void setSpiralParams(double startRadius, int turns, int pointsCount);
    void setSpeedAnimate(int speed);
    void setDirectionCircle(int direction);
    void setDirectionSpiral(int direction);
    void setMechanismPosition(const QPointF &position);
    void clearMechanismPosition();
    QPointF getNextPointForMechanism();
    void resetMechanismIndex();
    void toggleAnimation();
    void startAnimation();
    void stopAnimation();
    bool animationInProgress() const;
    QVector<QPointF> getAllPoints() const;

signals:
    void pointsUpdated();
    void animationStateChanged(bool running);
    void mechanismPositionUpdated(const QPointF &position);
    void mechanismTargetReached();

protected:
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void animate();

private:
    void updateIntermediatePoints();
    void updateMechanismIndicator();
    QVector<QPointF> getAllLinePoints() const;
    QVector<QPointF> getCirclePoints() const;
    QVector<QPointF> getSpiralPoints() const;
    void drawGridAndAxes();
    void redrawStaticElements();
    void drawLineModeStatic();
    void drawCircleModeStatic();
    void drawSpiralModeStatic();
    void updateDynamicElements();

    QGraphicsScene *scene;
    DrawMode drawMode;

    QTimer *animationTimer;
    bool isAnimating;
    double scaleFactor;
    int speedAnimate;

    // Параметры для прямой
    QPointF lineStart;
    QPointF lineEnd;
    QVector<QPointF> intermediatePoints;
    int intermediatePointsCount = 0;
    int directionLine;

    // Параметры для круга
    double angle;
    double radius;
    int circlePointsCount;
    int directionCircle;

    // Параметры для спирали    
    int spiralTurns;
    double spiralMaxRadius;
    int spiralPointsCount;
    int directionSpiral;

    // Списки графических элементов
    QList<QGraphicsItem*> staticItems;  // Статические элементы (сетка, оси, фигуры)
    QList<QGraphicsItem*> dynamicItems; // Динамические элементы (анимированная точка, текст)

    QPointF mechanismPosition;
    int mechanismPointIndex = 0;
    QGraphicsEllipseItem *mechanismIndicator = nullptr;
};

#endif // PLOTWIDGET_H
