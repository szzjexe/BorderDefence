#include "GameWorld.h"

#include "Projectile.h"

#include <QtGlobal>

#include <algorithm>
#include <limits>

GameWorld::GameWorld()
{
    loadLevel(0);
}

GameWorld::~GameWorld() = default;

void GameWorld::createPads()
{
    pads_.clear();
    const std::vector<QPointF>& positions = map_.pads();
    pads_.reserve(positions.size());
    for (const QPointF& position : positions)
        pads_.push_back(Pad{position, nullptr});
}

void GameWorld::loadLevel(int levelIndex)
{
    if (levelIndex < 0 || levelIndex >= levelCount())
        levelIndex = 0;

    currentLevel_ = levelIndex;
    map_.loadLevel(currentLevel_);
    waves_.loadLevel(currentLevel_);
    reset();

    showMessage(QStringLiteral("第 %1 关 · %2")
                    .arg(currentLevel_ + 1)
                    .arg(map_.levelName()),
                2.4f);
}

void GameWorld::reset()
{
    enemies_.clear();
    projectiles_.clear();
    effects_.clear();
    waves_.reset();
    createPads();

    state_ = GameState::Preparing;
    gold_ = GameConfig::kStartGold;
    lives_ = GameConfig::kStartLives;
    kills_ = 0;
    nextEnemyId_ = 1;
    message_.clear();
    messageTimer_ = 0.0f;
}

void GameWorld::update(float dt)
{
    if (dt <= 0.0f)
        return;

    updateEffects(dt);
    if (messageTimer_ > 0.0f)
        messageTimer_ = qMax(0.0f, messageTimer_ - dt);

    if (state_ == GameState::Victory || state_ == GameState::Defeat)
        return;

    // 新的一帧先清空上一帧的拦截状态，再由兵营士兵重新标记。
    for (auto& enemy : enemies_)
        enemy->setBlocked(false);

    // 先出兵，再进行塔、敌人与弹道的更新。
    waves_.update(dt, *this);

    for (auto& pad : pads_) {
        if (pad.tower)
            pad.tower->update(dt, *this);
    }

    for (auto& enemy : enemies_) {
        if (enemy->alive())
            enemy->update(dt, *this);
    }

    for (auto& projectile : projectiles_) {
        if (!projectile->finished())
            projectile->update(dt, *this);
    }

    sweepEnemies();
    removeFinishedProjectiles();
    checkWaveState();
}

void GameWorld::updateEffects(float dt)
{
    for (VisualEffect& effect : effects_)
        effect.age += dt;

    effects_.erase(std::remove_if(effects_.begin(),
                                  effects_.end(),
                                  [](const VisualEffect& effect) {
                                      return effect.age >= effect.duration;
                                  }),
                   effects_.end());
}

void GameWorld::sweepEnemies()
{
    for (auto it = enemies_.begin(); it != enemies_.end();) {
        Enemy* enemy = it->get();

        if (enemy->leaked()) {
            it = enemies_.erase(it);
            continue;
        }

        if (!enemy->alive()) {
            const int reward = enemy->bounty();
            const QPointF position = enemy->position();
            const float radius = enemy->radius();

            gold_ += reward;
            ++kills_;
            addEffect(EffectType::GoldText,
                      position + QPointF(0, -radius - 8),
                      0.95f,
                      QColor(255, 212, 96),
                      0.0f,
                      QStringLiteral("+%1").arg(reward));
            addEffect(EffectType::DeathPuff,
                      position,
                      0.55f,
                      QColor(190, 180, 160),
                      radius);
            it = enemies_.erase(it);
            continue;
        }

        ++it;
    }
}

void GameWorld::removeFinishedProjectiles()
{
    projectiles_.erase(std::remove_if(projectiles_.begin(),
                                      projectiles_.end(),
                                      [](const std::unique_ptr<Projectile>& projectile) {
                                          return projectile->finished();
                                      }),
                       projectiles_.end());
}

