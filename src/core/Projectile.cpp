#include "Projectile.h"

#include "Enemy.h"
#include "GameWorld.h"

#include <cmath>

Projectile::Projectile(ProjectileKind kind,
                       int targetId,
                       const QPointF& start,
                       float damage,
                       DamageType damageType,
                       float speed)
    : kind_(kind)
    , targetId_(targetId)
    , position_(start)
    , lastAim_(start)
    , damage_(damage)
    , speed_(speed)
    , damageType_(damageType)
{
}

Enemy* Projectile::resolveTarget(GameWorld& world) const
{
    Enemy* target = world.enemyById(targetId_);
    if (!target || !target->alive() || target->leaked())
        return nullptr;
    return target;
}

void Projectile::update(float dt, GameWorld& world)
{
    if (finished_)
        return;

    Enemy* target = resolveTarget(world);
    QPointF aim = lastAim_;

    if (target) {
        aim = target->position();
        lastAim_ = aim;
    } else if (kind_ != ProjectileKind::Bomb) {
        // 箭矢与魔法弹在目标死亡后会直接消失；炮弹仍会炸在最后追踪的位置。
        finished_ = true;
        return;
    }

    const QPointF delta = aim - position_;
    const float distance = static_cast<float>(std::hypot(delta.x(), delta.y()));
    const float step = speed_ * dt;

    if (distance <= 0.0001f) {
        position_ = aim;
        onHit(world);
        finished_ = true;
        return;
    }

    direction_ = delta / distance;

    if (distance <= step) {
        position_ = aim;
        onHit(world);
        finished_ = true;
    } else {
        position_ += direction_ * step;
    }
}

// ---------------------------------------------------------------------------
// 箭矢
// ---------------------------------------------------------------------------

ArrowProjectile::ArrowProjectile(int targetId, const QPointF& start, float damage, float speed)
    : Projectile(ProjectileKind::Arrow,
                 targetId,
                 start,
                 damage,
                 DamageType::Physical,
                 speed)
{
}

void ArrowProjectile::onHit(GameWorld& world)
{
    Enemy* target = resolveTarget(world);
    if (!target)
        return;

    target->takeDamage(damage_, damageType_);
    world.addEffect(EffectType::HitSpark,
                    target->position(),
                    0.3f,
                    QColor(255, 214, 130),
                    16.0f);
}

// ---------------------------------------------------------------------------
// 奥术飞弹
// ---------------------------------------------------------------------------

MagicProjectile::MagicProjectile(int targetId,
                                 const QPointF& start,
                                 float damage,
                                 float speed,
                                 float slowPercent,
                                 float slowDuration)
    : Projectile(ProjectileKind::Magic,
                 targetId,
                 start,
                 damage,
                 DamageType::Magic,
                 speed)
    , slowPercent_(slowPercent)
    , slowDuration_(slowDuration)
{
}

void MagicProjectile::onHit(GameWorld& world)
{
    Enemy* target = resolveTarget(world);
    if (!target)
        return;

    target->takeDamage(damage_, damageType_);
    target->applySlow(slowPercent_, slowDuration_);
    world.addEffect(EffectType::MagicBurst,
                    target->position(),
                    0.45f,
                    QColor(120, 205, 255),
                    26.0f);
}

// ---------------------------------------------------------------------------
// 臼炮炮弹
// ---------------------------------------------------------------------------

BombProjectile::BombProjectile(int targetId,
                               const QPointF& start,
                               float damage,
                               float speed,
                               float splashRadius)
    : Projectile(ProjectileKind::Bomb,
                 targetId,
                 start,
                 damage,
                 DamageType::Physical,
                 speed)
{
    splashRadius_ = splashRadius;
}

void BombProjectile::onHit(GameWorld& world)
{
    world.dealAreaDamage(lastAim_, splashRadius_, damage_, damageType_);
    world.addEffect(EffectType::Explosion,
                    lastAim_,
                    0.55f,
                    QColor(255, 150, 60),
                    splashRadius_);
}
