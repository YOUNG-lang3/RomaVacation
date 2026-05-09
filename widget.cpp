#include "widget.h"
#include "ui_widget.h"
#include <queue>
#include <QRandomGenerator>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);
    initMapData();
    //初始化下拉框选项
    ui->comboAlgorithm->addItems({
        "A*算法",
        "贪婪最佳优先",
        "代价一致宽度优先",
        "蚁群算法"
    });
}

Widget::~Widget()
{
    delete ui;
}

void Widget::initMapData() {
    // 1. 城市坐标 (适配 800x600 左右的窗口)
    cityCoords = {
        {"Arad", {40, 100}}, {"Zerind", {60, 40}}, {"Oradea", {110, 10}},
        {"Sibiu", {170, 180}}, {"Timisoara", {40, 240}}, {"Lugoj", {140, 290}},
        {"Mehadia", {140, 340}}, {"Drobeta", {140, 400}}, {"Craiova", {240, 410}},
        {"Rimnicu Vilcea", {220, 240}}, {"Fagaras", {310, 200}}, {"Pitesti", {330, 310}},
        {"Giurgiu", {380, 470}}, {"Bucharest", {450, 400}}, {"Neamt", {400, 40}},
        {"Iasi", {470, 90}}, {"Vaslui", {520, 170}}, {"Urziceni", {520, 330}},
        {"Hirsova", {610, 330}}, {"Eforie", {650, 400}}
    };

    // 2. 启发式值 (到 Bucharest 的直线距离)
    hTable = {
        {"Arad", 366}, {"Bucharest", 0}, {"Craiova", 160}, {"Drobeta", 242},
        {"Eforie", 161}, {"Fagaras", 176}, {"Giurgiu", 77}, {"Hirsova", 151},
        {"Iasi", 226}, {"Lugoj", 244}, {"Mehadia", 241}, {"Neamt", 234},
        {"Oradea", 380}, {"Pitesti", 100}, {"Rimnicu Vilcea", 193},
        {"Sibiu", 253}, {"Timisoara", 329}, {"Urziceni", 80}, {"Vaslui", 199}, {"Zerind", 374}
    };

    // 3. 拓扑连接
    graph["Arad"] = {{"Zerind", 75}, {"Sibiu", 140}, {"Timisoara", 118}};
    graph["Zerind"] = {{"Arad", 75}, {"Oradea", 71}};
    graph["Oradea"] = {{"Zerind", 71}, {"Sibiu", 151}};
    graph["Sibiu"] = {{"Arad", 140}, {"Oradea", 151}, {"Fagaras", 99}, {"Rimnicu Vilcea", 80}};
    graph["Timisoara"] = {{"Arad", 118}, {"Lugoj", 111}};
    graph["Lugoj"] = {{"Timisoara", 111}, {"Mehadia", 70}};
    graph["Mehadia"] = {{"Lugoj", 70}, {"Drobeta", 75}};
    graph["Drobeta"] = {{"Mehadia", 75}, {"Craiova", 120}};
    graph["Craiova"] = {{"Drobeta", 120}, {"Rimnicu Vilcea", 146}, {"Pitesti", 138}};
    graph["Rimnicu Vilcea"] = {{"Sibiu", 80}, {"Craiova", 146}, {"Pitesti", 97}};
    graph["Fagaras"] = {{"Sibiu", 99}, {"Bucharest", 211}};
    graph["Pitesti"] = {{"Rimnicu Vilcea", 97}, {"Craiova", 138}, {"Bucharest", 101}};
    graph["Bucharest"] = {{"Fagaras", 211}, {"Pitesti", 101}, {"Giurgiu", 90}, {"Urziceni", 85}};
    graph["Giurgiu"] = {{"Bucharest", 90}};
    graph["Urziceni"] = {{"Bucharest", 85}, {"Vaslui", 142}, {"Hirsova", 98}};
    graph["Vaslui"] = {{"Urziceni", 142}, {"Iasi", 92}};
    graph["Iasi"] = {{"Vaslui", 92}, {"Neamt", 87}};
    graph["Neamt"] = {{"Iasi", 87}};
    graph["Hirsova"] = {{"Urziceni", 98}, {"Eforie", 86}};
    graph["Eforie"] = {{"Hirsova", 86}};
}

