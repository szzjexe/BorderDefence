#pragma once

#include "GameTypes.h"

class GameWorld;

// 兵营训练出的士兵。
// 士兵是独立业务对象：会主动迎击道路上的敌人、将敌人拦截在原地、
// 与敌人近战并承受伤害，阵亡后经过冷却时间在兵营旁重生。
class Soldier
{
public:
    Soldier(const QPointF& home,
            float maxHp,
            float damage,
            float attackInterval,
            float respawnTime,
            float leashRadius);

    void update(float dt, GameWorld& world);
    void applyUpgrade(float maxHp, float damage, float attackInterval, float respawnTime);
    void reviveAtHome();

    QPointF position() const { return position_; }
    QPointF home() const { return home_; }
    float hp() const { return hp_; }
    float maxHp() const { return maxHp_; }
    float healthRatio() const { return maxHp_ > 0.0f ? hp_ / maxHp_ : 0.0f; }
    float damage() const { return damage_; }
    float attackInterval() const { return attackInterval_; }
    float respawnTime() const { return respawnTime_; }
    float respawnRemaining() const { return respawnTimer_; }
    float leashRadius() const { return leashRadius_; }
    bool alive() const { return alive_; }
    int targetId() const { return targetId_; }

private:
    bool findTarget(GameWorld& world);
    void takeHit(float amount);

    QPointF home_;
    QPointF position_;
    float maxHp_ = 0.0f;
    float hp_ = 0.0f;
    float damage_ = 0.0f;
    float attackInterval_ = 1.0f;
    float respawnTime_ = 8.0f;
    float leashRadius_ = 85.0f;
    float attackTimer_ = 0.0f;
    float respawnTimer_ = 0.0f;
    float moveSpeed_ = 82.0f;
    bool alive_ = true;
    int targetId_ = -1;
};
