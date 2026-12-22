#include "WaveManager.h"

#include "GameWorld.h"

#include <QtGlobal>

#include <algorithm>

WaveManager::WaveManager()
{
    loadLevel(0);
}

void WaveManager::loadLevel(int levelIndex)
{
    levelIndex_ = qBound(0, levelIndex, 2);
    buildWaves(levelIndex_);
    reset();
}

void WaveManager::reset()
{
    completedWaves_ = 0;
    active_ = false;
    activeIndex_ = -1;
    elapsed_ = 0.0f;
    spawned_.clear();
}

void WaveManager::addWave(const QString& title,
                          int bonus,
                          std::initializer_list<SpawnGroup> groups)
{
    WaveDef wave;
    wave.title = title;
    wave.clearBonus = bonus;
    wave.groups.assign(groups.begin(), groups.end());
    waves_.push_back(wave);
}

void WaveManager::buildWaves(int levelIndex)
{
    waves_.clear();
    if (levelIndex == 0)
        buildLevel1Waves();
    else if (levelIndex == 1)
        buildLevel2Waves();
    else
        buildLevel3Waves();
}

void WaveManager::buildLevel1Waves()
{
    // 第一关：单入口、10 波。改动 SpawnGroup 的数量、间隔或延迟即可调整难度。
    addWave(QStringLiteral("斥候试探"), 30, {
        {EnemyType::Goblin, 8, 0.80f, 0.0f}
    });

    addWave(QStringLiteral("兽人战团"), 35, {
        {EnemyType::Goblin, 6, 0.70f, 0.0f},
        {EnemyType::Orc, 4, 1.10f, 5.0f}
    });

    addWave(QStringLiteral("狼群袭来"), 40, {
        {EnemyType::Orc, 6, 1.00f, 0.0f},
        {EnemyType::Warg, 6, 0.55f, 7.0f}
    });

    addWave(QStringLiteral("黑甲先锋"), 45, {
        {EnemyType::Goblin, 10, 0.45f, 0.0f},
        {EnemyType::DarkKnight, 4, 1.45f, 6.0f}
    });

    addWave(QStringLiteral("暗夜突袭"), 50, {
        {EnemyType::Warg, 8, 0.55f, 0.0f},
        {EnemyType::Orc, 8, 0.90f, 6.0f}
    });

    addWave(QStringLiteral("食人魔出现"), 55, {
        {EnemyType::DarkKnight, 6, 1.30f, 0.0f},
        {EnemyType::Ogre, 2, 2.50f, 9.0f}
    });

    addWave(QStringLiteral("哥布林之潮"), 60, {
        {EnemyType::Goblin, 12, 0.40f, 0.0f},
        {EnemyType::Warg, 8, 0.50f, 5.0f},
        {EnemyType::Ogre, 3, 2.20f, 12.0f}
    });

    addWave(QStringLiteral("铁壁军团"), 65, {
        {EnemyType::Orc, 10, 0.80f, 0.0f},
        {EnemyType::DarkKnight, 8, 1.10f, 7.0f},
        {EnemyType::Ogre, 3, 2.30f, 14.0f}
    });

    addWave(QStringLiteral("全面进攻"), 70, {
        {EnemyType::Warg, 12, 0.45f, 0.0f},
        {EnemyType::DarkKnight, 10, 0.90f, 6.0f},
        {EnemyType::Ogre, 4, 1.80f, 14.0f}
    });

    addWave(QStringLiteral("巨魔酋长"), 75, {
        {EnemyType::Orc, 10, 0.75f, 0.0f},
        {EnemyType::DarkKnight, 6, 1.00f, 6.0f},
        {EnemyType::Ogre, 2, 2.20f, 12.0f},
        {EnemyType::Boss, 1, 2.00f, 15.0f}
    });
}

