#pragma once

#include "BattleMap.h"
#include "Enemy.h"
#include "GameTypes.h"
#include "Tower.h"
#include "WaveManager.h"

#include <QPointF>
#include <QString>

#include <memory>
#include <vector>

class Projectile;

// 游戏世界 / 业务控制器。
// 持有地图、敌人、防御塔、弹道与波次，并实现建造、升级、出售、结算等核心规则。
class GameWorld
{
public:
    struct Pad
    {
        QPointF position;
        std::unique_ptr<Tower> tower;
    };

    GameWorld();
    ~GameWorld();

    void loadLevel(int levelIndex);
    void reset();
    void update(float dt);

    int currentLevel() const { return currentLevel_; }
    int levelCount() const { return 3; }
    bool hasNextLevel() const { return currentLevel_ + 1 < levelCount(); }
    QString levelName() const { return map_.levelName(); }

    const BattleMap& map() const { return map_; }
    const WaveManager& waves() const { return waves_; }
    const std::vector<Pad>& pads() const { return pads_; }
    const std::vector<std::unique_ptr<Enemy>>& enemies() const { return enemies_; }
    const std::vector<std::unique_ptr<Projectile>>& projectiles() const { return projectiles_; }
    const std::vector<VisualEffect>& effects() const { return effects_; }

    GameState state() const { return state_; }
    bool isGameOver() const { return state_ == GameState::Victory || state_ == GameState::Defeat; }
    bool isVictory() const { return state_ == GameState::Victory; }
    int gold() const { return gold_; }
    int lives() const { return lives_; }
    int kills() const { return kills_; }
    int enemiesRemaining() const;
    bool canStartNextWave() const;

    Tower* towerAt(int padIndex) const;
    Enemy* enemyById(int id) const;

    QString message() const { return message_; }
    float messageTimer() const { return messageTimer_; }

    bool startNextWave();
    bool buildTower(int padIndex, TowerType type);
    bool upgradeTower(int padIndex);
    bool sellTower(int padIndex);

    void spawnEnemy(EnemyType type, int routeId);
    void addProjectile(std::unique_ptr<Projectile> projectile);
    void dealAreaDamage(const QPointF& center, float radius, float damage, DamageType type);
    void onEnemyLeaked(const Enemy& enemy);
    void addEffect(EffectType type,
                   const QPointF& position,
                   float duration = 0.6f,
                   const QColor& color = QColor(),
                   float radius = 0.0f,
                   const QString& text = QString());
    void showMessage(const QString& text, float seconds = 2.0f);

private:
    void createPads();
    void updateEffects(float dt);
    void sweepEnemies();
    void removeFinishedProjectiles();
    void checkWaveState();

    BattleMap map_;
    WaveManager waves_;
    std::vector<Pad> pads_;
    std::vector<std::unique_ptr<Enemy>> enemies_;
    std::vector<std::unique_ptr<Projectile>> projectiles_;
    std::vector<VisualEffect> effects_;

    GameState state_ = GameState::Preparing;
    int currentLevel_ = 0;
    int gold_ = GameConfig::kStartGold;
    int lives_ = GameConfig::kStartLives;
    int kills_ = 0;
    int nextEnemyId_ = 1;
    QString message_;
    float messageTimer_ = 0.0f;
};
