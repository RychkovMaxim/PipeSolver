#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QString>
#include <QColor>
#include "pipeline_solver.h"
#include <QImage>

class MapWidget : public QWidget
{
    Q_OBJECT

public:
    enum Mode { Mode_AddTowns, Mode_RaiseTerrain, Mode_LowerTerrain };

private:
    std::vector<Point3D> towns;
    std::vector<Edge> pipelineNetwork;
    Terrain terrain;
    int townCounter = 0;

    Mode currentMode = Mode_AddTowns; // По умолчанию — ставим города
    int brushRadius = 35;             // Радиус кисти в пикселях
    double brushStrength = 8.0;       // Скорость изменения высоты
    QPoint mouseHoverPos;             // Где сейчас находится курсор
    bool isEditingTerrain = false;    // Зажата ли мышь в режиме рисования

    QColor getColorForHeight(double z) {
        if (z < 45.0) return QColor(45, 105, 185);
        z = qBound(0.0, z, 255.0);

        struct ColorStop { double height; QColor color; };
        static const std::vector<ColorStop> palette = {
            {0.0,   QColor(56, 124, 68)},
            {60.0,  QColor(140, 182, 107)},
            {120.0, QColor(235, 215, 150)},
            {180.0, QColor(165, 115, 70)},
            {255.0, QColor(95, 55, 25)}
        };

        for (size_t i = 0; i < palette.size() - 1; ++i) {
            if (z >= palette[i].height && z <= palette[i+1].height) {
                double t = (z - palette[i].height) / (palette[i+1].height - palette[i].height);
                int r = palette[i].color.red()   + t * (palette[i+1].color.red()   - palette[i].color.red());
                int g = palette[i].color.green() + t * (palette[i+1].color.green() - palette[i].color.green());
                int b = palette[i].color.blue()  + t * (palette[i+1].color.blue()  - palette[i].color.blue());
                return QColor(r, g, b);
            }
        }
        return palette.back().color;
    }

public:
    explicit MapWidget(QWidget *parent = nullptr) : QWidget(parent), terrain(800, 600) {
        terrain.generateRandomTerrain();
        setMinimumSize(600, 600);
        setMouseTracking(true);
    }

    void setInteractionMode(Mode mode) { currentMode = mode; update(); }
    void setBrushRadius(int radius) { brushRadius = radius; }
    void setBrushStrength(double strength) { brushStrength = strength; }

signals:
    void statsUpdated(double cost, int nodesCount);

public slots:
    void clearMap() {
        towns.clear();
        pipelineNetwork.clear();
        townCounter = 0;
        update();
        emit statsUpdated(0.0, 0);
    }

    void regenerateTerrain() {
        terrain.generateRandomTerrain();
        clearMap();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        Q_UNUSED(event);
        QPainter painter(this);

        int w = qMin(width(), terrain.getWidth());
        int h = qMin(height(), terrain.getHeight());

        QImage mapImage(w, h, QImage::Format_RGB32);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                mapImage.setPixelColor(x, y, getColorForHeight(terrain.getHeight(x, y)));
            }
        }
        painter.drawImage(0, 0, mapImage);

        // Рисуем трубы
        painter.setPen(QPen(Qt::cyan, 3, Qt::SolidLine, Qt::RoundCap));
        for (const auto& edge : pipelineNetwork) {
            if (edge.path.empty()) continue;
            for (size_t i = 0; i < edge.path.size() - 1; ++i) {
                painter.drawLine(edge.path[i].x, edge.path[i].y, edge.path[i+1].x, edge.path[i+1].y);
            }
        }

        // Рисуем города
        painter.setBrush(Qt::red);
        painter.setPen(Qt::white);
        for (const auto& town : towns) {
            painter.drawEllipse(QPoint(town.x, town.y), 7, 7);
            painter.drawText(town.x + 10, town.y + 5, QString("№%1 (Z:%2)").arg(town.id).arg(int(town.z)));
        }

        if (currentMode != Mode_AddTowns && mouseHoverPos.x() < w && mouseHoverPos.y() < h) {
            painter.setBrush(QColor(255, 255, 255, 40));
            if (currentMode == Mode_RaiseTerrain)
                painter.setPen(QPen(Qt::white, 1, Qt::DashLine));
            else
                painter.setPen(QPen(Qt::blue, 1, Qt::DashLine));

            painter.drawEllipse(mouseHoverPos, brushRadius, brushRadius);
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            int x = event->position().toPoint().x();
            int y = event->position().toPoint().y();
            if (x >= terrain.getWidth() || y >= terrain.getHeight()) return;

            if (currentMode == Mode_AddTowns) {
                double z = terrain.getHeight(x, y);
                towns.push_back({x, y, z, townCounter++});
                pipelineNetwork = GraphSolver::findOptimalNetwork(towns, terrain);
                update();

                double totalCost = 0;
                for (const auto& edge : pipelineNetwork) totalCost += edge.cost;
                emit statsUpdated(totalCost, (int)towns.size());
            } else {
                isEditingTerrain = true;
                applyBrush(x, y);
            }
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        mouseHoverPos = event->position().toPoint();

        if (isEditingTerrain && (event->buttons() & Qt::LeftButton)) {
            int x = mouseHoverPos.x();
            int y = mouseHoverPos.y();
            applyBrush(x, y);
        }
        update();
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && isEditingTerrain) {
            isEditingTerrain = false;

            for (auto& town : towns) {
                town.z = terrain.getHeight(town.x, town.y);
            }

            if (!towns.empty()) {
                pipelineNetwork = GraphSolver::findOptimalNetwork(towns, terrain);
                double totalCost = 0;
                for (const auto& edge : pipelineNetwork) totalCost += edge.cost;
                emit statsUpdated(totalCost, (int)towns.size());
            }
            update();
        }
    }

private:
    void applyBrush(int x, int y) {
        if (currentMode == Mode_RaiseTerrain) {
            terrain.modifyHeight(x, y, brushRadius, brushStrength);
        } else if (currentMode == Mode_LowerTerrain) {
            terrain.modifyHeight(x, y, brushRadius, -brushStrength);
        }
    }
};

#endif // MAPWIDGET_H