void WaveManager::buildLevel2Waves()
{
    // 第二关：北线（route 0）与南线（route 1）两个入口。
    // 第 1～3 波只使用北线；从第 4 波开始南线加入战斗。
    // 第 4 波的预警会在下一波按钮旁和地图入口同时显示北线、南线。
    addWave(QStringLiteral("北线哨探"), 30, {
        {EnemyType::Goblin, 8, 0.80f, 0.0f, 0}
    });

    addWave(QStringLiteral("兽人前哨"), 35, {
        {EnemyType::Goblin, 6, 0.70f, 0.0f, 0},
        {EnemyType::Orc, 4, 1.10f, 5.0f, 0}
    });

    addWave(QStringLiteral("狼影巡道"), 40, {
        {EnemyType::Orc, 6, 1.00f, 0.0f, 0},
        {EnemyType::Warg, 6, 0.55f, 7.0f, 0}
    });

    addWave(QStringLiteral("南线开启"), 45, {
        {EnemyType::Goblin, 5, 0.55f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.45f, 6.0f, 0},
        {EnemyType::Goblin, 5, 0.70f, 1.0f, 1}
    });

    addWave(QStringLiteral("双线狼烟"), 50, {
        {EnemyType::Warg, 4, 0.55f, 0.0f, 0},
        {EnemyType::Orc, 4, 1.00f, 6.0f, 0},
        {EnemyType::Warg, 4, 0.55f, 0.0f, 1},
        {EnemyType::Orc, 4, 1.00f, 6.0f, 1}
    });

    addWave(QStringLiteral("黑甲压境"), 55, {
        {EnemyType::DarkKnight, 3, 1.30f, 0.0f, 0},
        {EnemyType::Ogre, 1, 2.50f, 9.0f, 0},
        {EnemyType::DarkKnight, 3, 1.30f, 0.0f, 1},
        {EnemyType::Ogre, 1, 2.50f, 9.0f, 1}
    });

    addWave(QStringLiteral("分兵合围"), 60, {
        {EnemyType::Goblin, 6, 0.40f, 0.0f, 0},
        {EnemyType::Warg, 4, 0.50f, 5.0f, 0},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 0},
        {EnemyType::Goblin, 6, 0.40f, 0.0f, 1},
        {EnemyType::Warg, 4, 0.50f, 5.0f, 1},
        {EnemyType::Ogre, 1, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("铁壁双线"), 65, {
        {EnemyType::Orc, 5, 0.80f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.10f, 7.0f, 0},
        {EnemyType::Ogre, 1, 2.30f, 14.0f, 0},
        {EnemyType::Orc, 5, 0.80f, 0.0f, 1},
        {EnemyType::DarkKnight, 4, 1.10f, 7.0f, 1},
        {EnemyType::Ogre, 2, 2.30f, 14.0f, 1}
    });

    addWave(QStringLiteral("暗夜狂潮"), 70, {
        {EnemyType::Warg, 6, 0.45f, 0.0f, 0},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 0},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 0},
        {EnemyType::Warg, 6, 0.45f, 0.0f, 1},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 1},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 1}
    });

    addWave(QStringLiteral("双线军团"), 75, {
        {EnemyType::Orc, 8, 0.75f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 0},
        {EnemyType::Ogre, 1, 2.20f, 12.0f, 0},
        {EnemyType::Orc, 8, 0.75f, 0.0f, 1},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 1},
        {EnemyType::Ogre, 1, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("双线总攻"), 80, {
        {EnemyType::Warg, 10, 0.40f, 0.0f, 0},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 0},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 0},
        {EnemyType::Warg, 10, 0.40f, 0.0f, 1},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 1},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 1}
    });

    addWave(QStringLiteral("巨魔压境"), 95, {
        {EnemyType::Orc, 8, 0.75f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 0},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 0},
        {EnemyType::Orc, 8, 0.75f, 0.0f, 1},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 1},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 1},
        {EnemyType::Boss, 1, 2.00f, 15.0f, 1}
    });
}

