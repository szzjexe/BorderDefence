#pragma once

#include <QColor>
#include <QPointF>
#include <QString>

#include <algorithm>
#include <cmath>

// 全局配置：地图、窗口与初始资源。
namespace GameConfig
{
constexpr int kFieldWidth = 980;
constexpr int kFieldHeight = 720;
constexpr int kPanelWidth = 300;
constexpr int kWindowWidth = kFieldWidth + kPanelWidth;
constexpr int kWindowHeight = kFieldHeight;

constexpr int kStartGold = 320;
constexpr int kStartLives = 20;
constexpr int kMaxTowerLevel = 3;

constexpr float kFixedStep = 1.0f / 60.0f;
constexpr float kMaxFrameDelta = 0.05f;
}

// 敌人类型。每一种都有独立的 Enemy 子类。
enum class EnemyType
{
    Goblin,
    Orc,
    Warg,
    DarkKnight,
    Ogre,
    Boss
};

// 防御塔类型。每一种都有独立的 Tower 子类。
enum class TowerType
{
    Archer,
    Mage,
    Artillery,
    Barracks
};

enum class DamageType
{
    Physical,
    Magic,
    True
};

enum class ProjectileKind
{
    Arrow,
    Magic,
    Bomb
};

enum class GameState
{
    Preparing,
    Fighting,
    Victory,
    Defeat
};

// 仅用于表现层的临时特效，不参与任何战斗结算。
enum class EffectType
{
    Explosion,
    MagicBurst,
    HitSpark,
    DeathPuff,
    GoldText,
    Leak,
    BossEnrage,
    WaveAnnouncement,
    WaveCleared
};

struct VisualEffect
{
    EffectType type = EffectType::HitSpark;
    QPointF position;
    float age = 0.0f;
    float duration = 0.6f;
    float radius = 0.0f;
    QColor color;
    QString text;
};

inline float distanceBetween(const QPointF& a, const QPointF& b)
{
    return std::hypot(a.x() - b.x(), a.y() - b.y());
}

inline bool isWithinRange(const QPointF& a, const QPointF& b, float range)
{
    return distanceBetween(a, b) <= range;
}

inline QPointF moveTowards(const QPointF& from, const QPointF& to, float maxDistance)
{
    const QPointF delta = to - from;
    const float length = std::hypot(delta.x(), delta.y());
    if (length <= 0.0001f || length <= maxDistance)
        return to;
    return from + delta * (maxDistance / length);
}
