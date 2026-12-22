#include "Tower.h"

#include "Enemy.h"
#include "GameWorld.h"
#include "Projectile.h"

#include <QtGlobal>

#include <cmath>
#include <memory>

// ---------------------------------------------------------------------------
// 静态配置：与具体塔类一一对应，供建造面板显示
// ---------------------------------------------------------------------------

int buildCostFor(TowerType type)
{
    switch (type) {
    case TowerType::Archer:
        return 70;
    case TowerType::Mage:
        return 100;
    case TowerType::Artillery:
        return 120;
    case TowerType::Barracks:
        return 90;
    }
    return 0;
}

QString towerNameFor(TowerType type)
{
    switch (type) {
    case TowerType::Archer:
        return QStringLiteral("弓箭塔");
    case TowerType::Mage:
        return QStringLiteral("法师塔");
    case TowerType::Artillery:
        return QStringLiteral("火炮塔");
    case TowerType::Barracks:
        return QStringLiteral("兵营");
    }
    return QStringLiteral("防御塔");
}

QString towerTaglineFor(TowerType type)
{
    switch (type) {
    case TowerType::Archer:
        return QStringLiteral("单体物理 · 射程优秀");
    case TowerType::Mage:
        return QStringLiteral("魔法穿透 · 减速敌人");
    case TowerType::Artillery:
        return QStringLiteral("范围爆炸 · 清理密集敌群");
    case TowerType::Barracks:
        return QStringLiteral("训练士兵 · 拦截敌人");
    }
    return {};
}

float towerBaseRangeFor(TowerType type)
{
    switch (type) {
    case TowerType::Archer:
        return 150.0f;
    case TowerType::Mage:
        return 140.0f;
    case TowerType::Artillery:
        return 140.0f;
    case TowerType::Barracks:
        return 85.0f;
    }
    return 100.0f;
}

// ---------------------------------------------------------------------------
// Tower 基类
// ---------------------------------------------------------------------------

Tower::Tower(TowerType type, int padIndex, const QPointF& position)
    : type_(type)
    , padIndex_(padIndex)
    , position_(position)
    , totalInvested_(buildCostFor(type))
{
}

int Tower::sellValue() const
{
    return totalInvested_ * 70 / 100;
}

bool Tower::upgradeTower()
{
    if (maxed())
        return false;

    totalInvested_ += upgradeCost();
    ++level_;
    refreshStats();
    return true;
}

// ---------------------------------------------------------------------------
// ShootingTower：远程塔通用逻辑
// ---------------------------------------------------------------------------

ShootingTower::ShootingTower(TowerType type, int padIndex, const QPointF& position)
    : Tower(type, padIndex, position)
{
}

void ShootingTower::update(float dt, GameWorld& world)
{
    flash_ = qMax(0.0f, flash_ - dt);
    cooldown_ = qMax(0.0f, cooldown_ - dt);

    Enemy* target = world.enemyById(targetId_);
    if (target) {
        const bool invalid = !target->alive() || target->leaked()
                             || distanceBetween(position(), target->position()) > range_;
        if (invalid) {
            target = nullptr;
            targetId_ = -1;
        }
    }

    if (!target) {
        target = chooseTarget(world);
        targetId_ = target ? target->id() : -1;
    }

    if (!target)
        return;

    const QPointF toTarget = target->position() - position();
    aimAngle_ = static_cast<float>(std::atan2(toTarget.y(), toTarget.x()));

    if (cooldown_ <= 0.0f) {
        fire(target, world);
        cooldown_ = 1.0f / qMax(0.05f, fireRate_);
        flash_ = 0.14f;
    }
}