void Widget::on_btnSearch_clicked()
{
    finalPath.clear();
    QString alg = ui->comboAlgorithm->currentText();
    if(alg == "A*算法"){
        runAStar("Arad", "Bucharest");
    }
    else if(alg == "贪婪最佳优先"){
        runGreedy("Arad", "Bucharest");
    }
    else if(alg == "代价一致宽度优先"){
        runUCS("Arad", "Bucharest");
    }
    else if(alg == "蚁群算法"){
        runACO("Arad", "Bucharest");
    }
    //运行后刷新界面
    update();
}


void Widget::on_btnReset_clicked()
{
    finalPath.clear();
    //重绘
    update();
}

void Widget::runAStar(QString start, QString end){
    struct Node{
        QString name;
        int g, f;  //g：从起点到当前城市的实际代价；f：综合评估代价 (f = g + h)
        QVector<QString> path;
        bool operator>(const Node& other) const {
            return f > other.f;
        }
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> openList;  //使用最小堆排序
    openList.push({start, 0, hTable[start], {start}});
    QMap<QString, int> visited;  //记录已经访问的节点

    while(!openList.empty()){
        Node current = openList.top();
        openList.pop();

        if(current.name == end){
            finalPath = current.path;
            return;
        }

        //对每个邻居进行遍历，找到最小的那个
        for(const auto& edge : graph[current.name]){
            int newG = current.g + edge.weight;
            if(!visited.contains(edge.to) || newG < visited[edge.to]){
                visited[edge.to] = newG;
                QVector<QString> newPath = current.path;
                newPath.append(edge.to);
                openList.push({edge.to, newG, newG + hTable[edge.to], newPath});
            }
        }
    }
}

void Widget::runGreedy(QString start, QString end){
    struct Node{
        QString name;
        int h;
        QVector<QString> path;
        bool operator>(const Node& other) const{
            return h > other.h;
        }
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> openList;
    openList.push({start, hTable[start], {start}});
    QSet<QString> visited;

    while(!openList.empty()){
        Node current = openList.top();
        openList.pop();

        if(current.name == end){
            finalPath = current.path;
            return;
        }

        if(visited.contains(current.name)) continue;
        visited.insert(current.name);

        for(const auto& edge : graph[current.name]){
            QVector<QString> newPath = current.path;
            newPath.append(edge.to);
            openList.push({edge.to, hTable[edge.to], newPath});
        }
    }
}

void Widget::runUCS(QString start, QString end) {
    struct Node {
        QString name;
        int g;
        QVector<QString> path;
        bool operator>(const Node& other) const { return g > other.g; }
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> openList;
    openList.push({start, 0, {start}});
    QMap<QString, int> visited;

    while (!openList.empty()) {
        Node current = openList.top();
        openList.pop();

        if (current.name == end) {
            finalPath = current.path;
            return;
        }

        for (const auto& edge : graph[current.name]) {
            int newG = current.g + edge.weight;
            if (!visited.contains(edge.to) || newG < visited[edge.to]) {
                visited[edge.to] = newG;
                QVector<QString> newPath = current.path;
                newPath.append(edge.to);
                openList.push({edge.to, newG, newPath});
            }
        }
    }
}

void Widget::runACO(QString start, QString end){
    //蚂蚁结构体（局部定义）
    struct Ant{
        QVector<QString> path;
        int length = 0;
        bool reached = false;
    };
    //参数设置
    const int antCount = 30;
    const int maxIterations = 100;
    const double evaporationRate = 0.3;
    const double alpha = 1.0;       // 信息素重要度
    const double beta  = 2.0;       // 启发式因子重要度
    const double Q = 100.0;         // 信息素增量常数
    //检查起止点是否存在
    if(!graph.contains(start) || !graph.contains(end))
        return;
    //信息素矩阵初始化（局部变量）
    QMap<QPair<QString, QString>, double> pheromone;
    for(auto it = graph.begin(); it != graph.end(); ++it){
        for(const Edge &e : it.value()){
            QPair<QString, QString> key(it.key(), e.to);
            QPair<QString, QString> revKey(e.to, it.key());
            if(!pheromone.contains(key)){
                pheromone[key] = 1.0;
                pheromone[revKey] = 1.0;
            }
        }
    }
    //选择下一个城市
    auto selectNextCity = [&](Ant &ant, QSet<QString> &visited) -> QString {
        QString current = ant.path.last();
        if (!graph.contains(current)) return QString();

        const QList<Edge> &neighbors = graph[current];
        double totalProb = 0.0;
        QVector<double> probs;
        QVector<QString> validCities;

        for (const Edge &e : neighbors) {
            if (visited.contains(e.to)) continue;
            double tau = pheromone[{current, e.to}];
            double eta = 1.0 / e.weight;   // 边权越小吸引力越大
            double prob = pow(tau, alpha) * pow(eta, beta);
            probs.push_back(prob);
            validCities.push_back(e.to);
            totalProb += prob;
        }

        if (totalProb <= 0.0 || validCities.isEmpty())
            return QString(); // 无路可走

        // 轮盘赌选择
        double r = QRandomGenerator::global()->bounded(totalProb);
        double cumulative = 0.0;
        for (int i = 0; i < validCities.size(); ++i) {
            cumulative += probs[i];
            if (cumulative >= r)
                return validCities[i];
        }
        return validCities.last(); // 理论上不会到达
    };

    // ========== 保存全局最优路径 ==========
    QVector<QString> globalBestPath;
    int globalBestLength = INT_MAX;

    // ========== 主迭代过程 ==========
    for (int iter = 0; iter < maxIterations; ++iter) {
        QVector<Ant> ants(antCount);

        // 所有蚂蚁独立寻路
        for (int a = 0; a < antCount; ++a) {
            Ant &ant = ants[a];
            ant.path.append(start);
            QSet<QString> visited;
            visited.insert(start);

            // 最多走 50 步防止死循环
            while (ant.path.last() != end && ant.path.size() < 50) {
                QString next = selectNextCity(ant, visited);
                if (next.isEmpty()) break;   // 死胡同

                // 累计路径长度
                for (const Edge &e : graph[ant.path.last()]) {
                    if (e.to == next) {
                        ant.length += e.weight;
                        break;
                    }
                }
                ant.path.append(next);
                visited.insert(next);
            }

            if (ant.path.last() == end) {
                ant.reached = true;
                if (ant.length < globalBestLength) {
                    globalBestLength = ant.length;
                    globalBestPath = ant.path;
                }
            }
        }

        // ========== 信息素全局蒸发 ==========
        for (auto it = pheromone.begin(); it != pheromone.end(); ++it) {
            it.value() *= (1.0 - evaporationRate);
            if (it.value() < 0.001) it.value() = 0.001;
        }

        // ========== 增强成功路径上的信息素 ==========
        for (const Ant &ant : ants) {
            if (!ant.reached) continue;
            double delta = Q / ant.length;
            for (int i = 0; i < ant.path.size() - 1; ++i) {
                QString a = ant.path[i];
                QString b = ant.path[i + 1];
                pheromone[{a, b}] += delta;
                pheromone[{b, a}] += delta;
            }
        }
    }

    // ========== 结果输出与重绘 ==========
    finalPath = globalBestPath;
    update();
}

void Widget::paintEvent(QPaintEvent *event){
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    //绘制地图背景线条
    painter.setPen(QPen(Qt::gray, 2, Qt::DashLine));
    for(auto it = graph.begin(); it != graph.end(); ++it){
        for(const auto& edge : it.value()){
            painter.drawLine(cityCoords[it.key()], cityCoords[edge.to]);
        }
    }

    //绘制城市节点
    for(auto it = cityCoords.begin(); it != cityCoords.end(); ++it){
        painter.setBrush(Qt::yellow);
        painter.drawEllipse(it.value(), 7, 7);
        painter.drawText(it.value() + QPoint(10, 5), it.key());
    }

    //绘制结果路径
    if(!finalPath.isEmpty()){
        painter.setPen(QPen(Qt::red, 4));
        for(int i = 0; i < finalPath.size() - 1; ++i){
            painter.drawLine(cityCoords[finalPath[i]], cityCoords[finalPath[i + 1]]);
        }
    }
}