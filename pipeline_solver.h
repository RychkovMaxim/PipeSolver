#ifndef PIPELINE_SOLVER_H
#define PIPELINE_SOLVER_H

#include <vector>
#include <cmath>
#include <limits>
#include <cstdlib>
#include <ctime>
#include <queue>
#include <tuple>
#include <algorithm>

struct Point2D {
    int x, y;
};

struct Edge {
    int u, v;
    double cost;
    std::vector<Point2D> path;

    bool operator<(const Edge& other) const {
        return cost < other.cost;
    }
};


// Точка на карте
struct Point3D {
    int x;
    int y;
    double z;
    int id;
};

class Terrain {
private:
    int width;
    int height;
    std::vector<std::vector<double>> heightMap;

    // Вспомогательная функция для линейной интерполяции (LERP)
    double lerp(double a, double b, double f) const {
        return a + f * (b - a);
    }

    // Плавная интерполяция (Smoothstep) для более мягких переходов
    double fade(double t) const {
        return t * t * t * (t * (t * 6 - 15) + 10);
    }

    // Простая функция генерации псевдослучайного шума по координатам
    double noise2D(int x, int y) const {
        long long n = x + y * 57;
        n = (n << 13) ^ n;
        return (1.0 - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0);
    }

    // Гладкий шум для плавной интерполяции между точками сетки
    double smoothNoise(double x, double y) const {
        int intX = static_cast<int>(std::floor(x));
        int intY = static_cast<int>(std::floor(y));
        double fracX = x - intX;
        double fracY = y - intY;

        double u = fade(fracX);
        double v = fade(fracY);

        // Получаем значения в 4 соседних точках сетки
        double v1 = noise2D(intX, intY);
        double v2 = noise2D(intX + 1, intY);
        double v3 = noise2D(intX, intY + 1);
        double v4 = noise2D(intX + 1, intY + 1);

        // Интерполируем сначала по X, затем по Y
        double i1 = lerp(v1, v2, u);
        double i2 = lerp(v3, v4, u);

        return lerp(i1, i2, v);
    }

public:
    Terrain(int w, int h) : width(w), height(h) {
        heightMap.resize(h, std::vector<double>(w, 0.0));
    }

    int getWidth() const { return width; }
    int getHeight() const { return height; }

    void generateRandomTerrain() {
        // Задаем случайное смещение, чтобы карта каждый раз была новой
        double offsetX = (rand() % 10000);
        double offsetY = (rand() % 10000);

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                double total = 0.0;

                // Накладываем 4 октавы шума (слои разной детализации)
                // 1 слой: крупные горы
                total += smoothNoise(offsetX + x * 0.005, offsetY + y * 0.005) * 140.0;
                // 2 слой: средние холмы
                total += smoothNoise(offsetX + x * 0.02,  offsetY + y * 0.02)  * 50.0;
                // 3 слой: мелкие неровности
                total += smoothNoise(offsetX + x * 0.05,  offsetY + y * 0.05)  * 15.0;

                // Сдвигаем в диапазон положительных высот
                heightMap[y][x] = std::max(0.0, total + 80.0);
            }
        }
    }

    double getHeight(int x, int y) const {
        if (x >= 0 && x < width && y >= 0 && y < height) return heightMap[y][x];
        return 0.0;
    }
    void modifyHeight(int cx, int cy, int radius, double strength) {
        // Рассчитываем границы квадрата вокруг клика, чтобы не перебирать всю карту
        int startX = std::max(0, cx - radius);
        int endX = std::min(width - 1, cx + radius);
        int startY = std::max(0, cy - radius);
        int endY = std::min(height - 1, cy + radius);

        for (int y = startY; y <= endY; ++y) {
            for (int x = startX; x <= endX; ++x) {
                // Считаем расстояние от текущего пикселя до центра кисти
                double dist = std::hypot(x - cx, y - cy);

                if (dist < radius) {
                    // Плавное затухание: на краю кисти эффект равен 0, в центре — 1
                    double factor = 1.0 - (dist / radius);

                    // Изменяем высоту (strength может быть как положительным, так и отрицательным)
                    heightMap[y][x] += strength * factor;

                    // Держим высоту в строгих рамках палитры [0, 255]
                    if (heightMap[y][x] < 0.0) heightMap[y][x] = 0.0;
                    if (heightMap[y][x] > 255.0) heightMap[y][x] = 255.0;
                }
            }
        }
    }
};

class GraphSolver {
public:
    // Структура для очереди с приоритетом в A*
    struct AStarNode {
        int x, y;
        double cost; // Стоимость от начала
        double priority; // cost + эвристика (расстояние до цели)

        bool operator>(const AStarNode& other) const {
            return priority > other.priority;
        }
    };

