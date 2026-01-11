#ifndef DBUSE_H
#define DBUSE_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QString>
#include <QSqlError>
#include <QDebug>
#include <QFile>
#include<QMessageBox>
class DBuse : public QObject
{
    Q_OBJECT
public:
    static DBuse* getInstance();    //获取实例

    bool openConnection(const QString& host = "127.0.0.1",
                        const QString& dbName = "testdb4",
                        const QString& user = "root",
                        const QString &pwd = "",
                        int port = 3306);

    void closeConnection();         //关闭连接

    QSqlDatabase getDatabase();     //获取数据库

    bool isDatabaseEmpty();         //检查是否为空数据库

    bool createAllTables();         //初始化表格

    bool insertTestData();          //插入测试数据

    QString getConnName() const { return m_connName; }


private:

    explicit DBuse(QObject *parent = nullptr); //构造函数

    ~DBuse();//析构函数

    DBuse(const DBuse&) = delete;       //禁用拷贝

    DBuse& operator=(const DBuse&) = delete;     //禁用运算符

    static DBuse* m_instance;

    QSqlDatabase m_db;

    const QString m_connName = "qt_sql_default_connection";

public slots:
};

#endif // DBUSE_H
