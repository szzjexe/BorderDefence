#pragma once

#include "core/GameWorld.h"

#include <QColor>
#include <QElapsedTimer>
#include <QPointF>
#include <QRectF>
#include <QTimer>
#include <QWidget>

#include <array>
#include <vector>

class QEvent;
class QKeyEvent;
class QMouseEvent;
class QPainter;
class QPaintEvent;

// 游戏主界面：
// - 左侧是自绘制的战场（道路、城堡、防御塔、敌人、弹道、特效）
// - 右侧是自绘制的指挥面板（资源、波次、建造/升级/出售）
// 界面不直接修改战斗数据，所有操作都调用 GameWorld 提供的业务接口。
class GameWidget : public QWidget
{
    Q_OBJECT

public:
    explicit GameWidget(QWidget* parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onTick();

private:
    struct TreeDecor
    {
        QPointF position;
        float scale = 1.0f;
        int variant = 0;
    };

    struct RockDecor
    {
        QPointF position;
        float radius = 10.0f;
    };

    struct TuftDecor
    {
        QPointF position;
        float height = 8.0f;
        int shade = 0;
    };

    struct FlowerDecor
    {
        QPointF position;
        QColor color;
    };

    void restartGame();
    void switchLevel(int levelIndex);
    void openBestiary();
    void setupRects();
    void buildDecorations();
    int padAtPosition(const QPointF& position) const;
    bool isInteractiveAt(const QPointF& position) const;

    void paintField(QPainter& painter);
    void paintPanel(QPainter& painter);
    void paintBackground(QPainter& painter);
    void paintDecorations(QPainter& painter);
    void paintPath(QPainter& painter);
    void paintSpawnPortals(QPainter& painter);
    void paintSpawnWarnings(QPainter& painter);
    void paintCastle(QPainter& painter);
    void paintPads(QPainter& painter);
    void paintRangeHints(QPainter& painter);
    void paintTowers(QPainter& painter);
    void paintEnemies(QPainter& painter);
    void paintSoldiers(QPainter& painter);
    void paintProjectiles(QPainter& painter);
    void paintEffects(QPainter& painter);
    void paintOverlays(QPainter& painter);
    void paintMessage(QPainter& painter);
    void paintLevelTabs(QPainter& painter);
    void paintBestiaryButton(QPainter& painter);
    void paintBuildCard(QPainter& painter, int index, const QRectF& rect);
    void paintTowerInfo(QPainter& painter, const Tower& tower);

    GameWorld world_;
    QTimer timer_;
    QElapsedTimer clock_;

    float animTime_ = 0.0f;
    bool paused_ = false;
    float speed_ = 1.0f;
    qreal viewScale_ = 1.0;

    int selectedPad_ = -1;
    int hoveredPad_ = -1;
    int hoveredBuild_ = -1;
    QPointF mousePosition_ = QPointF(-1.0, -1.0);

    QRectF goldBoxRect_;
    QRectF livesBoxRect_;
    QRectF waveBoxRect_;
    QRectF nextWaveRect_;
    QRectF pauseRect_;
    QRectF speedRect_;
    QRectF upgradeRect_;
    QRectF sellRect_;
    QRectF restartRect_;
    QRectF bestiaryRect_;
    std::array<QRectF, 4> buildCardRects_;
    std::array<QRectF, 3> levelTabRects_;

    std::vector<TreeDecor> trees_;
    std::vector<RockDecor> rocks_;
    std::vector<TuftDecor> tufts_;
    std::vector<FlowerDecor> flowers_;
};
