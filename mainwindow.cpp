#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_dbInstance(nullptr)
{
    ui->setupUi(this);
    this->setWindowTitle("故障库管理系统");
    initFaultTable();       //初始化故障列表


    // 1. 初始化数据库
        if (initdatabase())
        {
            // 2. 数据库初始化成功后，加载下拉框数据（上下文流畅衔接）
            initComboBoxData();
        }




}

MainWindow::~MainWindow()
{
    delete ui;
}

//初始化数据库
bool MainWindow::initdatabase()
{
    // 获取数据库操作单例对象
       m_dbInstance  = DBuse::getInstance();
       if (nullptr == m_dbInstance)
       {
           qCritical() << "数据库单例对象获取失败，程序退出！";
           return false;
       }

       // 1. 尝试建立数据库连接
       const bool connOk = m_dbInstance->openConnection();
       if (!connOk)
       {
           qCritical() << "数据库连接失败！";
           return false;
       }
       qInfo() << "数据库连接成功！";

       // 2. 判断当前数据库是否为空库(无数据表)，并打印所有表名
       const bool isDbEmpty = m_dbInstance->isDatabaseEmpty();
       if (isDbEmpty)
       {
           qInfo() << "当前数据库是空库，无任何数据表，开始执行建表操作...";
           // 空库时才执行建表，非空库跳过建表，避免重复建表报错
           const bool createOk = m_dbInstance->createAllTables();
           if (createOk)
           {
               qInfo() << "所有数据表创建成功！";
               m_dbInstance->insertTestData();

           }
           else
           {
               qCritical() << "数据表创建失败！";
           }
       }
       else
       {
           qInfo() << "当前数据库已存在数据表，表信息如上 ↑，无需重复建表";
       }
       return true;
}
//初始化列表
void MainWindow::initFaultTable(){
    QStringList headers = {
        "序号", "名称", "故障现象", "故障原因",
        "维修", "可能性", "权重"
    };

    ui->tableWidget->setColumnCount(headers.size());
    ui->tableWidget->setHorizontalHeaderLabels(headers);
    // 设置表格属性
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidget->horizontalHeader()->setStretchLastSection(true);
}
//初始化下拉框
void MainWindow::initComboBoxData(){


    // 先清空下拉框，避免重复加载数据
    ui->cboVehicle->clear();
    ui->cboEquipment->clear();

    // 添加默认提示项（索引0为提示，不参与筛选）
    ui->cboVehicle->addItem("请选择车型");
    ui->cboEquipment->addItem("请选择设备");

    // 分别加载车型和设备数据
    bool vehicleLoadOk = loadVehicleData();
    bool equipmentLoadOk = loadEquipmentData();
    if (vehicleLoadOk && equipmentLoadOk)
     {
         qInfo() << "下拉框数据加载成功！";
     }
     else
     {
         qWarning() << "部分下拉框数据加载失败！";
     }
}

//加载车型数据
bool MainWindow::loadVehicleData(){
    // 校验数据库连接和实例
       if (nullptr == m_dbInstance || !m_dbInstance->openConnection()) // 二次校验连接
       {
           qCritical() << "加载车型数据失败：数据库未连接！";
           return false;
       }

           // 获取数据库连接（从DBuse单例中获取）
       QSqlDatabase db = QSqlDatabase::database(m_dbInstance->getConnName());
       QSqlQuery query(db);

       // 执行查询：去重查询所有车型（DISTINCT避免重复）
           QString sql = "SELECT DISTINCT vehicle_name FROM vehicle ORDER BY vehicle_name;";
           if (!query.exec(sql))
           {
               qCritical() << "车型查询失败：" << query.lastError().text();
               return false;
           }

           // 遍历查询结果，添加到下拉框
           while (query.next())
           {
               QString vehicleName = query.value("vehicle_name").toString();
               if (!vehicleName.isEmpty())
               {
                   ui->cboVehicle->addItem(vehicleName);
               }
           }

           // 若无数据（仅提示项），给出警告
           if (ui->cboVehicle->count() <= 1)
           {
               qWarning() << "车型表中无数据！";
               return false;
           }
           return true;
}

// 新增：加载设备数据（fault_equipment表的equipment_name）
bool MainWindow::loadEquipmentData()
{
    // 校验数据库连接和实例
    if (nullptr == m_dbInstance || !m_dbInstance->openConnection())
    {
        qCritical() << "加载设备数据失败：数据库未连接！";
        return false;
    }

    // 获取数据库连接
    QSqlDatabase db = QSqlDatabase::database(m_dbInstance->getConnName());
    QSqlQuery query(db);

    // 执行查询：去重查询所有设备
    QString sql = "SELECT DISTINCT equipment_name FROM fault_equipment ORDER BY equipment_name;";
    if (!query.exec(sql))
    {
        qCritical() << "设备查询失败：" << query.lastError().text();
        return false;
    }

    // 遍历结果添加到下拉框
    while (query.next())
    {
        QString equipName = query.value("equipment_name").toString();
        if (!equipName.isEmpty())
        {
            ui->cboEquipment->addItem(equipName);
        }
    }

    // 无数据警告
    if (ui->cboEquipment->count() <= 1)
    {
        qWarning() << "故障设备表中无数据！";
        return false;
    }
    return true;
}


