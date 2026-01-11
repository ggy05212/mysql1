#include "dbuse.h"


DBuse* DBuse::m_instance = nullptr;

DBuse *DBuse::getInstance()
{
    if(m_instance == nullptr){
        m_instance = new DBuse();
    }
    return m_instance;
}

bool DBuse::openConnection(const QString &host, const QString &dbName, const QString &user, const QString &pwd, int port)
{
    if(QSqlDatabase::contains()){
        m_db = QSqlDatabase::database();
        if(m_db.open()){
            return true;
        }else{
            m_db.setHostName(host);
                        m_db.setDatabaseName(dbName);
                        m_db.setUserName(user);
//                        m_db.setPassword(pwd);
                        m_db.setPort(port);
        }
    }
    else
        {
            m_db.setHostName(host);
            m_db.setDatabaseName(dbName);
            m_db.setUserName(user);
            m_db.setPassword(pwd);
            m_db.setPort(port);
        }
    bool isOk = m_db.open();
       if(!isOk)
       {
           qDebug() << "MySQL 连接失败：" << m_db.lastError().text();
           QMessageBox::critical(nullptr, "数据库错误", "连接MySQL失败：\n" + m_db.lastError().text());
           return false;
       }

       return true;
}

void DBuse::closeConnection()
{
    if(m_db.isValid() && m_db.isOpen())
        {
            m_db.close();
            qDebug() << "MySQL 数据库连接已安全关闭";
            // 移除连接名，彻底释放资源
            QSqlDatabase::removeDatabase(m_db.connectionName());
        }
}

QSqlDatabase DBuse::getDatabase()
{
return m_db;;
}

// 判断数据库是否为空 + 打印出数据库中所有的表名
bool DBuse::isDatabaseEmpty()
{
    // 前置判断：数据库未连接，直接返回true，并打印提示
    if(!m_db.isValid() || !m_db.isOpen())
    {
        qDebug() << "【数据库状态】未成功连接MySQL，无法查询数据表";
        return true;
    }

    QSqlQuery query(m_db);
    // MySQL专用查询语句：查询当前选中数据库的所有表名
    QString sql = "show tables;";
    bool execOk = query.exec(sql);

    // 执行sql失败的异常处理
    if(!execOk)
    {
        qDebug() << "查询数据表失败：" << query.lastError().text();
        return true;
    }

    // 定义变量存储表名，统计表的数量
    QStringList tableNames;
    while(query.next())
    {
        // query.value(0) 获取查询结果的第一列，就是表名
        QString tableName = query.value(0).toString();
        tableNames.append(tableName);
    }

    // 打印查询结果
    if(tableNames.isEmpty())
    {
        qDebug() << "【数据库表信息】当前数据库：" << m_db.databaseName() << " → 无任何数据表";
        return true;
    }
    else
    {
        qDebug() << "【数据库表信息】当前数据库：" << m_db.databaseName();
        qDebug() << "数据表总数：" << tableNames.size();
        qDebug() << "所有数据表名称：" << tableNames;
        // 也可以循环逐个打印，每行一个表名，看起来更清爽
        // foreach (QString tblName, tableNames) { qDebug() << "→ 数据表：" << tblName; }
        return false;
    }
}

//MySQL初始化
DBuse::DBuse(QObject *parent) : QObject(parent)
{
    m_db = QSqlDatabase::addDatabase("QMYSQL");
}

DBuse::~DBuse()
{
    closeConnection();

}

