#include "BattlePath.h"

#include <QtGlobal>

#include <cmath>
#include <limits>

BattlePath::BattlePath() = default;

BattlePath::BattlePath(const std::vector<QPointF>& waypoints)
    : waypoints_(waypoints)
{
    rebuild();
}

void BattlePath::rebuild()
{
    cumulative_.assign(waypoints_.size(), 0.0f);
    totalLength_ = 0.0f;

    for (size_t i = 1; i < waypoints_.size(); ++i) {
        const QPointF delta = waypoints_[i] - waypoints_[i - 1];
        totalLength_ += static_cast<float>(std::hypot(delta.x(), delta.y()));
        cumulative_[i] = totalLength_;
    }
}

QPointF BattlePath::pointAt(float distance) const
{
    if (waypoints_.empty())
        return {};
    if (distance <= 0.0f)
        return waypoints_.front();
    if (distance >= totalLength_)
        return waypoints_.back();

    for (size_t i = 1; i < waypoints_.size(); ++i) {
        if (distance <= cumulative_[i] || i == waypoints_.size() - 1) {
            const float segmentLength = cumulative_[i] - cumulative_[i - 1];
            const float t = segmentLength > 0.0001f
                                ? (distance - cumulative_[i - 1]) / segmentLength
                                : 0.0f;
            const float clamped = qBound(0.0f, t, 1.0f);
            return waypoints_[i - 1] + (waypoints_[i] - waypoints_[i - 1]) * clamped;
        }
    }
    return waypoints_.back();
}

float BattlePath::directionAt(float distance) const
{
    if (waypoints_.size() < 2)
        return 0.0f;

    for (size_t i = 1; i < waypoints_.size(); ++i) {
        if (distance <= cumulative_[i] || i == waypoints_.size() - 1) {
            const QPointF delta = waypoints_[i] - waypoints_[i - 1];
            return static_cast<float>(std::atan2(delta.y(), delta.x()));
        }
    }

    const QPointF delta = waypoints_.back() - waypoints_[waypoints_.size() - 2];
    return static_cast<float>(std::atan2(delta.y(), delta.x()));
}

QPointF BattlePath::nearestPoint(const QPointF& point, float* outDistance) const
{
    if (waypoints_.empty())
        return {};

    QPointF bestPoint = waypoints_.front();
    float bestDistance = std::numeric_limits<float>::max();

    for (size_t i = 1; i < waypoints_.size(); ++i) {
        const QPointF a = waypoints_[i - 1];
        const QPointF b = waypoints_[i];
        const QPointF ab = b - a;
        const float lengthSquared = static_cast<float>(ab.x() * ab.x() + ab.y() * ab.y());
        float t = 0.0f;
        if (lengthSquared > 0.0001f) {
            const QPointF ap = point - a;
            t = static_cast<float>((ap.x() * ab.x() + ap.y() * ab.y()) / lengthSquared);
            t = qBound(0.0f, t, 1.0f);
        }

        const QPointF projection = a + ab * t;
        const float distance = static_cast<float>(std::hypot(projection.x() - point.x(),
                                                             projection.y() - point.y()));
        if (distance < bestDistance) {
            bestDistance = distance;
            bestPoint = projection;
        }
    }

    if (outDistance)
        *outDistance = bestDistance;
    return bestPoint;
}