void WaveManager::buildLevel3Waves()
{
    // 第三关：北线（route 0）与南线（route 1）在地图中心交锋后，分别前往不同的保护点。
    // 第 1～3 波只使用北线；第 4 波起南线加入；共 15 波。
    addWave(QStringLiteral("北线哨探"), 30, {
        {EnemyType::Goblin, 8, 0.80f, 0.0f, 0}
    });

    addWave(QStringLiteral("兽人前哨"), 35, {
        {EnemyType::Goblin, 6, 0.70f, 0.0f, 0},
        {EnemyType::Orc, 4, 1.10f, 5.0f, 0}
    });

    addWave(QStringLiteral("狼影巡道"), 40, {
        {EnemyType::Orc, 6, 1.00f, 0.0f, 0},
        {EnemyType::Warg, 6, 0.55f, 7.0f, 0}
    });

    addWave(QStringLiteral("南线开启"), 45, {
        {EnemyType::Goblin, 5, 0.55f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.45f, 6.0f, 0},
        {EnemyType::Goblin, 5, 0.70f, 1.0f, 1}
    });

    addWave(QStringLiteral("双线狼烟"), 50, {
        {EnemyType::Warg, 4, 0.55f, 0.0f, 0},
        {EnemyType::Orc, 4, 1.00f, 6.0f, 0},
        {EnemyType::Warg, 4, 0.55f, 0.0f, 1},
        {EnemyType::Orc, 4, 1.00f, 6.0f, 1}
    });

    addWave(QStringLiteral("黑甲压境"), 55, {
        {EnemyType::DarkKnight, 3, 1.30f, 0.0f, 0},
        {EnemyType::Ogre, 1, 2.50f, 9.0f, 0},
        {EnemyType::DarkKnight, 3, 1.30f, 0.0f, 1},
        {EnemyType::Ogre, 1, 2.50f, 9.0f, 1}
    });

    addWave(QStringLiteral("分兵合围"), 60, {
        {EnemyType::Goblin, 6, 0.40f, 0.0f, 0},
        {EnemyType::Warg, 4, 0.50f, 5.0f, 0},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 0},
        {EnemyType::Goblin, 6, 0.40f, 0.0f, 1},
        {EnemyType::Warg, 4, 0.50f, 5.0f, 1},
        {EnemyType::Ogre, 1, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("铁壁双线"), 65, {
        {EnemyType::Orc, 5, 0.80f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.10f, 7.0f, 0},
        {EnemyType::Ogre, 1, 2.30f, 14.0f, 0},
        {EnemyType::Orc, 5, 0.80f, 0.0f, 1},
        {EnemyType::DarkKnight, 4, 1.10f, 7.0f, 1},
        {EnemyType::Ogre, 2, 2.30f, 14.0f, 1}
    });

    addWave(QStringLiteral("暗夜狂潮"), 70, {
        {EnemyType::Warg, 6, 0.45f, 0.0f, 0},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 0},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 0},
        {EnemyType::Warg, 6, 0.45f, 0.0f, 1},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 1},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 1}
    });

    addWave(QStringLiteral("双线军团"), 75, {
        {EnemyType::Orc, 8, 0.75f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 0},
        {EnemyType::Ogre, 1, 2.20f, 12.0f, 0},
        {EnemyType::Orc, 8, 0.75f, 0.0f, 1},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 1},
        {EnemyType::Ogre, 1, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("双线总攻"), 80, {
        {EnemyType::Warg, 10, 0.40f, 0.0f, 0},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 0},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 0},
        {EnemyType::Warg, 10, 0.40f, 0.0f, 1},
        {EnemyType::DarkKnight, 5, 0.90f, 6.0f, 1},
        {EnemyType::Ogre, 2, 1.80f, 14.0f, 1}
    });

    addWave(QStringLiteral("双堡告急"), 85, {
        {EnemyType::Orc, 8, 0.75f, 0.0f, 0},
        {EnemyType::DarkKnight, 5, 1.00f, 6.0f, 0},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 0},
        {EnemyType::Orc, 8, 0.75f, 0.0f, 1},
        {EnemyType::DarkKnight, 5, 1.00f, 6.0f, 1},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("哥布林狂潮"), 90, {
        {EnemyType::Goblin, 16, 0.40f, 0.0f, 0},
        {EnemyType::Warg, 8, 0.45f, 5.0f, 0},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 0},
        {EnemyType::Goblin, 16, 0.40f, 0.0f, 1},
        {EnemyType::Warg, 8, 0.45f, 5.0f, 1},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("双线铁骑"), 95, {
        {EnemyType::Orc, 10, 0.75f, 0.0f, 0},
        {EnemyType::DarkKnight, 6, 0.95f, 6.0f, 0},
        {EnemyType::Ogre, 3, 2.20f, 12.0f, 0},
        {EnemyType::Orc, 10, 0.75f, 0.0f, 1},
        {EnemyType::DarkKnight, 6, 0.95f, 6.0f, 1},
        {EnemyType::Ogre, 3, 2.20f, 12.0f, 1}
    });

    addWave(QStringLiteral("巨魔压境"), 110, {
        {EnemyType::Orc, 8, 0.75f, 0.0f, 0},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 0},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 0},
        {EnemyType::Orc, 8, 0.75f, 0.0f, 1},
        {EnemyType::DarkKnight, 4, 1.00f, 6.0f, 1},
        {EnemyType::Ogre, 2, 2.20f, 12.0f, 1},
        {EnemyType::Boss, 1, 2.00f, 15.0f, 1}
    });
}

