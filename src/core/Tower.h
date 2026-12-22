#pragma once

#include "GameTypes.h"
#include "Soldier.h"

#include <QPointF>
#include <QString>
#include <QtGlobal>

#include <vector>

class Enemy;
class GameWorld;

// 防御塔抽象基类：封装等级、造价、射程、升级与出售等所有塔共有的规则。
class Tower
{
public:
    Tower(TowerType type, int padIndex, const QPointF& position);
    virtual ~Tower() = default;

    virtual QString displayName() const = 0;
    virtual QString description() const = 0;
    virtual QString statsText() const = 0;
    virtual int upgradeCost() const = 0;
    virtual float damage() const = 0;
    virtual float attackRate() const = 0;
    virtual void update(float dt, GameWorld& world) = 0;

    // 射程指示圈的圆心：普通塔即塔自身位置，兵营则为集结点。
    virtual QPointF auraCenter() const { return position_; }

    TowerType type() const { return type_; }
    int padIndex() const { return padIndex_; }
    QPointF position() const { return position_; }
    int level() const { return level_; }
    bool maxed() const { return level_ >= GameConfig::kMaxTowerLevel; }
    float range() const { return range_; }
    int totalInvested() const { return totalInvested_; }
    int sellValue() const;
    float aimAngle() const { return aimAngle_; }
    float flash() const { return flash_; }

    bool upgradeTower();

protected:
    virtual void refreshStats() = 0;
    void setRange(float range) { range_ = range; }

    float range_ = 100.0f;
    float aimAngle_ = 0.0f;
    float flash_ = 0.0f;

private:
    TowerType type_;
    int padIndex_;
    QPointF position_;
    int level_ = 1;
    int totalInvested_ = 0;
};

// 远程防御塔基类：统一处理索敌、冷却与炮口朝向。
class ShootingTower : public Tower
{
public:
    ShootingTower(TowerType type, int padIndex, const QPointF& position);

    void update(float dt, GameWorld& world) override;
    float damage() const override { return damage_; }
    float attackRate() const override { return fireRate_; }

protected:
    virtual void fire(Enemy* target, GameWorld& world) = 0;
    virtual Enemy* chooseTarget(GameWorld& world) const;

    float damage_ = 0.0f;
    float fireRate_ = 1.0f;
    float cooldown_ = 0.0f;
    int targetId_ = -1;
};

class ArcherTower : public ShootingTower
{
public:
    ArcherTower(int padIndex, const QPointF& position);
    QString displayName() const override;
    QString description() const override;
    QString statsText() const override;
    int upgradeCost() const override;

protected:
    void refreshStats() override;
    void fire(Enemy* target, GameWorld& world) override;
};

class MageTower : public ShootingTower
{
public:
    MageTower(int padIndex, const QPointF& position);
    QString displayName() const override;
    QString description() const override;
    QString statsText() const override;
    int upgradeCost() const override;

protected:
    void refreshStats() override;
    void fire(Enemy* target, GameWorld& world) override;
    Enemy* chooseTarget(GameWorld& world) const override;

private:
    float slowPercent_ = 0.0f;
    float slowDuration_ = 0.0f;
};

class ArtilleryTower : public ShootingTower
{
public:
    ArtilleryTower(int padIndex, const QPointF& position);
    QString displayName() const override;
    QString description() const override;
    QString statsText() const override;
    int upgradeCost() const override;
    float splashRadius() const { return splashRadius_; }

protected:
    void refreshStats() override;
    void fire(Enemy* target, GameWorld& world) override;
    Enemy* chooseTarget(GameWorld& world) const override;

private:
    float splashRadius_ = 0.0f;
};

// 兵营：不直接发射弹道，而是训练士兵堵路，是所有塔中行为最特殊的一种。
class BarracksTower : public Tower
{
public:
    BarracksTower(int padIndex, const QPointF& position, const QPointF& rallyPoint);

    void update(float dt, GameWorld& world) override;
    QPointF auraCenter() const override { return rally_; }
    QString displayName() const override;
    QString description() const override;
    QString statsText() const override;
    int upgradeCost() const override;
    float damage() const override { return soldierDamage_; }
    float attackRate() const override { return 1.0f / qMax(0.05f, soldierInterval_); }

    QPointF rallyPoint() const { return rally_; }
    const std::vector<Soldier>& soldiers() const { return soldiers_; }

protected:
    void refreshStats() override;

private:
    void ensureSoldiers();
    QPointF homeFor(int index) const;

    QPointF rally_;
    int soldierCount_ = 2;
    float soldierHp_ = 90.0f;
    float soldierDamage_ = 9.0f;
    float soldierInterval_ = 0.9f;
    float respawnTime_ = 8.0f;
    std::vector<Soldier> soldiers_;
};

// 建造界面需要的静态配置。
int buildCostFor(TowerType type);
QString towerNameFor(TowerType type);
QString towerTaglineFor(TowerType type);
float towerBaseRangeFor(TowerType type);
