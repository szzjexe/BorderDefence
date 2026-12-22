#pragma once

#include "BattlePath.h"

#include <QPointF>
#include <QString>

#include <vector>

// 关卡地图：保存一个关卡中的全部敌人路线、保护点和可建造点。
// 第一关：单路线；第二关：两条路线汇合后通向同一座城堡；
// 第三关：两条路线在地图中心交叉，分别通向两座不同的城堡。
class BattleMap
{
public:
    struct ProtectionPoint
    {
        QString name;
        QPointF position; // 道路终点，也是城堡城门的中心
    };

    BattleMap();

    void loadLevel(int levelIndex);

    int levelIndex() const { return levelIndex_; }
    const QString& levelName() const { return levelName_; }
    int routeCount() const { return static_cast<int>(routes_.size()); }
    int goalCount() const { return static_cast<int>(goals_.size()); }

    bool hasRoute(int routeId) const;
    const BattlePath& route(int routeId) const;
    const QString& routeName(int routeId) const;
    QPointF spawnPoint(int routeId) const;
    float routeLength(int routeId) const;
    const std::vector<QPointF>& routeWaypoints(int routeId) const;
    int routeGoal(int routeId) const;

    const QString& goalName(int goalId) const;
    QPointF goalPosition(int goalId) const;

    const std::vector<QPointF>& pads() const { return pads_; }
    QPointF nearestPoint(const QPointF& point, float* outDistance = nullptr) const;

private:
    struct Route
    {
        QString name;
        BattlePath path;
        int goal = 0;
    };

    void buildLevel1();
    void buildLevel2();
    void buildLevel3();
    void addRoute(const QString& name,
                  std::vector<QPointF> waypoints,
                  int goal = 0);
    void addGoal(const QString& name, const QPointF& position);

    std::vector<Route> routes_;
    std::vector<ProtectionPoint> goals_;
    std::vector<QPointF> pads_;
    int levelIndex_ = 0;
    QString levelName_;
};
