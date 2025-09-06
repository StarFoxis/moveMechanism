#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void movementMechanism();
private:
    void initConnect();
    void startMovementMechanism();
    void stopMovementMechanism();
    QPointF requestNextPoint();

    Ui::MainWindow *ui;

    QTimer* mainTimer;
    bool isMoving = false;

    QPointF currentPosition;
    QPointF currentTarget;

};

#endif // MAINWINDOW_H
