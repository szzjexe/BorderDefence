#pragma once

#include "GameTypes.h"

#include <QString>
#include <QtGlobal>

#include <memory>
#include <vector>

class GameWorld;

// 所有敌人的抽象基类。
// 负责沿路径行进、护甲减伤、减速与拦截状态等共同规则；
// 具体兵种通过继承提供不同的属性与特殊行为。
class Enemy
{
public:
    Enemy(int id,
          EnemyType type,
          float maxHp,
          float speed,
          float armor,
          int bounty,
          int leakDamage,
          float meleeDps,
          float radius);
    virtual ~Enemy() = default;

    virtual QString displayName() const = 0;
    virtual float slowResistance() const { return 0.0f; }
    virtual void takeDamage(float amount, DamageType type);
    virtual void updateSpecial(float dt, GameWorld& world);
    virtual bool isEnraged() const { return enraged_; }

    void update(float dt, GameWorld& world);
    void placeAt(const QPointF& position, float facing);
    void bindRoute(int routeId, float routeLength);
    void applySlow(float percent, float duration);
    void setBlocked(bool blocked);

    int id() const { return id_; }
    EnemyType type() const { return type_; }
    int routeId() const { return routeId_; }

    float progress() const { return progress_; }
    float progressRatio() const;
    QPointF position() const { return position_; }
    float facing() const { return facing_; }
    float maxHp() const { return maxHp_; }
    float hp() const { return hp_; }
    float healthRatio() const { return maxHp_ > 0.0f ? hp_ / maxHp_ : 0.0f; }
    float armor() const { return armor_; }
    float speed() const { return speed_ * speedMultiplier_; }
    int bounty() const { return bounty_; }
    int leakDamage() const { return leakDamage_; }
    float meleeDps() const { return meleeDps_; }
    float radius() const { return radius_; }
    bool alive() const { return alive_; }
    bool leaked() const { return leaked_; }
    bool blocked() const { return blocked_; }
    bool slowed() const { return slowTimer_ > 0.0f; }
    float slowAmount() const { return slowPct_; }

protected:
    void healRaw(float amount);
    void applyRawDamage(float amount);
    void setSpeedMultiplier(float multiplier);

    bool enraged_ = false;

private:
    int id_;
    EnemyType type_;
    float maxHp_;
    float hp_;
    float speed_;
    float speedMultiplier_ = 1.0f;
    float armor_;
    int bounty_;
    int leakDamage_;
    float meleeDps_;
    float radius_;

    int routeId_ = 0;
    float routeLength_ = 1.0f;
    float progress_ = 0.0f;
    QPointF position_;
    float facing_ = 0.0f;
    float slowPct_ = 0.0f;
    float slowTimer_ = 0.0f;
    bool alive_ = true;
    bool leaked_ = false;
    bool blocked_ = false;
};

// 哥布林：速度快、血量低。
class GoblinEnemy : public Enemy
{
public:
    explicit GoblinEnemy(int id);
    QString displayName() const override;
};

// 兽人战士：中等血量，带少量护甲。
class OrcEnemy : public Enemy
{
public:
    explicit OrcEnemy(int id);
    QString displayName() const override;
};

// 座狼：高速突进单位。
class WargEnemy : public Enemy
{
public:
    explicit WargEnemy(int id);
    QString displayName() const override;
};

// 暗黑骑士：重甲单位，物理伤害被大幅减免。
class DarkKnightEnemy : public Enemy
{
public:
    explicit DarkKnightEnemy(int id);
    QString displayName() const override;
    float slowResistance() const override { return 0.15f; }
};

// 食人魔：血量高、会缓慢自愈。
class OgreEnemy : public Enemy
{
public:
    explicit OgreEnemy(int id);
    QString displayName() const override;
    void updateSpecial(float dt, GameWorld& world) override;
};

// 巨魔酋长：最终 Boss，血量较低时会狂暴加速。
class BossEnemy : public Enemy
{
public:
    explicit BossEnemy(int id);
    QString displayName() const override;
    float slowResistance() const override { return 0.35f; }
    void updateSpecial(float dt, GameWorld& world) override;
};

std::unique_ptr<Enemy> createEnemy(EnemyType type, int id);
const std::vector<EnemyType>& allEnemyTypes();
