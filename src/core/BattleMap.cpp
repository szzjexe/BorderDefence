#include "BattleMap.h"

#include <QtGlobal>

#include <limits>

BattleMap::BattleMap()
{
    loadLevel(0);
}

void BattleMap::addRoute(const QString& name, std::vector<QPointF> waypoints, int goal)
{
    routes_.push_back(Route{name, BattlePath(waypoints), goal});
}

void BattleMap::addGoal(const QString& name, const QPointF& position)
{
    goals_.push_back(ProtectionPoint{name, position});
}

void BattleMap::loadLevel(int levelIndex)
{
    if (levelIndex < 0 || levelIndex > 2)
        levelIndex = 0;

    levelIndex_ = levelIndex;
    routes_.clear();
    goals_.clear();
    pads_.clear();

    if (levelIndex_ == 0)
        buildLevel1();
    else if (levelIndex_ == 1)
        buildLevel2();
    else
        buildLevel3();
}

void BattleMap::buildLevel1()
{
    // 第一关：单入口、单路线的折返古道。
    levelName_ = QStringLiteral("折返古道");
    addGoal(QStringLiteral("主堡"), QPointF(880, 300));
    addRoute(QStringLiteral("古道入口"), {
        QPointF(20, 150),
        QPointF(170, 150),
        QPointF(170, 470),
        QPointF(400, 470),
        QPointF(400, 140),
        QPointF(620, 140),
        QPointF(620, 500),
        QPointF(820, 500),
        QPointF(820, 300),
        QPointF(880, 300)
    });

    pads_ = {
        QPointF(85, 75), QPointF(85, 320), QPointF(255, 380), QPointF(310, 230),
        QPointF(310, 560), QPointF(505, 235), QPointF(520, 390), QPointF(540, 60),
        QPointF(700, 225), QPointF(700, 585), QPointF(755, 390), QPointF(875, 560),
        QPointF(895, 410), QPointF(840, 215)
    };
}

void BattleMap::buildLevel2()
{
    // 第二关：北线、南线两个入口同时推进，在 (800, 300) 汇合后走同一条道路进入城堡。
    levelName_ = QStringLiteral("双线要道");
    addGoal(QStringLiteral("主堡"), QPointF(880, 300));

    addRoute(QStringLiteral("北线"), {
        QPointF(30, 70),
        QPointF(220, 70),
        QPointF(220, 240),
        QPointF(380, 240),
        QPointF(380, 90),
        QPointF(560, 90),
        QPointF(560, 250),
        QPointF(740, 250),
        QPointF(800, 300),
        QPointF(880, 300)
    });

    addRoute(QStringLiteral("南线"), {
        QPointF(30, 650),
        QPointF(220, 650),
        QPointF(220, 510),
        QPointF(420, 510),
        QPointF(420, 640),
        QPointF(610, 640),
        QPointF(610, 420),
        QPointF(800, 420),
        QPointF(800, 300),
        QPointF(880, 300)
    });

    pads_ = {
        QPointF(110, 130), QPointF(300, 160), QPointF(780, 190), QPointF(470, 170),
        QPointF(650, 170), QPointF(300, 330), QPointF(470, 330), QPointF(520, 380),
        QPointF(650, 340), QPointF(730, 330), QPointF(110, 590), QPointF(300, 590),
        QPointF(520, 560), QPointF(700, 560)
    };
}

void BattleMap::buildLevel3()
{
    // 第三关：北线（route 0）和南线（route 1）在地图中心 (500, 360) 交叉，
    // 但交叉后不汇合：北线通向南堡，南线通向北堡，形成两座不同的保护点。
    levelName_ = QStringLiteral("双堡岔道");
    addGoal(QStringLiteral("北堡"), QPointF(880, 240));
    addGoal(QStringLiteral("南堡"), QPointF(880, 580));

    addRoute(QStringLiteral("北线"), {
        QPointF(30, 70),
        QPointF(170, 70),
        QPointF(170, 230),
        QPointF(330, 230),
        QPointF(330, 110),
        QPointF(440, 110),
        QPointF(440, 240),
        QPointF(500, 360),
        QPointF(560, 480),
        QPointF(700, 480),
        QPointF(700, 600),
        QPointF(820, 600),
        QPointF(820, 580),
        QPointF(880, 580)
    }, 1);

    addRoute(QStringLiteral("南线"), {
        QPointF(30, 650),
        QPointF(170, 650),
        QPointF(170, 500),
        QPointF(330, 500),
        QPointF(330, 620),
        QPointF(440, 620),
        QPointF(440, 480),
        QPointF(500, 360),
        QPointF(560, 240),
        QPointF(700, 240),
        QPointF(820, 240),
        QPointF(880, 240)
    }, 0);

    // 16 个建塔点兼顾上下两条支路、中央交叉口和两座城堡的入口。
    pads_ = {
        QPointF(110, 140), QPointF(260, 160), QPointF(390, 40), QPointF(560, 120),
        QPointF(650, 160), QPointF(780, 150), QPointF(300, 330), QPointF(400, 360),
        QPointF(600, 360), QPointF(700, 390), QPointF(110, 580), QPointF(260, 560),
        QPointF(390, 680), QPointF(560, 600), QPointF(760, 520), QPointF(800, 660)
    };
}

bool BattleMap::hasRoute(int routeId) const
{
    return routeId >= 0 && routeId < routeCount();
}

const BattlePath& BattleMap::route(int routeId) const
{
    static const BattlePath emptyPath;
    if (routes_.empty())
        return emptyPath;

    const int index = qBound(0, routeId, routeCount() - 1);
    return routes_[index].path;
}

const QString& BattleMap::routeName(int routeId) const
{
    static const QString emptyName;
    if (routes_.empty())
        return emptyName;

    const int index = qBound(0, routeId, routeCount() - 1);
    return routes_[index].name;
}

QPointF BattleMap::spawnPoint(int routeId) const
{
    const auto& points = route(routeId).waypoints();
    return points.empty() ? QPointF() : points.front();
}

float BattleMap::routeLength(int routeId) const
{
    return route(routeId).totalLength();
}

const std::vector<QPointF>& BattleMap::routeWaypoints(int routeId) const
{
    return route(routeId).waypoints();
}

int BattleMap::routeGoal(int routeId) const
{
    if (routes_.empty())
        return 0;

    const int index = qBound(0, routeId, routeCount() - 1);
    return routes_[index].goal;
}

const QString& BattleMap::goalName(int goalId) const
{
    static const QString emptyName;
    if (goals_.empty())
        return emptyName;

    const int index = qBound(0, goalId, goalCount() - 1);
    return goals_[index].name;
}

QPointF BattleMap::goalPosition(int goalId) const
{
    if (goals_.empty())
        return {};

    const int index = qBound(0, goalId, goalCount() - 1);
    return goals_[index].position;
}

QPointF BattleMap::nearestPoint(const QPointF& point, float* outDistance) const
{
    float bestDistance = std::numeric_limits<float>::max();
    QPointF bestPoint;

    for (const Route& entry : routes_) {
        if (entry.path.waypoints().empty())
            continue;

        float distance = 0.0f;
        const QPointF candidate = entry.path.nearestPoint(point, &distance);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestPoint = candidate;
        }
    }

    if (outDistance)
        *outDistance = bestDistance;
    return bestPoint;
}
