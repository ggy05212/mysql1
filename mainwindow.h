#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include"dbuse.h"
namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;
     DBuse *m_dbInstance;
    // 声明函数
    bool initdatabase(); // 原有数据库初始化函数
    void initComboBoxData(); // 新增：初始化下拉框数据
    bool loadVehicleData(); // 新增：加载车型数据到cboVehicle
    bool loadEquipmentData(); // 新增：加载设备数据到cboEquipment
    void initFaultTable();

};

#endif // MAINWINDOW_H