void GameWorld::checkWaveState()
{
    if (state_ != GameState::Fighting)
        return;
    if (!waves_.isActive() || !waves_.allSpawned() || !enemies_.empty())
        return;

    const int waveNumber = waves_.displayWaveNumber();
    const int bonus = waves_.finishCurrentWave();
    gold_ += bonus;

    addEffect(EffectType::WaveCleared,
              QPointF(GameConfig::kFieldWidth * 0.5f, 200.0f),
              1.7f,
              QColor(255, 225, 160),
              0.0f,
              QStringLiteral("第 %1 波清除 · 奖励 %2 金币").arg(waveNumber).arg(bonus));

    if (waves_.allWavesDone()) {
        state_ = GameState::Victory;
        addEffect(EffectType::WaveCleared,
                  QPointF(GameConfig::kFieldWidth * 0.5f, 270.0f),
                  2.6f,
                  QColor(255, 220, 110),
                  0.0f,
                  QStringLiteral("边境守住了！"));
    } else {
        state_ = GameState::Preparing;
    }
}

int GameWorld::enemiesRemaining() const
{
    int remaining = static_cast<int>(enemies_.size());
    if (waves_.isActive())
        remaining += waves_.remainingToSpawn();
    return remaining;
}

bool GameWorld::canStartNextWave() const
{
    return state_ == GameState::Preparing && waves_.canStartNextWave();
}

Tower* GameWorld::towerAt(int padIndex) const
{
    if (padIndex < 0 || padIndex >= static_cast<int>(pads_.size()))
        return nullptr;
    return pads_[padIndex].tower.get();
}

Enemy* GameWorld::enemyById(int id) const
{
    if (id < 0)
        return nullptr;

    for (const auto& enemy : enemies_) {
        if (enemy->id() == id)
            return enemy.get();
    }
    return nullptr;
}

bool GameWorld::startNextWave()
{
    if (state_ == GameState::Victory || state_ == GameState::Defeat)
        return false;
    if (state_ == GameState::Fighting) {
        showMessage(QStringLiteral("当前波次尚未结束"));
        return false;
    }
    if (!waves_.startNextWave())
        return false;

    state_ = GameState::Fighting;
    messageTimer_ = 0.0f;
    addEffect(EffectType::WaveAnnouncement,
              QPointF(GameConfig::kFieldWidth * 0.5f, 150.0f),
              1.7f,
              QColor(255, 230, 175),
              0.0f,
              QStringLiteral("第 %1 波 · %2")
                  .arg(waves_.displayWaveNumber())
                  .arg(waves_.currentWaveTitle()));
    return true;
}

bool GameWorld::buildTower(int padIndex, TowerType type)
{
    if (isGameOver()) {
        showMessage(QStringLiteral("游戏已经结束，请重新开始"));
        return false;
    }
    if (padIndex < 0 || padIndex >= static_cast<int>(pads_.size()))
        return false;

    Pad& pad = pads_[padIndex];
    if (pad.tower) {
        showMessage(QStringLiteral("这个建造点已经有防御塔了"));
        return false;
    }

    const int cost = buildCostFor(type);
    if (gold_ < cost) {
        showMessage(QStringLiteral("金币不足，建造需要 %1 金币").arg(cost));
        return false;
    }

    std::unique_ptr<Tower> tower;
    switch (type) {
    case TowerType::Archer:
        tower = std::make_unique<ArcherTower>(padIndex, pad.position);
        break;
    case TowerType::Mage:
        tower = std::make_unique<MageTower>(padIndex, pad.position);
        break;
    case TowerType::Artillery:
        tower = std::make_unique<ArtilleryTower>(padIndex, pad.position);
        break;
    case TowerType::Barracks: {
        const QPointF rallyPoint = map_.nearestPoint(pad.position);
        tower = std::make_unique<BarracksTower>(padIndex, pad.position, rallyPoint);
        break;
    }
    }

    if (!tower)
        return false;

    gold_ -= cost;
    pad.tower = std::move(tower);

    addEffect(EffectType::HitSpark,
              pad.position,
              0.42f,
              QColor(255, 230, 150),
              36.0f);
    addEffect(EffectType::GoldText,
              pad.position + QPointF(0, -34),
              0.95f,
              QColor(255, 180, 86),
              0.0f,
              QStringLiteral("-%1").arg(cost));
    return true;
}

