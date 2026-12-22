#pragma once

#include <QPointF>

#include <vector>

// 战场道路：把折线路径转换成可以按"行进距离"取点的数据结构。
// 敌人只需要保存自己走过的距离，就能得到世界坐标，也方便防御塔判断谁最靠近终点。
class BattlePath
{
public:
    BattlePath();
    explicit BattlePath(const std::vector<QPointF>& waypoints);

    float totalLength() const { return totalLength_; }
    const std::vector<QPointF>& waypoints() const { return waypoints_; }

    QPointF pointAt(float distance) const;
    float directionAt(float distance) const;
    QPointF nearestPoint(const QPointF& point, float* outDistance = nullptr) const;

private:
    void rebuild();

    std::vector<QPointF> waypoints_;
    std::vector<float> cumulative_; // 每个路径点距离起点的累计长度
    float totalLength_ = 0.0f;
};