bool DBuse::createAllTables()
{
    // 1. 先判断数据库是否已连接成功，未连接则直接返回失败
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if(!db.isOpen())
    {
        QMessageBox::warning(nullptr, "执行失败", "数据库未连接，无法创建数据表！");
        return false;
    }

    // 2. 创建SQL执行对象
    QSqlQuery query(db);
    // 执行SQL时开启事务，要么全部表创建成功，要么全部回滚（防止部分表创建成功）
    db.transaction();

    // ===================== 你的原版建表SQL（完美复用，一行未改） =====================
    QString sql_vehicle = R"(
        CREATE TABLE IF NOT EXISTS vehicle
        (
            vehicle_id    VARCHAR(32)  NOT NULL COMMENT '车辆编号(主键)',
            vehicle_name  VARCHAR(100) NOT NULL COMMENT '车辆名称',
            PRIMARY KEY (vehicle_id)
        ) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT = '车辆信息表，存储所有车辆基础数据';
    )";

    QString sql_fault_equipment = R"(
        CREATE TABLE IF NOT EXISTS fault_equipment
        (
            equipment_id    VARCHAR(32)  NOT NULL COMMENT '故障设备编号(主键)',
            equipment_name  VARCHAR(100) NOT NULL COMMENT '故障设备名称',
            vehicle_id      VARCHAR(32)  NOT NULL COMMENT '关联的车辆编号(外键)',
            fault_phenomenon VARCHAR(500) NOT NULL COMMENT '故障现象',
            PRIMARY KEY (equipment_id),
            FOREIGN KEY (vehicle_id) REFERENCES vehicle (vehicle_id)
                ON DELETE RESTRICT
                ON UPDATE CASCADE
        ) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT = '故障设备表，归属某一辆具体车辆';
    )";

    QString sql_fault_part = R"(
        CREATE TABLE IF NOT EXISTS fault_equipment_part
        (
            part_id         VARCHAR(32)  NOT NULL COMMENT '故障零件编号(主键)',
            part_name       VARCHAR(100) NOT NULL COMMENT '故障零件名称',
            equipment_id    VARCHAR(32)  NOT NULL COMMENT '关联的故障设备编号(外键)',
            fault_reason    VARCHAR(500) NOT NULL COMMENT '故障原因',
            repair_suggest  VARCHAR(800) NOT NULL COMMENT '维修建议',
            fault_probability INT NOT NULL DEFAULT 50 COMMENT '故障可能性(百分比 0-100)',
            PRIMARY KEY (part_id),
            FOREIGN KEY (equipment_id) REFERENCES fault_equipment (equipment_id)
                ON DELETE RESTRICT
                ON UPDATE CASCADE
        ) ENGINE = InnoDB DEFAULT CHARSET = utf8mb4 COMMENT = '故障设备零件表，归属某一个具体故障设备';
    )";

    // 3. 按【主表→中间表→子表】顺序执行建表 (必须按这个顺序，外键依赖父表)
    bool ok1 = query.exec(sql_vehicle);          // 先建车辆主表
    bool ok2 = query.exec(sql_fault_equipment);  // 再建故障设备表（依赖车辆表）
    bool ok3 = query.exec(sql_fault_part);       // 最后建故障零件表（依赖故障设备表）

    // 4. 判断建表结果
    if(ok1 && ok2 && ok3)
    {
        db.commit(); // 全部执行成功，提交事务
        qDebug() << "三张业务数据表创建成功！";
        QMessageBox::information(nullptr, "创建成功", "车辆表、故障设备表、故障零件表 创建成功！");
        return true;
    }
    else
    {
        db.rollback(); // 有一张表创建失败，事务回滚，恢复原样
        QString errMsg = "";
        if(!ok1) errMsg += "车辆表创建失败：" + query.lastError().text() + "\n";
        if(!ok2) errMsg += "故障设备表创建失败：" + query.lastError().text() + "\n";
        if(!ok3) errMsg += "故障零件表创建失败：" + query.lastError().text() + "\n";
        qDebug() << "数据表创建失败：" << errMsg;
        QMessageBox::critical(nullptr, "创建失败", "数据表创建失败：\n" + errMsg);
        return false;
    }
}

