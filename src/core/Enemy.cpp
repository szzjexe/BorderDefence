#include "Enemy.h"

#include "GameWorld.h"

namespace
{
constexpr float kGoblinHp = 45.0f;
constexpr float kOrcHp = 110.0f;
constexpr float kWargHp = 80.0f;
constexpr float kDarkKnightHp = 190.0f;
constexpr float kOgreHp = 340.0f;
constexpr float kBossHp = 1000.0f;
}

Enemy::Enemy(int id,
             EnemyType type,
             float maxHp,
             float speed,
             float armor,
             int bounty,
             int leakDamage,
             float meleeDps,
             float radius)
    : id_(id)
    , type_(type)
    , maxHp_(maxHp)
    , hp_(maxHp)
    , speed_(speed)
    , armor_(armor)
    , bounty_(bounty)
    , leakDamage_(leakDamage)
    , meleeDps_(meleeDps)
    , radius_(radius)
{
}

void Enemy::placeAt(const QPointF& position, float facing)
{
    position_ = position;
    facing_ = facing;
}

void Enemy::bindRoute(int routeId, float routeLength)
{
    routeId_ = routeId;
    routeLength_ = qMax(1.0f, routeLength);
}

float Enemy::progressRatio() const
{
    if (routeLength_ <= 0.0f)
        return 0.0f;
    return qBound(0.0f, progress_ / routeLength_, 1.0f);
}

void Enemy::applySlow(float percent, float duration)
{
    if (!alive_ || percent <= 0.0f || duration <= 0.0f)
        return;

    const float effective = qBound(0.0f, percent * (1.0f - slowResistance()), 0.8f);
    if (effective > slowPct_) {
        slowPct_ = effective;
    }
    slowTimer_ = qMax(slowTimer_, duration);
}

void Enemy::setBlocked(bool blocked)
{
    blocked_ = blocked;
}

void Enemy::takeDamage(float amount, DamageType type)
{
    if (!alive_ || amount <= 0.0f)
        return;

    float finalDamage = amount;
    if (type == DamageType::Physical)
        finalDamage *= (1.0f - qBound(0.0f, armor_, 0.9f));

    applyRawDamage(finalDamage);
}

void Enemy::applyRawDamage(float amount)
{
    if (amount <= 0.0f || !alive_)
        return;

    hp_ = qMax(0.0f, hp_ - amount);
    if (hp_ <= 0.0f) {
        alive_ = false;
    }
}

void Enemy::healRaw(float amount)
{
    if (!alive_ || amount <= 0.0f)
        return;
    hp_ = qMin(maxHp_, hp_ + amount);
}

void Enemy::setSpeedMultiplier(float multiplier)
{
    speedMultiplier_ = qMax(0.1f, multiplier);
}

void Enemy::updateSpecial(float /*dt*/, GameWorld& /*world*/)
{
    // 默认没有特殊能力，由具体兵种按需覆盖。
}

void Enemy::update(float dt, GameWorld& world)
{
    if (!alive_)
        return;

    if (slowTimer_ > 0.0f) {
        slowTimer_ -= dt;
        if (slowTimer_ <= 0.0f) {
            slowTimer_ = 0.0f;
            slowPct_ = 0.0f;
        }
    }

    updateSpecial(dt, world);
    if (!alive_)
        return;

    // 被士兵拦截时停在原地，但仍会继续受到减速与特殊能力的影响。
    if (blocked_)
        return;

    const float effectiveSpeed = speed_ * speedMultiplier_ * (1.0f - slowPct_);
    progress_ += effectiveSpeed * dt;

    const BattlePath& path = world.map().route(routeId_);
    if (progress_ >= path.totalLength()) {
        leaked_ = true;
        alive_ = false;
        world.onEnemyLeaked(*this);
        return;
    }

    position_ = path.pointAt(progress_);
    facing_ = path.directionAt(progress_);
}

// ---------------------------------------------------------------------------
// 具体兵种
// ---------------------------------------------------------------------------

GoblinEnemy::GoblinEnemy(int id)
    : Enemy(id, EnemyType::Goblin, kGoblinHp, 55.0f, 0.0f, 6, 1, 6.0f, 11.0f)
{
}

QString GoblinEnemy::displayName() const
{
    return QStringLiteral("哥布林斥候");
}

OrcEnemy::OrcEnemy(int id)
    : Enemy(id, EnemyType::Orc, kOrcHp, 42.0f, 0.15f, 11, 1, 12.0f, 15.0f)
{
}

QString OrcEnemy::displayName() const
{
    return QStringLiteral("兽人战士");
}

WargEnemy::WargEnemy(int id)
    : Enemy(id, EnemyType::Warg, kWargHp, 88.0f, 0.0f, 9, 1, 9.0f, 13.0f)
{
}

QString WargEnemy::displayName() const
{
    return QStringLiteral("座狼");
}

DarkKnightEnemy::DarkKnightEnemy(int id)
    : Enemy(id, EnemyType::DarkKnight, kDarkKnightHp, 36.0f, 0.5f, 17, 1, 16.0f, 17.0f)
{
}

QString DarkKnightEnemy::displayName() const
{
    return QStringLiteral("暗黑骑士");
}

OgreEnemy::OgreEnemy(int id)
    : Enemy(id, EnemyType::Ogre, kOgreHp, 27.0f, 0.15f, 26, 2, 22.0f, 22.0f)
{
}

QString OgreEnemy::displayName() const
{
    return QStringLiteral("食人魔");
}

void OgreEnemy::updateSpecial(float dt, GameWorld& /*world*/)
{
    // 食人魔在存活期间缓慢回复生命，迫使玩家不能只靠零散输出磨血。
    if (hp() < maxHp())
        healRaw(9.0f * dt);
}

QString BossEnemy::displayName() const
{
    return QStringLiteral("巨魔酋长");
}

BossEnemy::BossEnemy(int id)
    : Enemy(id, EnemyType::Boss, kBossHp, 25.0f, 0.25f, 120, 5, 38.0f, 28.0f)
{
}

void BossEnemy::updateSpecial(float dt, GameWorld& world)
{
    Q_UNUSED(dt);

    if (!enraged_ && healthRatio() < 0.35f) {
        enraged_ = true;
        setSpeedMultiplier(1.35f);
        world.addEffect(EffectType::BossEnrage,
                        position(),
                        0.9f,
                        QColor(220, 65, 55),
                        76.0f,
                        QStringLiteral("狂怒！"));
    }
}

std::unique_ptr<Enemy> createEnemy(EnemyType type, int id)
{
    switch (type) {
    case EnemyType::Goblin:
        return std::make_unique<GoblinEnemy>(id);
    case EnemyType::Orc:
        return std::make_unique<OrcEnemy>(id);
    case EnemyType::Warg:
        return std::make_unique<WargEnemy>(id);
    case EnemyType::DarkKnight:
        return std::make_unique<DarkKnightEnemy>(id);
    case EnemyType::Ogre:
        return std::make_unique<OgreEnemy>(id);
    case EnemyType::Boss:
        return std::make_unique<BossEnemy>(id);
    }
    return std::make_unique<GoblinEnemy>(id);
}

const std::vector<EnemyType>& allEnemyTypes()
{
    static const std::vector<EnemyType> types = {
        EnemyType::Goblin,
        EnemyType::Orc,
        EnemyType::Warg,
        EnemyType::DarkKnight,
        EnemyType::Ogre,
        EnemyType::Boss
    };
    return types;
}
