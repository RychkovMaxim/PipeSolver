#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "mapwidget.h"
#include <QMainWindow>
#include <QRadioButton>
#include <QSlider>
#include <QLabel>

class MainWindow : public QMainWindow
{
    Q_OBJECT
private:
    MapWidget *m_map;

    QRadioButton *rbAddTowns;
    QRadioButton *rbRaiseTerrain;
    QRadioButton *rbLowerTerrain;
    QSlider *sliderRadius;
    QSlider *sliderStrength;
    QLabel *lblRadiusValue;
    QLabel *lblStrengthValue;

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
};
#endif // MAINWINDOW_H