    // Алгоритм A* для поиска оптимального маршрута между двумя точками
    static std::pair<double, std::vector<Point2D>> findPathAStar(const Point3D& start, const Point3D& goal, const Terrain& terrain) {
        int width = terrain.getWidth();
        int height = terrain.getHeight();

        // ЗАЩИТА: Если точки вне диапазона - возвращаем "бесконечную" стоимость
        if (start.x < 0 || start.x >= width || start.y < 0 || start.y >= height ||
            goal.x < 0 || goal.x >= width || goal.y < 0 || goal.y >= height) {
            return {std::numeric_limits<double>::infinity(), {}};
        }
        // Массивы для хранения стоимости и пути
        std::vector<std::vector<double>> cost_so_far(height, std::vector<double>(width, std::numeric_limits<double>::infinity()));
        std::vector<std::vector<Point2D>> came_from(height, std::vector<Point2D>(width, {-1, -1}));

        std::priority_queue<AStarNode, std::vector<AStarNode>, std::greater<AStarNode>> frontier;

        frontier.push({start.x, start.y, 0.0, 0.0});
        cost_so_far[start.y][start.x] = 0.0;

        // Направления движения (8 соседей: прямо и по диагонали)
        int dx[] = {1, -1, 0, 0, 1, -1, 1, -1};
        int dy[] = {0, 0, 1, -1, 1, 1, -1, -1};

        bool found = false;

        while (!frontier.empty()) {
            auto current = frontier.top();
            frontier.pop();

            // Если дошли до цели
            if (current.x == goal.x && current.y == goal.y) {
                found = true;
                break;
            }

            double currentZ = terrain.getHeight(current.x, current.y);

            // Проверяем соседей
            for (int i = 0; i < 8; ++i) {
                int nx = current.x + dx[i];
                int ny = current.y + dy[i];

                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    double nextZ = terrain.getHeight(nx, ny);

                    // Шаг: 1.0 по прямой, 1.414 по диагонали
                    double stepDist = (dx[i] != 0 && dy[i] != 0) ? 1.414 : 1.0;

                    // УБРАЛИ std::abs! Теперь учитываем направление перепада
                    double deltaZ = nextZ - currentZ;

                    double stepCost = 0.0;

                    if (deltaZ > 0) {
                        double slope = deltaZ / stepDist;
                        // Очень жесткий штраф за каждый метр подъема (коэффициент 25.0)
                        stepCost = stepDist * (1.0 + slope * 25.0);
                    } else {
                        double slope = std::abs(deltaZ) / stepDist;
                        // Спуск почти "бесплатный" с точки зрения энергии
                        stepCost = stepDist * (1.0 + slope * 2.0);
                    }

                    if (nextZ < 35.0) {
                        stepCost += 500.0; // Огромная "стоимость" прокладки трубы под водой
                    }
                    // ==========================================

                    double new_cost = cost_so_far[current.y][current.x] + stepCost;

                    if (new_cost < cost_so_far[ny][nx]) {
                        cost_so_far[ny][nx] = new_cost;

                        // Эвристика: прямое расстояние до цели
                        double heuristic = std::hypot(goal.x - nx, goal.y - ny);

                        frontier.push({nx, ny, new_cost, new_cost + heuristic});
                        came_from[ny][nx] = {current.x, current.y};
                    }
                }
            }
        }

        // Восстанавливаем маршрут с конца в начало
        std::vector<Point2D> path;
        double totalCost = cost_so_far[goal.y][goal.x];

        if (found) {
            Point2D curr = {goal.x, goal.y};
            while (curr.x != -1 && curr.y != -1) {
                path.push_back(curr);
                curr = came_from[curr.y][curr.x];
            }
            std::reverse(path.begin(), path.end());
        }

        return {totalCost, path};
    }

    // Алгоритм Прима для поиска Минимального остовного дерева
    static std::vector<Edge> findOptimalNetwork(const std::vector<Point3D>& towns, const Terrain& terrain) {
        int n = towns.size();
        if (n < 2) return {};

        std::vector<Edge> result;
        std::vector<bool> inMST(n, false);
        std::vector<double> minCost(n, std::numeric_limits<double>::max());
        std::vector<int> parent(n, -1);
        std::vector<std::vector<Point2D>> bestPaths(n);

        minCost[0] = 0;

        for (int i = 0; i < n; ++i) {
            int u = -1;
            // Ищем ближайший узел, который еще не в дереве
            for (int j = 0; j < n; ++j) {
                if (!inMST[j] && (u == -1 || minCost[j] < minCost[u])) {
                    u = j;
                }
            }


            if (u == -1 || minCost[u] == std::numeric_limits<double>::max()) break;
            inMST[u] = true;
            if (parent[u] != -1) {
                result.push_back({parent[u], u, minCost[u], bestPaths[u]});
            }

            for (int v = 0; v < n; ++v) {
                if (!inMST[v]) {
                    auto [cost, path] = findPathAStar(towns[u], towns[v], terrain);
                    if (cost < std::numeric_limits<double>::max() && cost < minCost[v]) {
                        minCost[v] = cost;
                        parent[v] = u;
                        bestPaths[v] = path;
                    }
                }
            }
        }
        return result;
    }
};

#endif // PIPELINE_SOLVER_H