bool GameWorld::upgradeTower(int padIndex)
{
    if (isGameOver()) {
        showMessage(QStringLiteral("游戏已经结束，请重新开始"));
        return false;
    }

    Tower* tower = towerAt(padIndex);
    if (!tower)
        return false;

    if (tower->maxed()) {
        showMessage(QStringLiteral("这座防御塔已经达到最高等级"));
        return false;
    }

    const int cost = tower->upgradeCost();
    if (gold_ < cost) {
        showMessage(QStringLiteral("金币不足，升级需要 %1 金币").arg(cost));
        return false;
    }

    gold_ -= cost;
    tower->upgradeTower();

    addEffect(EffectType::GoldText,
              tower->position() + QPointF(0, -42),
              0.95f,
              QColor(255, 196, 92),
              0.0f,
              QStringLiteral("升级 -%1").arg(cost));
    addEffect(EffectType::HitSpark,
              tower->position(),
              0.45f,
              QColor(255, 230, 150),
              40.0f);
    return true;
}

bool GameWorld::sellTower(int padIndex)
{
    if (isGameOver())
        return false;
    if (padIndex < 0 || padIndex >= static_cast<int>(pads_.size()))
        return false;

    Pad& pad = pads_[padIndex];
    if (!pad.tower)
        return false;

    const int value = pad.tower->sellValue();
    const QPointF position = pad.position;
    pad.tower.reset();
    gold_ += value;

    addEffect(EffectType::GoldText,
              position + QPointF(0, -30),
              0.95f,
              QColor(255, 214, 120),
              0.0f,
              QStringLiteral("+%1").arg(value));
    return true;
}

void GameWorld::spawnEnemy(EnemyType type, int routeId)
{
    if (!map_.hasRoute(routeId))
        routeId = 0;

    const BattlePath& route = map_.route(routeId);
    std::unique_ptr<Enemy> enemy = createEnemy(type, nextEnemyId_++);
    enemy->bindRoute(routeId, route.totalLength());
    enemy->placeAt(route.pointAt(0.0f), route.directionAt(0.0f));
    enemies_.push_back(std::move(enemy));
}

void GameWorld::addProjectile(std::unique_ptr<Projectile> projectile)
{
    if (projectile)
        projectiles_.push_back(std::move(projectile));
}

void GameWorld::dealAreaDamage(const QPointF& center, float radius, float damage, DamageType type)
{
    for (auto& enemy : enemies_) {
        if (!enemy->alive() || enemy->leaked())
            continue;
        const float effectiveRadius = radius + enemy->radius() * 0.2f;
        if (distanceBetween(center, enemy->position()) <= effectiveRadius)
            enemy->takeDamage(damage, type);
    }
}

void GameWorld::onEnemyLeaked(const Enemy& enemy)
{
    if (state_ == GameState::Victory || state_ == GameState::Defeat)
        return;

    lives_ = qMax(0, lives_ - enemy.leakDamage());
    QString leakText = QStringLiteral("生命 -%1").arg(enemy.leakDamage());
    if (map_.goalCount() > 1) {
        const int goalId = map_.routeGoal(enemy.routeId());
        leakText = QStringLiteral("%1受袭 · 生命 -%2")
                       .arg(map_.goalName(goalId))
                       .arg(enemy.leakDamage());
    }
    addEffect(EffectType::Leak,
              enemy.position() + QPointF(0, -enemy.radius() - 6),
              1.05f,
              QColor(255, 92, 80),
              0.0f,
              leakText);

    if (lives_ <= 0) {
        lives_ = 0;
        state_ = GameState::Defeat;
    }
}

void GameWorld::addEffect(EffectType type,
                          const QPointF& position,
                          float duration,
                          const QColor& color,
                          float radius,
                          const QString& text)
{
    VisualEffect effect;
    effect.type = type;
    effect.position = position;
    effect.duration = qMax(0.05f, duration);
    effect.color = color;
    effect.radius = radius;
    effect.text = text;
    effects_.push_back(effect);
}

void GameWorld::showMessage(const QString& text, float seconds)
{
    message_ = text;
    messageTimer_ = qMax(0.1f, seconds);
}
