#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QMap>
#include <QPoint>
#include <QVector>
#include <QString>
#include <QPainter>
#include <QPaintEvent>
#include <QSet>

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

//定义边和路径信息
struct Edge{
    QString to;
    int weight;
};

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void on_btnSearch_clicked();

    void on_btnReset_clicked();

private:
    Ui::Widget *ui;

    //地图数据
    QMap<QString, QPoint> cityCoords;
    QMap<QString, QList<Edge>> graph;  //存放每个城市的邻居
    QMap<QString, int> hTable;  //存放启发式值

    //搜索结果
    QVector<QString> finalPath;

    void initMapData();
    void runAStar(QString start, QString end);  //A*算法
    void runGreedy(QString start, QString end);  //贪婪最佳优先算法
    void runUCS(QString start, QString end);  //代价一致宽度优先算法
    void runACO(QString start, QString end);  //蚁群算法
};
#endif // WIDGET_H