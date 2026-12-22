#include "Soldier.h"

#include "Enemy.h"
#include "GameWorld.h"

#include <QtGlobal>

Soldier::Soldier(const QPointF& home,
                 float maxHp,
                 float damage,
                 float attackInterval,
                 float respawnTime,
                 float leashRadius)
    : home_(home)
    , position_(home)
    , maxHp_(maxHp)
    , hp_(maxHp)
    , damage_(damage)
    , attackInterval_(attackInterval)
    , respawnTime_(respawnTime)
    , leashRadius_(leashRadius)
{
}

void Soldier::applyUpgrade(float maxHp, float damage, float attackInterval, float respawnTime)
{
    maxHp_ = maxHp;
    damage_ = damage;
    attackInterval_ = attackInterval;
    respawnTime_ = respawnTime;
    hp_ = maxHp;
    alive_ = true;
    position_ = home_;
    targetId_ = -1;
    attackTimer_ = 0.0f;
    respawnTimer_ = 0.0f;
}

void Soldier::reviveAtHome()
{
    alive_ = true;
    hp_ = maxHp_;
    position_ = home_;
    targetId_ = -1;
    attackTimer_ = 0.0f;
    respawnTimer_ = 0.0f;
}

bool Soldier::findTarget(GameWorld& world)
{
    Enemy* best = nullptr;
    float bestProgress = -1.0f;

    // 优先拦截最靠近终点的敌人，和 Kingdom Rush 兵营的"堵口"职责一致。
    for (const auto& enemy : world.enemies()) {
        if (!enemy || !enemy->alive() || enemy->leaked())
            continue;
        if (distanceBetween(home_, enemy->position()) > leashRadius_)
            continue;
        if (enemy->progressRatio() > bestProgress) {
            bestProgress = enemy->progressRatio();
            best = enemy.get();
        }
    }

    targetId_ = best ? best->id() : -1;
    return best != nullptr;
}

void Soldier::takeHit(float amount)
{
    if (!alive_ || amount <= 0.0f)
        return;

    hp_ = qMax(0.0f, hp_ - amount);
    if (hp_ <= 0.0f) {
        alive_ = false;
        targetId_ = -1;
        respawnTimer_ = respawnTime_;
    }
}

void Soldier::update(float dt, GameWorld& world)
{
    if (!alive_) {
        respawnTimer_ -= dt;
        if (respawnTimer_ <= 0.0f)
            reviveAtHome();
        return;
    }

    Enemy* target = world.enemyById(targetId_);
    if (target) {
        const bool invalid = !target->alive() || target->leaked()
                             || distanceBetween(home_, target->position()) > leashRadius_ + 28.0f;
        if (invalid)
            target = nullptr;
    }

    if (!target) {
        if (!findTarget(world)) {
            // 空闲时回到兵营旁，并缓慢恢复少量生命。
            position_ = moveTowards(position_, home_, moveSpeed_ * dt);
            hp_ = qMin(maxHp_, hp_ + 4.0f * dt);
            attackTimer_ = qMax(0.0f, attackTimer_ - dt);
            return;
        }
        target = world.enemyById(targetId_);
    }

    if (!target)
        return;

    // 把敌人钉在原地，这是兵营的核心战术价值。
    target->setBlocked(true);

    const float distance = distanceBetween(position_, target->position());
    const float stopDistance = 25.0f;
    if (distance > stopDistance)
        position_ = moveTowards(position_, target->position(), moveSpeed_ * dt);

    attackTimer_ -= dt;
    if (distance <= 36.0f && attackTimer_ <= 0.0f) {
        target->takeDamage(damage_, DamageType::Physical);
        attackTimer_ = attackInterval_;
        world.addEffect(EffectType::HitSpark,
                        target->position(),
                        0.28f,
                        QColor(255, 225, 150),
                        14.0f);
    }

    // 与敌人纠缠时持续承受近战伤害。敌人被拦截的时间越长，士兵越快阵亡。
    takeHit(target->meleeDps() * dt);
}
