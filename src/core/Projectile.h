#pragma once

#include "GameTypes.h"

class Enemy;
class GameWorld;

// 弹道基类：统一处理追踪目标、飞行与到达判定。
// 不同弹道通过重写 onHit 决定命中后的结算方式。
class Projectile
{
public:
    Projectile(ProjectileKind kind,
               int targetId,
               const QPointF& start,
               float damage,
               DamageType damageType,
               float speed);
    virtual ~Projectile() = default;

    virtual void update(float dt, GameWorld& world);
    virtual void onHit(GameWorld& world) = 0;

    ProjectileKind kind() const { return kind_; }
    int targetId() const { return targetId_; }
    QPointF position() const { return position_; }
    QPointF direction() const { return direction_; }
    float speed() const { return speed_; }
    float splashRadius() const { return splashRadius_; }
    bool finished() const { return finished_; }

protected:
    Enemy* resolveTarget(GameWorld& world) const;
    void markFinished() { finished_ = true; }

    ProjectileKind kind_;
    int targetId_;
    QPointF position_;
    QPointF lastAim_;
    QPointF direction_ = QPointF(1.0, 0.0);
    float damage_;
    float speed_;
    DamageType damageType_;
    float splashRadius_ = 0.0f;
    bool finished_ = false;
};

// 箭矢：单体物理伤害。
class ArrowProjectile : public Projectile
{
public:
    ArrowProjectile(int targetId, const QPointF& start, float damage, float speed);
    void onHit(GameWorld& world) override;
};

// 奥术飞弹：魔法伤害并施加减速。
class MagicProjectile : public Projectile
{
public:
    MagicProjectile(int targetId,
                    const QPointF& start,
                    float damage,
                    float speed,
                    float slowPercent,
                    float slowDuration);
    void onHit(GameWorld& world) override;

private:
    float slowPercent_;
    float slowDuration_;
};

// 炮弹：到达后对落点周围造成范围伤害，目标中途死亡也会在最后位置爆炸。
class BombProjectile : public Projectile
{
public:
    BombProjectile(int targetId,
                   const QPointF& start,
                   float damage,
                   float speed,
                   float splashRadius);
    void onHit(GameWorld& world) override;
};
