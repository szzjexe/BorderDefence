#pragma once

#include "GameTypes.h"

#include <QString>

#include <initializer_list>
#include <vector>

class GameWorld;

// 一波敌人中的某个出兵组。
struct SpawnGroup
{
    EnemyType type = EnemyType::Goblin;
    int count = 0;
    float interval = 1.0f;   // 同组敌人之间的间隔
    float startDelay = 0.0f; // 本组相对于波次开始的时间
    int route = 0;           // 该组从哪条路线出生
};

struct WaveDef
{
    QString title;
    std::vector<SpawnGroup> groups;
    int clearBonus = 0;
};

struct EnemyWaveCount
{
    EnemyType type = EnemyType::Goblin;
    int count = 0;
};

// 下一波各条出兵路线的兵力统计，用于地图上的预警标签。
struct RouteWaveSummary
{
    int route = 0;
    int count = 0;
    std::vector<EnemyWaveCount> enemies;
};

// 波次管理器：数据驱动地记录每一波的敌人组合与出兵节奏。
class WaveManager
{
public:
    WaveManager();

    void loadLevel(int levelIndex);
    void reset();
    bool startNextWave();
    void update(float dt, GameWorld& world);
    int finishCurrentWave();

    bool canStartNextWave() const;
    bool isActive() const { return active_; }
    bool allSpawned() const;
    bool allWavesDone() const { return completedWaves_ >= static_cast<int>(waves_.size()); }
    int completedWaves() const { return completedWaves_; }
    int displayWaveNumber() const;
    int totalWaves() const { return static_cast<int>(waves_.size()); }
    int remainingToSpawn() const;
    int currentClearBonus() const;
    QString currentWaveTitle() const;
    const WaveDef& waveAt(int index) const;
    float elapsed() const { return elapsed_; }

    // 准备阶段返回下一波会使用的路线编号，用于地图上的出兵预警标识。
    std::vector<int> upcomingRoutes() const;
    // 准备阶段返回下一波每条路线的出兵数量。
    std::vector<RouteWaveSummary> upcomingRouteCounts() const;

private:
    void buildWaves(int levelIndex);
    void buildLevel1Waves();
    void buildLevel2Waves();
    void buildLevel3Waves();
    void addWave(const QString& title,
                 int bonus,
                 std::initializer_list<SpawnGroup> groups);

    std::vector<WaveDef> waves_;
    int levelIndex_ = 0;
    int completedWaves_ = 0;
    bool active_ = false;
    int activeIndex_ = -1;
    float elapsed_ = 0.0f;
    std::vector<int> spawned_;
};
