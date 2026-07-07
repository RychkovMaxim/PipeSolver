#include "mainwindow.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QGroupBox>
#include <QRadioButton>
#include <QSlider>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // 1. Создаем центральный виджет (подложку)
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // 2. Создаем горизонтальную компоновку (Карта - Слева, Панель - Справа)
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    // 3. Создаем нашу карту
    m_map = new MapWidget(this);

    // 4. Создаем правую боковую панель
    QVBoxLayout *sidePanel = new QVBoxLayout();
    sidePanel->setSpacing(15);             // Расстояние между элементами
    sidePanel->setAlignment(Qt::AlignTop); // Прижимаем все элементы наверх

    // Добавляем заголовок панели
    QLabel *titleLabel = new QLabel("<b>Управление сетью</b>");
    titleLabel->setAlignment(Qt::AlignCenter);

    // Добавляем текстовые метки для статистики
    QLabel *nodesLabel = new QLabel("Узлов: 0");
    QLabel *costLabel = new QLabel("Общая стоимость: 0.00 у.е.");

    // Чтобы статистика выделялась, положим её в рамочку
    QFrame *statsFrame = new QFrame();
    statsFrame->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *frameLayout = new QVBoxLayout(statsFrame);
    frameLayout->addWidget(nodesLabel);
    frameLayout->addWidget(costLabel);

    // Добавляем кнопки
    QPushButton *btnRegenerate = new QPushButton("Генерация рельефа");
    QPushButton *btnClear = new QPushButton("Очистить карту");
    btnRegenerate->setMinimumHeight(40); // Делаем кнопки покрупнее
    btnClear->setMinimumHeight(40);

    QGroupBox *terrainGroup = new QGroupBox("Редактор рельефа", this);
    QVBoxLayout *groupLayout = new QVBoxLayout(terrainGroup);

    // Радио-кнопки переключения режимов
    rbAddTowns = new QRadioButton("Прокладка труб", this);
    rbRaiseTerrain = new QRadioButton("Поднять рельеф", this);
    rbLowerTerrain = new QRadioButton("Опустить рельеф", this);
    rbAddTowns->setChecked(true); // По умолчанию строим трубы

    groupLayout->addWidget(rbAddTowns);
    groupLayout->addWidget(rbRaiseTerrain);
    groupLayout->addWidget(rbLowerTerrain);

    // Декоративная разделительная линия внутри группы
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    groupLayout->addWidget(line);

    // Ползунок радиуса кисти
    QHBoxLayout *radiusLayout = new QHBoxLayout();
    QLabel *lblRadius = new QLabel("Радиус кисти:", this);
    sliderRadius = new QSlider(Qt::Horizontal, this);
    sliderRadius->setRange(10, 100);
    sliderRadius->setValue(35);
    lblRadiusValue = new QLabel("35", this);
    lblRadiusValue->setFixedWidth(25);

    radiusLayout->addWidget(lblRadius);
    radiusLayout->addWidget(sliderRadius);
    radiusLayout->addWidget(lblRadiusValue);
    groupLayout->addLayout(radiusLayout);

    // Ползунок силы (скорости) кисти
    QHBoxLayout *strengthLayout = new QHBoxLayout();
    QLabel *lblStrength = new QLabel("Сила кисти:", this);
    sliderStrength = new QSlider(Qt::Horizontal, this);
    sliderStrength->setRange(1, 20);
    sliderStrength->setValue(8);
    lblStrengthValue = new QLabel("8", this);
    lblStrengthValue->setFixedWidth(25);

    strengthLayout->addWidget(lblStrength);
    strengthLayout->addWidget(sliderStrength);
    strengthLayout->addWidget(lblStrengthValue);
    groupLayout->addLayout(strengthLayout);

    // 5. Собираем боковую панель вместе
    sidePanel->addWidget(titleLabel);
    sidePanel->addWidget(statsFrame);
    sidePanel->addWidget(btnRegenerate);
    sidePanel->addWidget(btnClear);
    sidePanel->addWidget(terrainGroup); // Добавляем новый блок редактора ниже кнопок

    // 6. Добавляем карту и панель в главное окно
    mainLayout->addWidget(m_map, 1); // 1 - это коэффициент растяжения (карта занимает всё свободное место)
    mainLayout->addLayout(sidePanel);

    // Кнопки управляют картой:
    connect(btnRegenerate, &QPushButton::clicked, m_map, &MapWidget::regenerateTerrain);
    connect(btnClear, &QPushButton::clicked, m_map, &MapWidget::clearMap);

    // Карта отправляет данные в текстовые метки (через лямбда-функцию):
    connect(m_map, &MapWidget::statsUpdated, this, [nodesLabel, costLabel](double cost, int nodes) {
        nodesLabel->setText(QString("Узлов: %1").arg(nodes));
        costLabel->setText(QString("Общая стоимость: %1 у.е.").arg(cost, 0, 'f', 2)); // 2 знака после запятой
    });

    connect(rbAddTowns, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) m_map->setInteractionMode(MapWidget::Mode_AddTowns);
    });
    connect(rbRaiseTerrain, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) m_map->setInteractionMode(MapWidget::Mode_RaiseTerrain);
    });
    connect(rbLowerTerrain, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) m_map->setInteractionMode(MapWidget::Mode_LowerTerrain);
    });

    connect(sliderRadius, &QSlider::valueChanged, this, [this](int value) {
        lblRadiusValue->setText(QString::number(value));
        m_map->setBrushRadius(value);
    });
    connect(sliderStrength, &QSlider::valueChanged, this, [this](int value) {
        lblStrengthValue->setText(QString::number(value));
        m_map->setBrushStrength(static_cast<double>(value));
    });

    // 8. Настраиваем окно
    setWindowTitle("Оптимизация трубопровода на рельефной местности");
    resize(1000, 650);
}

MainWindow::~MainWindow()
{
}