bool WaveManager::canStartNextWave() const
{
    return !active_ && completedWaves_ < static_cast<int>(waves_.size());
}

bool WaveManager::startNextWave()
{
    if (!canStartNextWave())
        return false;

    active_ = true;
    activeIndex_ = completedWaves_;
    elapsed_ = 0.0f;
    spawned_.assign(waves_[activeIndex_].groups.size(), 0);
    return true;
}

void WaveManager::update(float dt, GameWorld& world)
{
    if (!active_ || activeIndex_ < 0)
        return;

    elapsed_ += dt;

    const WaveDef& wave = waves_[activeIndex_];
    for (size_t i = 0; i < wave.groups.size(); ++i) {
        const SpawnGroup& group = wave.groups[i];
        while (spawned_[i] < group.count) {
            const float spawnTime = group.startDelay + spawned_[i] * group.interval;
            if (elapsed_ < spawnTime)
                break;
            world.spawnEnemy(group.type, group.route);
            ++spawned_[i];
        }
    }
}

bool WaveManager::allSpawned() const
{
    if (!active_ || activeIndex_ < 0)
        return true;

    const WaveDef& wave = waves_[activeIndex_];
    for (size_t i = 0; i < wave.groups.size(); ++i) {
        if (spawned_[i] < wave.groups[i].count)
            return false;
    }
    return true;
}

int WaveManager::remainingToSpawn() const
{
    if (!active_ || activeIndex_ < 0)
        return 0;

    int remaining = 0;
    const WaveDef& wave = waves_[activeIndex_];
    for (size_t i = 0; i < wave.groups.size(); ++i) {
        remaining += qMax(0, wave.groups[i].count - spawned_[i]);
    }
    return remaining;
}

int WaveManager::finishCurrentWave()
{
    if (!active_ || activeIndex_ < 0)
        return 0;

    const int bonus = waves_[activeIndex_].clearBonus;
    active_ = false;
    activeIndex_ = -1;
    elapsed_ = 0.0f;
    spawned_.clear();
    ++completedWaves_;
    return bonus;
}

int WaveManager::displayWaveNumber() const
{
    if (active_)
        return activeIndex_ + 1;
    if (allWavesDone())
        return totalWaves();
    return completedWaves_ + 1;
}

int WaveManager::currentClearBonus() const
{
    if (!active_ || activeIndex_ < 0)
        return 0;
    return waves_[activeIndex_].clearBonus;
}

QString WaveManager::currentWaveTitle() const
{
    if (waves_.empty())
        return {};

    int index = 0;
    if (active_)
        index = activeIndex_;
    else
        index = qMin(completedWaves_, static_cast<int>(waves_.size()) - 1);
    return waves_[index].title;
}

const WaveDef& WaveManager::waveAt(int index) const
{
    return waves_[qBound(0, index, static_cast<int>(waves_.size()) - 1)];
}

std::vector<int> WaveManager::upcomingRoutes() const
{
    std::vector<int> routes;
    for (const RouteWaveSummary& summary : upcomingRouteCounts()) {
        if (std::find(routes.begin(), routes.end(), summary.route) == routes.end())
            routes.push_back(summary.route);
    }
    return routes;
}

std::vector<RouteWaveSummary> WaveManager::upcomingRouteCounts() const
{
    std::vector<RouteWaveSummary> summary;
    if (active_ || completedWaves_ >= static_cast<int>(waves_.size()))
        return summary;

    const WaveDef& wave = waves_[completedWaves_];
    for (const SpawnGroup& group : wave.groups) {
        if (group.count <= 0)
            continue;

        auto it = std::find_if(summary.begin(), summary.end(),
                               [&group](const RouteWaveSummary& item) {
                                   return item.route == group.route;
                               });
        if (it == summary.end()) {
            RouteWaveSummary item;
            item.route = group.route;
            summary.push_back(item);
            it = summary.end() - 1;
        }

        it->count += group.count;
        auto typeIt = std::find_if(it->enemies.begin(), it->enemies.end(),
                                   [&group](const EnemyWaveCount& item) {
                                       return item.type == group.type;
                                   });
        if (typeIt == it->enemies.end())
            it->enemies.push_back(EnemyWaveCount{group.type, group.count});
        else
            typeIt->count += group.count;
    }

    std::sort(summary.begin(), summary.end(),
              [](const RouteWaveSummary& a, const RouteWaveSummary& b) {
                  return a.route < b.route;
              });
    return summary;
}