Enemy* ShootingTower::chooseTarget(GameWorld& world) const
{
    Enemy* best = nullptr;
    float bestProgress = -1.0f;

    for (const auto& enemy : world.enemies()) {
        if (!enemy || !enemy->alive() || enemy->leaked())
            continue;
        if (distanceBetween(position(), enemy->position()) > range_)
            continue;
        if (enemy->progressRatio() > bestProgress) {
            bestProgress = enemy->progressRatio();
            best = enemy.get();
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
// 弓箭塔
// ---------------------------------------------------------------------------

ArcherTower::ArcherTower(int padIndex, const QPointF& position)
    : ShootingTower(TowerType::Archer, padIndex, position)
{
    refreshStats();
}

QString ArcherTower::displayName() const
{
    return towerNameFor(TowerType::Archer);
}

QString ArcherTower::description() const
{
    return QStringLiteral("射速稳定的单体物理防御塔，升级后拥有更远的射程和更高的爆发。");
}

QString ArcherTower::statsText() const
{
    return QStringLiteral("物理伤害 %1 · 射速 %2 次/秒 · 射程 %3")
        .arg(qRound(damage_))
        .arg(attackRate(), 0, 'f', 2)
        .arg(qRound(range_));
}

int ArcherTower::upgradeCost() const
{
    static const int costs[2] = {85, 125};
    return level() < GameConfig::kMaxTowerLevel ? costs[level() - 1] : 0;
}

void ArcherTower::refreshStats()
{
    static const float ranges[3] = {150.0f, 165.0f, 182.0f};
    static const float damages[3] = {15.0f, 24.0f, 36.0f};
    static const float rates[3] = {1.35f, 1.55f, 1.75f};

    const int index = qBound(0, level() - 1, 2);
    setRange(ranges[index]);
    damage_ = damages[index];
    fireRate_ = rates[index];
}

void ArcherTower::fire(Enemy* target, GameWorld& world)
{
    world.addProjectile(std::make_unique<ArrowProjectile>(target->id(),
                                                           position() + QPointF(0, -18),
                                                           damage_,
                                                           640.0f));
}

// ---------------------------------------------------------------------------
// 法师塔
// ---------------------------------------------------------------------------

MageTower::MageTower(int padIndex, const QPointF& position)
    : ShootingTower(TowerType::Mage, padIndex, position)
{
    refreshStats();
}

QString MageTower::displayName() const
{
    return towerNameFor(TowerType::Mage);
}

QString MageTower::description() const
{
    return QStringLiteral("奥术飞弹无视护甲并持续减速目标，是处理重甲骑士与高血量怪物的关键。");
}

QString MageTower::statsText() const
{
    return QStringLiteral("魔法伤害 %1 · 射速 %2 次/秒 · 减速 %3% · 射程 %4")
        .arg(qRound(damage_))
        .arg(attackRate(), 0, 'f', 2)
        .arg(qRound(slowPercent_ * 100.0f))
        .arg(qRound(range_));
}

int MageTower::upgradeCost() const
{
    static const int costs[2] = {115, 165};
    return level() < GameConfig::kMaxTowerLevel ? costs[level() - 1] : 0;
}

void MageTower::refreshStats()
{
    static const float ranges[3] = {140.0f, 152.0f, 170.0f};
    static const float damages[3] = {26.0f, 40.0f, 62.0f};
    static const float rates[3] = {0.80f, 0.90f, 1.00f};
    static const float slows[3] = {0.25f, 0.30f, 0.35f};
    static const float slowDurations[3] = {1.2f, 1.4f, 1.6f};

    const int index = qBound(0, level() - 1, 2);
    setRange(ranges[index]);
    damage_ = damages[index];
    fireRate_ = rates[index];
    slowPercent_ = slows[index];
    slowDuration_ = slowDurations[index];
}

Enemy* MageTower::chooseTarget(GameWorld& world) const
{
    // 法师塔优先攻击尚未被减速的敌人，避免减速效果浪费在同一个目标上。
    Enemy* best = nullptr;
    Enemy* fallback = nullptr;
    float bestProgress = -1.0f;
    float fallbackProgress = -1.0f;

    for (const auto& enemy : world.enemies()) {
        if (!enemy || !enemy->alive() || enemy->leaked())
            continue;
        if (distanceBetween(position(), enemy->position()) > range_)
            continue;

        if (!enemy->slowed() && enemy->progressRatio() > bestProgress) {
            bestProgress = enemy->progressRatio();
            best = enemy.get();
        }
        if (enemy->progressRatio() > fallbackProgress) {
            fallbackProgress = enemy->progressRatio();
            fallback = enemy.get();
        }
    }

    return best ? best : fallback;
}

void MageTower::fire(Enemy* target, GameWorld& world)
{
    world.addProjectile(std::make_unique<MagicProjectile>(target->id(),
                                                           position() + QPointF(0, -18),
                                                           damage_,
                                                           430.0f,
                                                           slowPercent_,
                                                           slowDuration_));
}

// ---------------------------------------------------------------------------
// 火炮塔
// ---------------------------------------------------------------------------

ArtilleryTower::ArtilleryTower(int padIndex, const QPointF& position)
    : ShootingTower(TowerType::Artillery, padIndex, position)
{
    refreshStats();
}

QString ArtilleryTower::displayName() const
{
    return towerNameFor(TowerType::Artillery);
}

QString ArtilleryTower::description() const
{
    return QStringLiteral("射速缓慢但可以轰炸一片区域，爆炸范围内的所有敌人都要承受伤害。");
}

QString ArtilleryTower::statsText() const
{
    return QStringLiteral("范围伤害 %1 · 射速 %2 次/秒 · 爆炸半径 %3 · 射程 %4")
        .arg(qRound(damage_))
        .arg(attackRate(), 0, 'f', 2)
        .arg(qRound(splashRadius_))
        .arg(qRound(range_));
}

int ArtilleryTower::upgradeCost() const
{
    static const int costs[2] = {140, 190};
    return level() < GameConfig::kMaxTowerLevel ? costs[level() - 1] : 0;
}

void ArtilleryTower::refreshStats()
{
    static const float ranges[3] = {140.0f, 150.0f, 165.0f};
    static const float damages[3] = {34.0f, 56.0f, 84.0f};
    static const float rates[3] = {0.50f, 0.55f, 0.60f};
    static const float splash[3] = {60.0f, 70.0f, 80.0f};

    const int index = qBound(0, level() - 1, 2);
    setRange(ranges[index]);
    damage_ = damages[index];
    fireRate_ = rates[index];
    splashRadius_ = splash[index];
}

Enemy* ArtilleryTower::chooseTarget(GameWorld& world) const
{
    // 火炮选择"爆炸范围内敌人数量最多"的点，形成群伤收益。
    Enemy* best = nullptr;
    int bestCount = -1;
    float bestProgress = -1.0f;

    for (const auto& candidate : world.enemies()) {
        if (!candidate || !candidate->alive() || candidate->leaked())
            continue;
        if (distanceBetween(position(), candidate->position()) > range_)
            continue;

        int count = 0;
        for (const auto& other : world.enemies()) {
            if (!other || !other->alive() || other->leaked())
                continue;
            if (distanceBetween(candidate->position(), other->position()) <= splashRadius_)
                ++count;
        }

        if (count > bestCount || (count == bestCount && candidate->progressRatio() > bestProgress)) {
            bestCount = count;
            bestProgress = candidate->progressRatio();
            best = candidate.get();
        }
    }
    return best;
}

void ArtilleryTower::fire(Enemy* target, GameWorld& world)
{
    world.addProjectile(std::make_unique<BombProjectile>(target->id(),
                                                           position() + QPointF(0, -18),
                                                           damage_,
                                                           360.0f,
                                                           splashRadius_));
}

// ---------------------------------------------------------------------------
// 兵营
// ---------------------------------------------------------------------------

BarracksTower::BarracksTower(int padIndex, const QPointF& position, const QPointF& rallyPoint)
    : Tower(TowerType::Barracks, padIndex, position)
    , rally_(rallyPoint)
{
    refreshStats();
}

QString BarracksTower::displayName() const
{
    return towerNameFor(TowerType::Barracks);
}

QString BarracksTower::description() const
{
    return QStringLiteral("训练士兵驻守在集结点，靠近道路拦截敌人。被拦截的敌人会停下脚步，为其他防御塔创造输出时间。");
}

QString BarracksTower::statsText() const
{
    return QStringLiteral("士兵 %1 · 士兵生命 %2 · 士兵伤害 %3 · 重生 %4 秒")
        .arg(soldiers_.size())
        .arg(qRound(soldierHp_))
        .arg(qRound(soldierDamage_))
        .arg(respawnTime_, 0, 'f', 1);
}

int BarracksTower::upgradeCost() const
{
    static const int costs[2] = {95, 140};
    return level() < GameConfig::kMaxTowerLevel ? costs[level() - 1] : 0;
}

QPointF BarracksTower::homeFor(int index) const
{
    if (index == 0)
        return rally_ + QPointF(-18, -12);
    if (index == 1)
        return rally_ + QPointF(18, -12);
    return rally_ + QPointF(0, 15);
}

void BarracksTower::refreshStats()
{
    static const int counts[3] = {2, 2, 3};
    static const float ranges[3] = {85.0f, 92.0f, 100.0f};
    static const float hps[3] = {90.0f, 130.0f, 180.0f};
    static const float damages[3] = {9.0f, 14.0f, 20.0f};
    static const float intervals[3] = {0.90f, 0.85f, 0.80f};
    static const float respawns[3] = {8.0f, 7.5f, 7.0f};

    const int index = qBound(0, level() - 1, 2);
    setRange(ranges[index]);
    soldierCount_ = counts[index];
    soldierHp_ = hps[index];
    soldierDamage_ = damages[index];
    soldierInterval_ = intervals[index];
    respawnTime_ = respawns[index];

    for (auto& soldier : soldiers_)
        soldier.applyUpgrade(soldierHp_, soldierDamage_, soldierInterval_, respawnTime_);
    ensureSoldiers();
}

void BarracksTower::ensureSoldiers()
{
    while (static_cast<int>(soldiers_.size()) < soldierCount_) {
        const int index = static_cast<int>(soldiers_.size());
        soldiers_.emplace_back(homeFor(index),
                               soldierHp_,
                               soldierDamage_,
                               soldierInterval_,
                               respawnTime_,
                               range_);
    }
}

void BarracksTower::update(float dt, GameWorld& world)
{
    flash_ = qMax(0.0f, flash_ - dt);
    for (auto& soldier : soldiers_)
        soldier.update(dt, world);
}