// 插入完整测试数据（覆盖所有车型、设备及补充字段）
bool DBuse::insertTestData()
{
    if(!m_db.isOpen())
    {
        QMessageBox::warning(nullptr, "执行失败", "数据库未连接，无法插入测试数据！");
        return false;
    }

    QSqlQuery query(m_db);
    m_db.transaction(); // 开启事务，确保数据完整（要么全插成功，要么全回滚）
    bool isAllOk = true;

    // ===================== 1. 插入车辆表数据 =====================
    QStringList sqlVehicleList = {
        "INSERT INTO vehicle (vehicle_id, vehicle_name) VALUES ('V001', '操控车');",
        "INSERT INTO vehicle (vehicle_id, vehicle_name) VALUES ('V002', '火力车');",
        "INSERT INTO vehicle (vehicle_id, vehicle_name) VALUES ('V003', '巡逻车');",
        "INSERT INTO vehicle (vehicle_id, vehicle_name) VALUES ('V004', '通讯车');",
        "INSERT INTO vehicle (vehicle_id, vehicle_name) VALUES ('V005', '电磁车');"
    };
    for(const QString& sql : sqlVehicleList)
    {
        if(!query.exec(sql))
        {
            qDebug() << "[车辆表] 数据已存在/插入失败：" << sql.mid(38, 20); // 打印关键信息
        }
    }

    // ===================== 2. 插入故障设备表数据 =====================
    QStringList sqlEquipList = {
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E001', '直流分配盒', 'V001', '工作时外壳过热，伴随轻微异响');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E002', '数据记录仪', 'V002', '无法存储数据，屏幕提示\"存储介质错误\"');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E003', '底盘', 'V003', '行驶中发出金属摩擦声，转向时异响加剧');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E004', '仪表盘', 'V004', '油量显示异常，忽高忽低，伴随故障灯闪烁');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E005', '直流分配盒', 'V005', '输出电压不稳定，导致附属设备频繁重启');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E006', '数据记录仪', 'V001', '屏幕黑屏，按键无响应，通电后无任何反馈');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E007', '底盘', 'V002', '刹车时底盘抖动明显，制动距离变长');",
        "INSERT INTO fault_equipment (equipment_id, equipment_name, vehicle_id, fault_phenomenon) "
        "VALUES ('E008', '仪表盘', 'V003', '速度表指针卡滞，无法随车速变化正常摆动');"
    };
    for(const QString& sql : sqlEquipList)
    {
        if(!query.exec(sql))
        {
            qDebug() << "[故障设备表] 数据已存在/插入失败：" << sql.mid(42, 30);
        }
    }

    // ===================== 3. 插入故障设备零件表数据 =====================
    QStringList sqlPartList = {
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P001', '散热风扇', 'E001', '风扇轴承磨损，转速下降，散热效率降低', "
        "'更换同型号散热风扇，清理分配盒内部灰尘', 92);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P002', '内置存储芯片', 'E002', '芯片使用寿命到期，出现坏道，无法写入数据', "
        "'更换高速存储芯片，备份原有可用数据', 88);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P003', '刹车片', 'E003', '刹车片磨损至极限厚度，金属底座与刹车盘摩擦', "
        "'全套更换前后刹车片，检查刹车盘磨损情况', 95);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P004', '油量传感器', 'E004', '传感器浮子卡滞，信号传输异常', "
        "'拆卸油箱更换油量传感器，重新校准仪表盘', 85);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P005', '电压调节器', 'E005', '调节器内部电容损坏，输出电压波动过大', "
        "'更换原装电压调节器，测试输出电压稳定性', 90);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P006', '电源模块', 'E006', '电源模块短路，导致设备无法供电', "
        "'更换电源模块，检查设备供电线路是否破损', 82);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P007', '刹车盘', 'E007', '刹车盘表面不平整，出现沟槽，制动时抖动', "
        "'打磨刹车盘或直接更换，确保刹车面平整度', 89);",
        "INSERT INTO fault_equipment_part (part_id, part_name, equipment_id, fault_reason, repair_suggest, fault_probability) "
        "VALUES ('P008', '速度表指针齿轮', 'E008', '齿轮磨损严重，咬合不良，指针无法正常转动', "
        "'拆解仪表盘更换指针齿轮，重新组装调试', 78);"
    };
    for(const QString& sql : sqlPartList)
    {
        if(!query.exec(sql))
        {
            isAllOk = false;
            qDebug() << "[故障零件表] 插入失败：" << query.lastError().text();
        }
    }

    // ===================== 事务提交/回滚 =====================
    if(isAllOk)
    {
        m_db.commit();
        qDebug() << "✅ 全量测试数据插入成功！共5辆车型、8台设备、8个故障零件数据";
        QMessageBox::information(nullptr, "插入成功", "测试数据插入完成！\n覆盖：5车型+4设备+完整故障信息");
        return true;
    }
    else
    {
        m_db.rollback();
        QMessageBox::critical(nullptr, "插入失败", "测试数据插入失败：\n" + query.lastError().text());
        return false;
    }
}
