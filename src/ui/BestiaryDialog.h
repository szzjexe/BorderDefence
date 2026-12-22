#pragma once

#include "core/GameTypes.h"

#include <QDialog>
#include <QPointF>
#include <QRectF>
#include <QString>

#include <vector>

class QEvent;
class QMouseEvent;
class QPainter;

// 敌军图鉴页面：展示每种敌人的基础生命、移动速度、护甲和简介。
class BestiaryDialog : public QDialog
{
public:
    explicit BestiaryDialog(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Entry
    {
        EnemyType type = EnemyType::Goblin;
        QString name;
        float hp = 0.0f;
        float speed = 0.0f;
        float armor = 0.0f;
        int bounty = 0;
        int leakDamage = 0;
        QString description;
    };

    void buildEntries();

    std::vector<Entry> entries_;
    QRectF closeRect_;
    bool closeHot_ = false;
};
