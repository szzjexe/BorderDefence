#include "GameWidget.h"

#include "BestiaryDialog.h"
#include "core/Enemy.h"
#include "core/Projectile.h"
#include "core/Soldier.h"
#include "core/Tower.h"

#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QIcon>
#include <QKeyEvent>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QPixmap>
#include <QPolygonF>
#include <QRadialGradient>
#include <QScreen>
#include <QtGlobal>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <random>

namespace
{
const QColor kPanelTop(39, 33, 25);
const QColor kPanelBottom(23, 19, 14);
const QColor kPanelLine(92, 75, 48);
const QColor kGold(231, 198, 112);
const QColor kCream(247, 237, 216);
const QColor kMuted(174, 160, 134);
const QColor kDanger(235, 94, 80);

QFont gameFont(int pixelSize, bool bold = false)
{
    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPixelSize(pixelSize);
    font.setBold(bold);
    return font;
}

QString chineseNumber(int number)
{
    switch (number) {
    case 1:
        return QStringLiteral("一");
    case 2:
        return QStringLiteral("二");
    case 3:
        return QStringLiteral("三");
    default:
        return QString::number(number);
    }
}

QString enemyTypeName(EnemyType type)
{
    switch (type) {
    case EnemyType::Goblin:
        return QStringLiteral("哥布林斥候");
    case EnemyType::Orc:
        return QStringLiteral("兽人战士");
    case EnemyType::Warg:
        return QStringLiteral("座狼");
    case EnemyType::DarkKnight:
        return QStringLiteral("暗黑骑士");
    case EnemyType::Ogre:
        return QStringLiteral("食人魔");
    case EnemyType::Boss:
        return QStringLiteral("巨魔酋长");
    }
    return QStringLiteral("敌人");
}

QColor enemyTypeColor(EnemyType type)
{
    switch (type) {
    case EnemyType::Goblin:
        return QColor(117, 174, 84);
    case EnemyType::Orc:
        return QColor(146, 162, 92);
    case EnemyType::Warg:
        return QColor(151, 147, 137);
    case EnemyType::DarkKnight:
        return QColor(105, 116, 139);
    case EnemyType::Ogre:
        return QColor(173, 143, 96);
    case EnemyType::Boss:
        return QColor(203, 87, 65);
    }
    return kGold;
}

QColor alphaColor(QColor color, float alpha)
{
    color.setAlphaF(qBound(0.0f, alpha, 1.0f));
    return color;
}

void drawShadowText(QPainter& painter,
                    const QRectF& rect,
                    int flags,
                    const QString& text,
                    const QColor& color,
                    const QFont& font,
                    int shadowOffset = 2)
{
    painter.setFont(font);
    painter.setPen(QColor(0, 0, 0, 150));
    painter.drawText(rect.translated(shadowOffset, shadowOffset), flags, text);
    painter.setPen(color);
    painter.drawText(rect, flags, text);
}

void drawButton(QPainter& painter,
                const QRectF& rect,
                const QString& text,
                bool enabled,
                bool hot,
                bool primary = false)
{
    QLinearGradient gradient(rect.topLeft(), rect.bottomLeft());
    if (!enabled) {
        gradient.setColorAt(0.0, QColor(45, 40, 32));
        gradient.setColorAt(1.0, QColor(35, 31, 25));
    } else if (primary) {
        gradient.setColorAt(0.0, hot ? QColor(149, 116, 58) : QColor(123, 95, 46));
        gradient.setColorAt(1.0, hot ? QColor(96, 70, 32) : QColor(78, 56, 26));
    } else {
        gradient.setColorAt(0.0, hot ? QColor(85, 70, 49) : QColor(64, 54, 39));
        gradient.setColorAt(1.0, QColor(40, 34, 26));
    }

    QColor border = enabled ? (primary ? QColor(214, 176, 91)
                                       : (hot ? QColor(223, 187, 106) : QColor(116, 95, 61)))
                            : QColor(76, 68, 56);
    painter.setPen(QPen(border, hot && enabled ? 2.0 : 1.2));
    painter.setBrush(gradient);
    painter.drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), 8.0, 8.0);

    painter.setFont(gameFont(14, true));
    painter.setPen(enabled ? (hot ? QColor(255, 245, 216) : kCream)
                           : QColor(118, 108, 93));
    painter.drawText(rect, Qt::AlignCenter, text);
}

void drawDivider(QPainter& painter, qreal x1, qreal x2, qreal y)
{
    QLinearGradient gradient(x1, y, x2, y);
    gradient.setColorAt(0.0, QColor(200, 160, 80, 0));
    gradient.setColorAt(0.5, QColor(200, 160, 80, 145));
    gradient.setColorAt(1.0, QColor(200, 160, 80, 0));
    painter.setPen(QPen(QBrush(gradient), 1.0));
    painter.drawLine(QPointF(x1, y), QPointF(x2, y));
}

void drawCoin(QPainter& painter, const QPointF& center, qreal radius)
{
    QRadialGradient gradient(center - QPointF(radius * 0.3, radius * 0.35), radius * 1.7);
    gradient.setColorAt(0.0, QColor(255, 237, 162));
    gradient.setColorAt(0.5, QColor(224, 173, 61));
    gradient.setColorAt(1.0, QColor(128, 84, 26));

    painter.setPen(QPen(QColor(89, 58, 18), 1.2));
    painter.setBrush(gradient);
    painter.drawEllipse(center, radius, radius);

    painter.setPen(QPen(QColor(255, 240, 175, 190), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, radius * 0.68, radius * 0.68);

    painter.setPen(QPen(QColor(143, 94, 28), 1.4));
    painter.drawLine(center + QPointF(-radius * 0.28, 0), center + QPointF(radius * 0.28, 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 238, 170, 150));
    painter.drawEllipse(center + QPointF(-radius * 0.35, -radius * 0.4), radius * 0.22, radius * 0.15);
}

void drawHeart(QPainter& painter, const QPointF& center, qreal size)
{
    QPainterPath path;
    path.moveTo(center.x(), center.y() + size * 0.78);
    path.cubicTo(center.x() - size * 1.35,
                 center.y() - size * 0.05,
                 center.x() - size * 0.62,
                 center.y() - size * 1.05,
                 center.x(),
                 center.y() - size * 0.32);
    path.cubicTo(center.x() + size * 0.62,
                 center.y() - size * 1.05,
                 center.x() + size * 1.35,
                 center.y() - size * 0.05,
                 center.x(),
                 center.y() + size * 0.78);

    painter.setPen(QPen(QColor(92, 23, 23), 1.2));
    painter.setBrush(QColor(211, 65, 61));
    painter.drawPath(path);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 170, 160, 95));
    painter.drawEllipse(center + QPointF(-size * 0.33, -size * 0.35), size * 0.22, size * 0.16);
}

void drawHealthBar(QPainter& painter, const QPointF& center, float width, float ratio)
{
    const QRectF background(center.x() - width * 0.5f, center.y(), width, 4.6f);
    painter.setPen(QPen(QColor(18, 14, 10), 1.0));
    painter.setBrush(QColor(22, 17, 12, 205));
    painter.drawRoundedRect(background, 2.0, 2.0);

    const QColor fill = ratio > 0.55f ? QColor(112, 196, 92)
                                      : (ratio > 0.28f ? QColor(235, 188, 68) : QColor(225, 80, 68));
    const float fillWidth = qMax(0.0f, background.width() - 2.0f) * qBound(0.0f, ratio, 1.0f);
    if (fillWidth > 0.2f) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(fill);
        painter.drawRoundedRect(QRectF(background.left() + 1.0,
                                       background.top() + 1.0,
                                       fillWidth,
                                       background.height() - 2.0),
                                1.4,
                                1.4);
    }
}

void drawTowerPlinth(QPainter& painter, int level)
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(15, 15, 10, 80));
    painter.drawEllipse(QPointF(0, 13), 30, 13);

    QRadialGradient stone(QPointF(-7, -8), 34);
    stone.setColorAt(0.0, QColor(141, 133, 113));
    stone.setColorAt(0.55, QColor(104, 96, 80));
    stone.setColorAt(1.0, QColor(65, 59, 48));

    painter.setPen(QPen(QColor(37, 32, 24), 2.0));
    painter.setBrush(stone);
    painter.drawEllipse(QPointF(0, 0), 24, 24);

    painter.setPen(QPen(QColor(173, 160, 127, 120), 1.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(0, 0), 19, 19);

    if (level >= 2) {
        painter.setPen(QPen(level >= 3 ? QColor(234, 192, 86) : QColor(188, 193, 201), 2.0));
        painter.drawEllipse(QPointF(0, 0), 22, 22);
    }
}

void drawLevelPips(QPainter& painter, int level)
{
    for (int i = 0; i < 3; ++i) {
        const QPointF center(-9.0 + i * 9.0, 19.0);
        painter.setPen(QPen(QColor(43, 34, 22), 1.0));
        painter.setBrush(i < level ? QColor(247, 207, 102) : QColor(86, 77, 61));
        painter.drawEllipse(center, 2.4, 2.4);
    }
}

void drawArcherTower(QPainter& painter, int level, float aimAngle, float flash)
{
    QLinearGradient wood(-14, 0, 14, 0);
    wood.setColorAt(0.0, QColor(98, 64, 35));
    wood.setColorAt(0.45, QColor(160, 110, 62));
    wood.setColorAt(1.0, QColor(92, 58, 31));

    painter.setPen(QPen(QColor(50, 32, 18), 2.0));
    painter.setBrush(wood);
    painter.drawRoundedRect(QRectF(-14, -28, 28, 36), 4, 4);

    painter.setPen(QPen(QColor(73, 46, 25), 1.2));
    for (int y : {-17, -5, 7})
        painter.drawLine(QPointF(-12, y), QPointF(12, y));

    painter.setPen(QPen(QColor(45, 28, 15), 1.4));
    painter.setBrush(QColor(58, 36, 19));
    painter.drawRoundedRect(QRectF(-5, -6, 10, 14), 4, 4);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 214, 120, 180));
    painter.drawEllipse(QPointF(-7, -23), 2.2, 2.2);
    painter.drawEllipse(QPointF(7, -23), 2.2, 2.2);

    QPolygonF roof;
    roof << QPointF(-21, -28) << QPointF(0, -55) << QPointF(21, -28);
    QLinearGradient roofGradient(-21, -28, 21, -28);
    roofGradient.setColorAt(0.0, QColor(39, 84, 48));
    roofGradient.setColorAt(0.5, QColor(72, 128, 65));
    roofGradient.setColorAt(1.0, QColor(33, 70, 40));
    painter.setPen(QPen(QColor(24, 48, 28), 2.0));
    painter.setBrush(roofGradient);
    painter.drawPolygon(roof);

    painter.setPen(QPen(QColor(50, 36, 22), 1.2));
    painter.drawLine(QPointF(0, -55), QPointF(0, -67));
    painter.setPen(QPen(QColor(40, 28, 16), 1.0));
    painter.setBrush(QColor(47, 96, 158));
    QPolygonF flag;
    flag << QPointF(1, -66) << QPointF(15, -62) << QPointF(1, -57);
    painter.drawPolygon(flag);

    painter.save();
    painter.translate(0, -37);
    painter.rotate(qRadiansToDegrees(aimAngle));
    painter.setPen(QPen(QColor(245, 225, 180), 2.0));
    painter.drawLine(QPointF(0, 0), QPointF(18, 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(245, 225, 180));
    QPolygonF head;
    head << QPointF(24, 0) << QPointF(16, -4) << QPointF(16, 4);
    painter.drawPolygon(head);
    if (flash > 0.0f) {
        painter.setBrush(QColor(255, 221, 145, static_cast<int>(160 * flash / 0.14f)));
        painter.drawEllipse(QPointF(20, 0), 7, 7);
    }
    painter.restore();

    if (level >= 2) {
        painter.setPen(QPen(level >= 3 ? QColor(235, 194, 90) : QColor(190, 194, 200), 1.8));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(-19, -28), QPointF(19, -28));
    }
    if (level >= 3) {
        painter.setPen(QPen(QColor(240, 200, 95), 1.2));
        painter.drawLine(QPointF(-14, -27), QPointF(-14, 8));
        painter.drawLine(QPointF(14, -27), QPointF(14, 8));
    }
}

void drawMageTower(QPainter& painter, int level, float flash, float animTime, int phase)
{
    QPolygonF body;
    body << QPointF(-15, 8) << QPointF(15, 8) << QPointF(10, -35) << QPointF(-10, -35);
    QLinearGradient stone(-15, 8, 15, -35);
    stone.setColorAt(0.0, QColor(92, 99, 115));
    stone.setColorAt(0.5, QColor(146, 154, 171));
    stone.setColorAt(1.0, QColor(80, 87, 103));

    painter.setPen(QPen(QColor(42, 47, 58), 2.0));
    painter.setBrush(stone);
    painter.drawPolygon(body);

    painter.setPen(QPen(QColor(60, 66, 80, 150), 1.0));
    painter.drawLine(QPointF(-13, -8), QPointF(13, -8));
    painter.drawLine(QPointF(-11, -22), QPointF(11, -22));

    painter.setPen(QPen(QColor(37, 42, 52), 1.5));
    painter.setBrush(QColor(105, 112, 130));
    painter.drawEllipse(QPointF(0, -35), 14, 5);

    painter.setPen(QPen(QColor(150, 220, 255, 180), 1.3));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(QPointF(0, -18), 5, 5);
    painter.drawLine(QPointF(-3.5, -18), QPointF(3.5, -18));
    painter.drawLine(QPointF(0, -21.5), QPointF(0, -14.5));

    const float bob = 2.0f * std::sin(animTime * 2.4f + phase * 0.7f);
    const QPointF orb(0, -52 + bob);
    const float glowRadius = 22.0f + flash * 180.0f;
    QRadialGradient glow(orb, glowRadius);
    glow.setColorAt(0.0, QColor(190, 245, 255, 185));
    glow.setColorAt(0.45, QColor(90, 190, 255, 95));
    glow.setColorAt(1.0, QColor(60, 150, 255, 0));

    painter.setPen(Qt::NoPen);
    painter.setBrush(glow);
    painter.drawEllipse(orb, glowRadius, glowRadius);

    QRadialGradient core(orb - QPointF(2, 2), 10);
    core.setColorAt(0.0, QColor(255, 255, 255));
    core.setColorAt(0.4, QColor(150, 235, 255));
    core.setColorAt(1.0, QColor(46, 126, 220));

    painter.setPen(QPen(QColor(40, 110, 180), 1.2));
    painter.setBrush(core);
    painter.drawEllipse(orb, 8, 8);

    painter.setPen(QPen(QColor(190, 240, 255, 180), 1.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(orb, 12, 12);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(215, 248, 255, 190));
    painter.drawEllipse(orb + QPointF(12, -9), 1.5, 1.5);
    painter.drawEllipse(orb + QPointF(-11, 7), 1.2, 1.2);

    if (level >= 2) {
        painter.setPen(QPen(level >= 3 ? QColor(235, 194, 90) : QColor(190, 194, 200), 1.6));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(0, 2), 17, 7);
    }
}

void drawArtilleryTower(QPainter& painter, int level, float aimAngle, float flash)
{
    painter.setPen(QPen(QColor(96, 79, 52), 1.2));
    painter.setBrush(QColor(181, 156, 112));
    painter.drawEllipse(QPointF(-17, 9), 10, 6);
    painter.drawEllipse(QPointF(17, 9), 10, 6);
    painter.drawEllipse(QPointF(0, 13), 12, 6);

    painter.setPen(QPen(QColor(48, 38, 26), 1.6));
    painter.setBrush(QColor(83, 63, 41));
    painter.drawRoundedRect(QRectF(-15, -6, 30, 15), 3, 3);

    painter.setPen(QPen(QColor(50, 34, 19), 1.5));
    painter.setBrush(QColor(110, 78, 46));
    painter.drawEllipse(QPointF(0, 2), 9, 9);
    painter.setPen(QPen(QColor(60, 42, 24), 1.0));
    painter.drawLine(QPointF(-6, 2), QPointF(6, 2));
    painter.drawLine(QPointF(0, -4), QPointF(0, 8));

    painter.save();
    painter.translate(0, -16);
    painter.rotate(qRadiansToDegrees(aimAngle));

    QLinearGradient metal(0, -7, 0, 7);
    metal.setColorAt(0.0, QColor(150, 155, 160));
    metal.setColorAt(0.45, QColor(82, 88, 94));
    metal.setColorAt(1.0, QColor(42, 45, 50));

    painter.setPen(QPen(QColor(26, 28, 32), 2.0));
    painter.setBrush(metal);
    painter.drawRoundedRect(QRectF(-5, -7, 45, 14), 5, 5);

    painter.setPen(QPen(QColor(220, 190, 90), 1.5));
    painter.setBrush(QColor(38, 40, 45));
    painter.drawEllipse(QPointF(39, 0), 6, 6);
    painter.setPen(QPen(QColor(120, 124, 130), 1.0));
    painter.drawEllipse(QPointF(39, 0), 3, 3);

    if (flash > 0.0f) {
        QRadialGradient muzzle(QPointF(48, 0), 28);
        muzzle.setColorAt(0.0, QColor(255, 210, 120, static_cast<int>(210 * flash / 0.14f)));
        muzzle.setColorAt(0.4, QColor(255, 150, 60, 110));
        muzzle.setColorAt(1.0, QColor(255, 120, 30, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(muzzle);
        painter.drawEllipse(QPointF(48, 0), 28, 28);
    }
    painter.restore();

    if (level >= 2) {
        painter.setPen(QPen(level >= 3 ? QColor(235, 194, 90) : QColor(190, 194, 200), 1.6));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(0, 2), 14, 6);
    }
}

void drawBarracksTower(QPainter& painter, int level)
{
    QLinearGradient stone(-16, -28, 16, 8);
    stone.setColorAt(0.0, QColor(126, 120, 104));
    stone.setColorAt(0.5, QColor(162, 152, 128));
    stone.setColorAt(1.0, QColor(96, 90, 75));

    painter.setPen(QPen(QColor(42, 37, 28), 2.0));
    painter.setBrush(stone);
    painter.drawRoundedRect(QRectF(-16, -28, 32, 36), 3, 3);

    painter.setPen(QPen(QColor(40, 34, 25), 1.4));
    painter.setBrush(QColor(110, 104, 88));
    for (int x : {-14, -2, 10})
        painter.drawRect(QRectF(x, -34, 6, 7));

    QPolygonF roof;
    roof << QPointF(-21, -28) << QPointF(0, -52) << QPointF(21, -28);
    QLinearGradient roofGradient(-21, -28, 21, -28);
    roofGradient.setColorAt(0.0, QColor(135, 45, 38));
    roofGradient.setColorAt(0.5, QColor(188, 75, 56));
    roofGradient.setColorAt(1.0, QColor(108, 34, 30));
    painter.setPen(QPen(QColor(58, 24, 20), 2.0));
    painter.setBrush(roofGradient);
    painter.drawPolygon(roof);

    painter.setPen(QPen(QColor(44, 28, 16), 1.3));
    painter.setBrush(QColor(66, 43, 22));
    painter.drawRoundedRect(QRectF(-6, -4, 12, 16), 4, 4);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 206, 110, 190));
    painter.drawEllipse(QPointF(0, -20), 2.6, 3.6);

    painter.setPen(QPen(QColor(44, 31, 19), 1.2));
    painter.drawLine(QPointF(0, -52), QPointF(0, -66));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(190, 50, 42));
    QPolygonF flag;
    flag << QPointF(1, -65) << QPointF(16, -61) << QPointF(1, -56);
    painter.drawPolygon(flag);

    if (level >= 2) {
        painter.setPen(QPen(level >= 3 ? QColor(240, 200, 95) : QColor(200, 200, 200), 1.5));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(-18, -27), QPointF(18, -27));
    }
}

void drawTowerArt(QPainter& painter,
                  TowerType type,
                  int level,
                  float aimAngle,
                  float flash,
                  float animTime,
                  int phase)
{
    drawTowerPlinth(painter, level);

    switch (type) {
    case TowerType::Archer:
        drawArcherTower(painter, level, aimAngle, flash);
        break;
    case TowerType::Mage:
        drawMageTower(painter, level, flash, animTime, phase);
        break;
    case TowerType::Artillery:
        drawArtilleryTower(painter, level, aimAngle, flash);
        break;
    case TowerType::Barracks:
        drawBarracksTower(painter, level);
        break;
    }
}

void drawBannerText(QPainter& painter,
                    const QPointF& center,
                    const QString& text,
                    const QColor& color,
                    float alpha,
                    int pixelSize)
{
    QFont font = gameFont(pixelSize, true);
    QFontMetrics metrics(font);
    const int width = qMin(GameConfig::kFieldWidth - 60, metrics.horizontalAdvance(text) + 64);
    const QRectF rect(center.x() - width * 0.5,
                      center.y() - pixelSize * 0.95,
                      width,
                      pixelSize * 1.9);

    painter.setPen(QPen(alphaColor(color, 0.55f * alpha), 1.4));
    painter.setBrush(QColor(18, 14, 10, static_cast<int>(195 * alpha)));
    painter.drawRoundedRect(rect, 10, 10);
    drawShadowText(painter, rect, Qt::AlignCenter, text, alphaColor(color, alpha), font, 2);
}
}

// ---------------------------------------------------------------------------
// 构造、布局与装饰
// ---------------------------------------------------------------------------

GameWidget::GameWidget(QWidget* parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("边境戍卫"));
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // 用程序绘制一个简易的防御塔图标，避免使用 Qt 默认的问号图标。
    QPixmap iconPixmap(64, 64);
    iconPixmap.fill(Qt::transparent);
    {
        QPainter iconPainter(&iconPixmap);
        iconPainter.setRenderHint(QPainter::Antialiasing, true);
        iconPainter.setPen(Qt::NoPen);
        iconPainter.setBrush(QColor(37, 30, 22));
        iconPainter.drawRoundedRect(iconPixmap.rect(), 14, 14);
        iconPainter.setPen(QPen(QColor(214, 176, 91), 2.0));
        iconPainter.setBrush(Qt::NoBrush);
        iconPainter.drawRoundedRect(QRectF(3, 3, 58, 58), 12, 12);
        iconPainter.translate(32, 46);
        iconPainter.scale(0.7, 0.7);
        drawTowerArt(iconPainter, TowerType::Archer, 3, 0.0f, 0.0f, 0.0f, 0);
    }
    setWindowIcon(QIcon(iconPixmap));

    // 游戏内部按 1280×720 设计。若系统显示缩放较大、可用屏幕装不下，
    // 就把整个界面等比缩小，避免窗口被标题栏和任务栏截掉。
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        const QRect available = screen->availableGeometry();
        const qreal byWidth = (available.width() - 36.0) / GameConfig::kWindowWidth;
        const qreal byHeight = (available.height() - 70.0) / GameConfig::kWindowHeight;
        viewScale_ = qBound(0.65, qMin(1.0, qMin(byWidth, byHeight)), 1.0);
        setFixedSize(qRound(GameConfig::kWindowWidth * viewScale_),
                     qRound(GameConfig::kWindowHeight * viewScale_));
        move(available.center() - QPoint(width() / 2, height() / 2));
    } else {
        setFixedSize(GameConfig::kWindowWidth, GameConfig::kWindowHeight);
    }

    setupRects();
    buildDecorations();

    clock_.start();
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &GameWidget::onTick);
    timer_.start();
}

QSize GameWidget::sizeHint() const
{
    return QSize(qRound(GameConfig::kWindowWidth * viewScale_),
                 qRound(GameConfig::kWindowHeight * viewScale_));
}

void GameWidget::setupRects()
{
    const qreal x = GameConfig::kFieldWidth + 20.0;
    const qreal w = 260.0;

    goldBoxRect_ = QRectF(x, 90, 126, 56);
    livesBoxRect_ = QRectF(x + 134, 90, 126, 56);
    waveBoxRect_ = QRectF(x, 158, w, 52);
    nextWaveRect_ = QRectF(x, 222, w, 44);
    pauseRect_ = QRectF(x, 274, 126, 36);
    speedRect_ = QRectF(x + 134, 274, 126, 36);
    for (int i = 0; i < 4; ++i)
        buildCardRects_[i] = QRectF(x, 376 + i * 66, w, 58);
    upgradeRect_ = QRectF(x, 512, w, 44);
    sellRect_ = QRectF(x, 564, w, 40);
    restartRect_ = QRectF(x, 666, w, 40);

    // 三个紧凑关卡标签位于标题区下半部；图鉴按钮位于标题区右上角。
    bestiaryRect_ = QRectF(x + 192, 14, 68, 28);
    for (int i = 0; i < static_cast<int>(levelTabRects_.size()); ++i)
        levelTabRects_[i] = QRectF(x + 138 + i * 41, 51, 40, 25);
}

void GameWidget::buildDecorations()
{
    trees_.clear();
    rocks_.clear();
    tufts_.clear();
    flowers_.clear();

    std::mt19937 rng(20261217u);
    auto randomRange = [&rng](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(rng);
    };

    auto isFree = [this](const QPointF& point,
                         float pathMargin,
                         float padMargin,
                         bool avoidPond,
                         bool avoidCastle) {
        float distance = 0.0f;
        world_.map().nearestPoint(point, &distance);
        if (distance < pathMargin)
            return false;

        if (avoidPond) {
            const QPointF q = point - QPointF(800, 70);
            if ((q.x() * q.x()) / (100.0 * 100.0) + (q.y() * q.y()) / (58.0 * 58.0) < 1.0)
                return false;
        }

        if (avoidCastle) {
            for (int goal = 0; goal < world_.map().goalCount(); ++goal) {
                const QPointF goalPosition = world_.map().goalPosition(goal);
                if (point.x() > 845 && qAbs(point.y() - goalPosition.y()) < 130.0)
                    return false;
            }
        }

        for (const auto& pad : world_.pads()) {
            if (distanceBetween(point, pad.position) < padMargin)
                return false;
        }
        return true;
    };

    for (int tries = 0; tries < 4000 && trees_.size() < 16; ++tries) {
        const QPointF point(randomRange(18, GameConfig::kFieldWidth - 18),
                            randomRange(18, GameConfig::kFieldHeight - 18));
        if (!isFree(point, 62.0f, 58.0f, true, true))
            continue;
        TreeDecor tree;
        tree.position = point;
        tree.scale = randomRange(0.78f, 1.18f);
        tree.variant = static_cast<int>(randomRange(0.0f, 2.99f));
        trees_.push_back(tree);
    }

    for (int tries = 0; tries < 4000 && rocks_.size() < 22; ++tries) {
        const QPointF point(randomRange(15, GameConfig::kFieldWidth - 15),
                            randomRange(15, GameConfig::kFieldHeight - 15));
        if (!isFree(point, 43.0f, 43.0f, true, true))
            continue;
        RockDecor rock;
        rock.position = point;
        rock.radius = randomRange(6.5f, 13.0f);
        rocks_.push_back(rock);
    }

    for (int tries = 0; tries < 8000 && tufts_.size() < 210; ++tries) {
        const QPointF point(randomRange(12, GameConfig::kFieldWidth - 12),
                            randomRange(12, GameConfig::kFieldHeight - 12));
        if (!isFree(point, 30.0f, 31.0f, true, true))
            continue;
        TuftDecor tuft;
        tuft.position = point;
        tuft.height = randomRange(5.0f, 10.0f);
        tuft.shade = static_cast<int>(randomRange(0.0f, 2.99f));
        tufts_.push_back(tuft);
    }

    for (int tries = 0; tries < 6000 && flowers_.size() < 70; ++tries) {
        const QPointF point(randomRange(15, GameConfig::kFieldWidth - 15),
                            randomRange(15, GameConfig::kFieldHeight - 15));
        if (!isFree(point, 34.0f, 35.0f, true, true))
            continue;

        FlowerDecor flower;
        flower.position = point;
        const int colorIndex = static_cast<int>(randomRange(0.0f, 3.99f));
        static const QColor colors[4] = {
            QColor(244, 214, 120),
            QColor(238, 156, 168),
            QColor(190, 166, 239),
            QColor(246, 246, 232)
        };
        flower.color = colors[colorIndex];
        flowers_.push_back(flower);
    }
}

// ---------------------------------------------------------------------------
// 事件与游戏循环
// ---------------------------------------------------------------------------

void GameWidget::onTick()
{
    float frame = static_cast<float>(clock_.restart()) / 1000.0f;
    frame = qBound(0.0f, frame, 0.1f);
    animTime_ += frame;

    if (!paused_) {
        if (world_.isGameOver()) {
            world_.update(qMin(frame, 0.05f));
        } else {
            float remaining = frame * speed_;
            while (remaining > 0.0001f) {
                const float step = qMin(remaining, GameConfig::kFixedStep);
                world_.update(step);
                remaining -= step;
                if (world_.isGameOver())
                    break;
            }
        }
    }

    update();
}

void GameWidget::mousePressEvent(QMouseEvent* event)
{
    const QPointF position = event->position() / viewScale_;

    if (event->button() == Qt::RightButton) {
        selectedPad_ = -1;
        update();
        return;
    }

    if (position.x() < GameConfig::kFieldWidth) {
        selectedPad_ = padAtPosition(position);
        hoveredPad_ = selectedPad_;
        update();
        return;
    }

    for (int i = 0; i < static_cast<int>(levelTabRects_.size()); ++i) {
        if (levelTabRects_[i].contains(position)) {
            switchLevel(i);
            return;
        }
    }

    if (bestiaryRect_.contains(position)) {
        openBestiary();
        return;
    }

    if (restartRect_.contains(position)) {
        restartGame();
        return;
    }

    // 任意一关胜利后，顶部主按钮可以进入下一关。
    if (world_.isVictory() && world_.hasNextLevel() && nextWaveRect_.contains(position)) {
        switchLevel(world_.currentLevel() + 1);
        return;
    }

    if (world_.isGameOver())
        return;

    if (nextWaveRect_.contains(position)) {
        world_.startNextWave();
        update();
        return;
    }
    if (pauseRect_.contains(position)) {
        paused_ = !paused_;
        update();
        return;
    }
    if (speedRect_.contains(position)) {
        speed_ = speed_ >= 2.0f ? 1.0f : 2.0f;
        update();
        return;
    }

    if (selectedPad_ < 0)
        return;

    Tower* tower = world_.towerAt(selectedPad_);
    if (tower) {
        if (upgradeRect_.contains(position)) {
            world_.upgradeTower(selectedPad_);
            update();
        } else if (sellRect_.contains(position)) {
            world_.sellTower(selectedPad_);
            update();
        }
        return;
    }

    for (int i = 0; i < 4; ++i) {
        if (buildCardRects_[i].contains(position)) {
            world_.buildTower(selectedPad_, static_cast<TowerType>(i));
            update();
            return;
        }
    }
}

void GameWidget::mouseMoveEvent(QMouseEvent* event)
{
    mousePosition_ = event->position() / viewScale_;

    hoveredPad_ = -1;
    if (mousePosition_.x() < GameConfig::kFieldWidth)
        hoveredPad_ = padAtPosition(mousePosition_);

    hoveredBuild_ = -1;
    if (!world_.isGameOver() && selectedPad_ >= 0 && !world_.towerAt(selectedPad_)) {
        for (int i = 0; i < 4; ++i) {
            if (buildCardRects_[i].contains(mousePosition_)) {
                hoveredBuild_ = i;
                break;
            }
        }
    }

    setCursor(isInteractiveAt(mousePosition_) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void GameWidget::leaveEvent(QEvent* event)
{
    Q_UNUSED(event);
    mousePosition_ = QPointF(-1, -1);
    hoveredPad_ = -1;
    hoveredBuild_ = -1;
    setCursor(Qt::ArrowCursor);
    update();
}

void GameWidget::keyPressEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat())
        return;

    switch (event->key()) {
    case Qt::Key_Space:
        if (!world_.isGameOver())
            world_.startNextWave();
        update();
        return;
    case Qt::Key_P:
        if (!world_.isGameOver())
            paused_ = !paused_;
        update();
        return;
    case Qt::Key_F:
        if (!world_.isGameOver())
            speed_ = speed_ >= 2.0f ? 1.0f : 2.0f;
        update();
        return;
    case Qt::Key_R:
        restartGame();
        return;
    case Qt::Key_Escape:
        selectedPad_ = -1;
        update();
        return;
    default:
        break;
    }

    QWidget::keyPressEvent(event);
}

void GameWidget::restartGame()
{
    world_.reset();
    paused_ = false;
    speed_ = 1.0f;
    selectedPad_ = -1;
    hoveredPad_ = -1;
    hoveredBuild_ = -1;
    clock_.restart();
    update();
}

void GameWidget::switchLevel(int levelIndex)
{
    if (levelIndex < 0 || levelIndex >= world_.levelCount()
        || levelIndex == world_.currentLevel()) {
        return;
    }

    world_.loadLevel(levelIndex);
    paused_ = false;
    speed_ = 1.0f;
    selectedPad_ = -1;
    hoveredPad_ = -1;
    hoveredBuild_ = -1;
    buildDecorations();
    clock_.restart();
    update();
}

void GameWidget::openBestiary()
{
    const bool wasPaused = paused_;
    paused_ = true;
    update();

    BestiaryDialog dialog(this);
    dialog.move(mapToGlobal(rect().center())
                - QPoint(dialog.width() / 2, dialog.height() / 2));
    dialog.exec();

    paused_ = wasPaused;
    setFocus();
    update();
}

int GameWidget::padAtPosition(const QPointF& position) const
{
    const auto& pads = world_.pads();
    for (int i = 0; i < static_cast<int>(pads.size()); ++i) {
        const auto& pad = pads[i];
        if (distanceBetween(position, pad.position) <= 30.0f)
            return i;
        if (pad.tower) {
            const QRectF towerArea(pad.position.x() - 27.0,
                                   pad.position.y() - 66.0,
                                   54.0,
                                   84.0);
            if (towerArea.contains(position))
                return i;
        }
    }
    return -1;
}

bool GameWidget::isInteractiveAt(const QPointF& position) const
{
    if (position.x() < GameConfig::kFieldWidth)
        return padAtPosition(position) >= 0;

    if (restartRect_.contains(position) || bestiaryRect_.contains(position))
        return true;
    for (const QRectF& rect : levelTabRects_) {
        if (rect.contains(position))
            return true;
    }
    if (world_.isGameOver()) {
        return world_.isVictory() && world_.hasNextLevel()
               && nextWaveRect_.contains(position);
    }

    if (nextWaveRect_.contains(position) || pauseRect_.contains(position) || speedRect_.contains(position))
        return true;

    if (selectedPad_ >= 0) {
        if (world_.towerAt(selectedPad_))
            return upgradeRect_.contains(position) || sellRect_.contains(position);
        for (const auto& rect : buildCardRects_) {
            if (rect.contains(position))
                return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------------------
// 绘制入口
// ---------------------------------------------------------------------------

void GameWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.fillRect(rect(), kPanelBottom);

    painter.save();
    painter.scale(viewScale_, viewScale_);
    painter.setClipRect(QRectF(0, 0, GameConfig::kFieldWidth, GameConfig::kFieldHeight));
    paintField(painter);
    painter.setClipRect(QRectF(0, 0, GameConfig::kWindowWidth, GameConfig::kWindowHeight));
    paintPanel(painter);
    painter.restore();
}

void GameWidget::paintField(QPainter& painter)
{
    paintBackground(painter);
    paintDecorations(painter);
    paintPath(painter);
    paintSpawnPortals(painter);
    paintCastle(painter);
    paintPads(painter);
    paintRangeHints(painter);
    paintTowers(painter);
    paintSpawnWarnings(painter);
    paintEnemies(painter);
    paintSoldiers(painter);
    paintProjectiles(painter);
    paintEffects(painter);
    paintMessage(painter);
    paintOverlays(painter);
}

// ---------------------------------------------------------------------------
// 战场背景与静态装饰
// ---------------------------------------------------------------------------

void GameWidget::paintBackground(QPainter& painter)
{
    QLinearGradient gradient(0, 0, 0, GameConfig::kFieldHeight);
    gradient.setColorAt(0.0, QColor(78, 121, 62));
    gradient.setColorAt(0.5, QColor(58, 99, 53));
    gradient.setColorAt(1.0, QColor(40, 73, 44));
    painter.fillRect(0, 0, GameConfig::kFieldWidth, GameConfig::kFieldHeight, gradient);

    QRadialGradient light1(QPointF(170, 610), 360);
    light1.setColorAt(0.0, QColor(158, 200, 104, 45));
    light1.setColorAt(1.0, QColor(60, 100, 45, 0));
    painter.fillRect(0, 280, 560, 440, light1);

    QRadialGradient light2(QPointF(820, 200), 330);
    light2.setColorAt(0.0, QColor(144, 190, 108, 36));
    light2.setColorAt(1.0, QColor(40, 80, 36, 0));
    painter.fillRect(490, 0, 490, 520, light2);

    painter.setPen(QPen(QColor(28, 22, 14), 4.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(QRectF(2, 2, GameConfig::kFieldWidth - 4, GameConfig::kFieldHeight - 4));

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 50));
    painter.drawRect(QRectF(GameConfig::kFieldWidth - 12, 0, 12, GameConfig::kFieldHeight));
}

void GameWidget::paintDecorations(QPainter& painter)
{
    // 池塘
    const QPointF pond(800, 70);
    painter.setPen(QPen(QColor(60, 47, 29, 170), 2.0));
    painter.setBrush(QColor(84, 71, 45, 160));
    painter.drawEllipse(pond, 93, 43);

    QRadialGradient water(pond - QPointF(18, 10), 128);
    water.setColorAt(0.0, QColor(93, 170, 190));
    water.setColorAt(0.55, QColor(48, 112, 132));
    water.setColorAt(1.0, QColor(28, 70, 88));
    painter.setPen(QPen(QColor(20, 52, 62), 1.6));
    painter.setBrush(water);
    painter.drawEllipse(pond, 83, 34);

    const qreal ripple = 4.0 + 2.0 * std::sin(animTime_ * 1.5f);
    painter.setPen(QPen(QColor(190, 235, 240, 70), 1.1));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(pond + QPointF(-28, -6), 22 + ripple, 7 + ripple * 0.35);
    painter.drawEllipse(pond + QPointF(30, 8), 26 - ripple, 8 - ripple * 0.35);
    painter.drawEllipse(pond + QPointF(2, -12), 14, 4);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(62, 125, 67));
    painter.drawEllipse(pond + QPointF(34, -13), 12, 5);
    painter.drawEllipse(pond + QPointF(-44, 14), 10, 4);
    painter.setBrush(QColor(88, 153, 81));
    painter.drawEllipse(pond + QPointF(36, -14), 5, 2);
    painter.drawEllipse(pond + QPointF(-45, 13), 4, 1.8);

    // 草丛
    static const QColor tuftColors[3] = {
        QColor(48, 87, 44),
        QColor(62, 105, 52),
        QColor(77, 122, 60)
    };
    painter.setBrush(Qt::NoBrush);
    for (const TuftDecor& tuft : tufts_) {
        painter.setPen(QPen(tuftColors[tuft.shade % 3], 1.3));
        const qreal x = tuft.position.x();
        const qreal y = tuft.position.y();
        const qreal h = tuft.height;
        painter.drawLine(QPointF(x, y), QPointF(x - h * 0.4, y - h));
        painter.drawLine(QPointF(x, y), QPointF(x, y - h * 1.25));
        painter.drawLine(QPointF(x, y), QPointF(x + h * 0.45, y - h * 0.85));
    }

    // 小花
    for (const FlowerDecor& flower : flowers_) {
        const QPointF p = flower.position;
        painter.setPen(QPen(QColor(56, 94, 46), 1.0));
        painter.drawLine(p, p + QPointF(0, -6));
        painter.setPen(Qt::NoPen);
        painter.setBrush(flower.color);
        painter.drawEllipse(p + QPointF(-2, -8), 1.5, 1.5);
        painter.drawEllipse(p + QPointF(2, -8), 1.5, 1.5);
        painter.drawEllipse(p + QPointF(0, -10), 1.5, 1.5);
        painter.drawEllipse(p + QPointF(0, -6), 1.5, 1.5);
        painter.setBrush(QColor(252, 214, 102));
        painter.drawEllipse(p + QPointF(0, -8), 1.1, 1.1);
    }

    // 石头
    for (const RockDecor& rock : rocks_) {
        const QPointF p = rock.position;
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 55));
        painter.drawEllipse(p + QPointF(1, rock.radius * 0.35), rock.radius, rock.radius * 0.45);

        QRadialGradient stone(p - QPointF(rock.radius * 0.3, rock.radius * 0.4), rock.radius * 1.8);
        stone.setColorAt(0.0, QColor(155, 151, 139));
        stone.setColorAt(0.6, QColor(111, 108, 99));
        stone.setColorAt(1.0, QColor(75, 73, 66));
        painter.setPen(QPen(QColor(48, 45, 39, 160), 1.0));
        painter.setBrush(stone);
        painter.drawEllipse(p, rock.radius, rock.radius * 0.72);
    }

    // 树木
    for (const TreeDecor& tree : trees_) {
        painter.save();
        painter.translate(tree.position);
        painter.scale(tree.scale, tree.scale);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 60));
        painter.drawEllipse(QPointF(2, 11), 29, 12);

        painter.setPen(QPen(QColor(55, 38, 22), 1.2));
        painter.setBrush(QColor(94, 65, 34));
        painter.drawRoundedRect(QRectF(-5, -2, 10, 25), 2, 2);

        const QColor canopyA = tree.variant == 0 ? QColor(41, 88, 49)
                                                 : (tree.variant == 1 ? QColor(50, 99, 48)
                                                                      : QColor(62, 108, 50));
        const QColor canopyB = tree.variant == 0 ? QColor(58, 116, 62)
                                                 : (tree.variant == 1 ? QColor(70, 128, 65)
                                                                      : QColor(82, 137, 68));

        painter.setPen(QPen(QColor(26, 62, 33), 1.2));
        painter.setBrush(canopyA);
        painter.drawEllipse(QPointF(-14, -18), 18, 17);
        painter.drawEllipse(QPointF(15, -16), 17, 16);
        painter.drawEllipse(QPointF(0, -30), 21, 20);

        painter.setPen(Qt::NoPen);
        painter.setBrush(canopyB);
        painter.drawEllipse(QPointF(-9, -29), 12, 10);
        painter.drawEllipse(QPointF(10, -27), 11, 9);
        painter.drawEllipse(QPointF(1, -37), 10, 8);

        painter.setBrush(QColor(255, 255, 220, 28));
        painter.drawEllipse(QPointF(-8, -36), 7, 5);
        painter.restore();
    }
}

void GameWidget::paintPath(QPainter& painter)
{
    const BattleMap& map = world_.map();
    std::vector<QPainterPath> routes;
    for (int r = 0; r < map.routeCount(); ++r) {
        const auto& points = map.route(r).waypoints();
        if (points.empty())
            continue;

        QPainterPath path;
        path.moveTo(points.front());
        for (size_t i = 1; i < points.size(); ++i)
            path.lineTo(points[i]);
        routes.push_back(path);
    }

    if (routes.empty())
        return;

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(36, 27, 17), 56.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const QPainterPath& path : routes)
        painter.drawPath(path);

    QLinearGradient dirt(0, 0, 0, GameConfig::kFieldHeight);
    dirt.setColorAt(0.0, QColor(190, 155, 106));
    dirt.setColorAt(0.5, QColor(173, 136, 91));
    dirt.setColorAt(1.0, QColor(151, 115, 75));
    painter.setPen(QPen(QBrush(dirt), 46.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (const QPainterPath& path : routes)
        painter.drawPath(path);

    painter.setPen(QPen(QColor(255, 238, 196, 42), 2.0, Qt::DashLine, Qt::FlatCap, Qt::RoundJoin));
    for (const QPainterPath& path : routes)
        painter.drawPath(path);

    // 每条路线上的方向箭头。
    for (int r = 0; r < map.routeCount(); ++r) {
        const BattlePath& route = map.route(r);
        const float total = route.totalLength();
        for (float s = 110.0f; s < total - 60.0f; s += 165.0f) {
            const QPointF p = route.pointAt(s);
            const float angle = route.directionAt(s);
            painter.save();
            painter.translate(p);
            painter.rotate(qRadiansToDegrees(angle));
            painter.setPen(QPen(QColor(255, 244, 214, 65), 3.0, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(QPointF(-9, -7), QPointF(3, 0));
            painter.drawLine(QPointF(-9, 7), QPointF(3, 0));
            painter.restore();
        }
    }
}

void GameWidget::paintSpawnPortals(QPainter& painter)
{
    const BattleMap& map = world_.map();
    for (int r = 0; r < map.routeCount(); ++r) {
        if (map.routeWaypoints(r).empty())
            continue;

        const QPointF center = map.spawnPoint(r);
        const float pulse = 0.5f + 0.5f * std::sin(animTime_ * 3.0f + r * 1.7f);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 80));
        painter.drawEllipse(center + QPointF(0, 4), 26, 34);

        painter.setPen(QPen(QColor(45, 38, 28), 2.0));
        painter.setBrush(QColor(86, 78, 64));
        painter.drawEllipse(center, 24, 34);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(25, 18, 18));
        painter.drawEllipse(center, 17, 27);

        QRadialGradient glow(center, 25);
        glow.setColorAt(0.0, QColor(255, 112, 66, static_cast<int>(130 + 65 * pulse)));
        glow.setColorAt(0.55, QColor(200, 58, 34, 70));
        glow.setColorAt(1.0, QColor(60, 18, 12, 0));
        painter.setBrush(glow);
        painter.drawEllipse(center, 16, 25);

        painter.setPen(QPen(QColor(40, 34, 26), 1.5));
        painter.setBrush(QColor(110, 100, 82));
        painter.drawEllipse(center + QPointF(0, -33), 7, 5);
        painter.drawEllipse(center + QPointF(0, 33), 7, 5);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(255, 208, 124, 220));
        painter.drawEllipse(center, 3, 5);
    }
}

void GameWidget::paintSpawnWarnings(QPainter& painter)
{
    if (world_.state() != GameState::Preparing)
        return;

    const std::vector<RouteWaveSummary> summaries = world_.waves().upcomingRouteCounts();
    if (summaries.empty())
        return;

    const BattleMap& map = world_.map();
    for (const RouteWaveSummary& summary : summaries) {
        const int routeId = summary.route;
        if (!map.hasRoute(routeId))
            continue;

        const QPointF center = map.spawnPoint(routeId);
        const float pulse = 0.5f + 0.5f * std::sin(animTime_ * 5.0f);

        QRadialGradient glow(center, 58);
        glow.setColorAt(0.0, QColor(255, 92, 62, static_cast<int>(90 + 50 * pulse)));
        glow.setColorAt(0.55, QColor(255, 160, 70, 50));
        glow.setColorAt(1.0, QColor(255, 160, 70, 0));
        painter.setPen(Qt::NoPen);
        painter.setBrush(glow);
        painter.drawEllipse(center, 58, 58);

        painter.setPen(QPen(QColor(255, 207, 110, 200), 2.4, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(center, 30 + 3 * pulse, 30 + 3 * pulse);

        painter.setPen(QPen(QColor(255, 211, 120), 2.0));
        painter.setBrush(QColor(55, 21, 16, 235));
        painter.drawEllipse(center, 15, 15);
        painter.setFont(gameFont(16, true));
        painter.setPen(kCream);
        painter.drawText(QRectF(center.x() - 10, center.y() - 13, 20, 26),
                         Qt::AlignCenter,
                         QStringLiteral("!"));

        // 沿路径方向绘制一个进入路线的箭头。
        const QPointF arrowPoint = map.route(routeId).pointAt(46.0f);
        const float angle = map.route(routeId).directionAt(46.0f);
        painter.save();
        painter.translate(arrowPoint);
        painter.rotate(qRadiansToDegrees(angle));
        painter.setPen(QPen(QColor(255, 226, 150, 150), 2.0, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(QPointF(-10, -7), QPointF(2, 0));
        painter.drawLine(QPointF(-10, 7), QPointF(2, 0));
        painter.restore();

        const QFont headerFont = gameFont(12, true);
        const QFont totalFont = gameFont(10, true);
        const QFont rowFont = gameFont(11);
        const QFont countFont = gameFont(11, true);
        const QFontMetrics headerMetrics(headerFont);
        const QFontMetrics totalMetrics(totalFont);
        const QFontMetrics rowMetrics(rowFont);
        const QFontMetrics countMetrics(countFont);

        const QString headerText = QStringLiteral("下一波 · %1").arg(map.routeName(routeId));
        const QString totalText = QStringLiteral("共 %1 只").arg(summary.count);
        const int headerWidth = headerMetrics.horizontalAdvance(headerText);
        const int totalWidth = totalMetrics.horizontalAdvance(totalText);

        int contentWidth = headerWidth + 12 + totalWidth;
        for (const EnemyWaveCount& enemy : summary.enemies) {
            contentWidth = qMax(contentWidth,
                                rowMetrics.horizontalAdvance(enemyTypeName(enemy.type))
                                    + 20
                                    + countMetrics.horizontalAdvance(
                                        QStringLiteral("×%1").arg(enemy.count)));
        }

        const int panelWidth = qBound(176, contentWidth + 40, 320);
        const qreal headerHeight = 24.0;
        const qreal rowHeight = 21.0;
        const int enemyKinds = static_cast<int>(summary.enemies.size());
        const qreal panelHeight = 8.0 + headerHeight + 4.0 + enemyKinds * rowHeight + 8.0;

        QRectF panel(center.x() + 38.0,
                     center.y() - panelHeight * 0.5,
                     panelWidth,
                     panelHeight);
        if (panel.right() > GameConfig::kFieldWidth - 8)
            panel.moveRight(GameConfig::kFieldWidth - 8);
        if (panel.left() < 8)
            panel.moveLeft(8);
        if (panel.top() < 8)
            panel.moveTop(8);
        // 底部控制提示条位于 y=686 附近，预警面板需要避开它。
        const qreal bottomLimit = GameConfig::kFieldHeight - 42.0;
        if (panel.bottom() > bottomLimit)
            panel.moveBottom(bottomLimit);

        painter.setPen(QPen(QColor(255, 198, 96, 190), 1.2));
        painter.setBrush(QColor(38, 22, 16, 235));
        painter.drawRoundedRect(panel, 8, 8);

        const QRectF headerRect(panel.left() + 12,
                                panel.top() + 8,
                                panelWidth - 24,
                                headerHeight);
        const QRectF headerTextRect(headerRect.left(),
                                    headerRect.top(),
                                    headerRect.width() - totalWidth - 12,
                                    headerRect.height());
        const QRectF totalRect(headerRect.right() - totalWidth,
                               headerRect.top(),
                               totalWidth,
                               headerRect.height());
        painter.setFont(headerFont);
        painter.setPen(QColor(255, 235, 190));
        painter.drawText(headerTextRect, Qt::AlignLeft | Qt::AlignVCenter, headerText);
        painter.setFont(totalFont);
        painter.setPen(QColor(238, 202, 138));
        painter.drawText(totalRect, Qt::AlignRight | Qt::AlignVCenter, totalText);

        const qreal contentTop = panel.top() + 8.0 + headerHeight + 4.0;
        painter.setPen(QPen(QColor(255, 198, 96, 70), 1.0));
        painter.drawLine(QPointF(panel.left() + 12, contentTop - 3.0),
                         QPointF(panel.right() - 12, contentTop - 3.0));

        for (int i = 0; i < enemyKinds; ++i) {
            const EnemyWaveCount& enemy = summary.enemies[i];
            const qreal rowTop = contentTop + i * rowHeight;
            const qreal rowCenterY = rowTop + rowHeight * 0.5;

            painter.setPen(Qt::NoPen);
            painter.setBrush(enemyTypeColor(enemy.type));
            painter.drawEllipse(QPointF(panel.left() + 15.0, rowCenterY), 3.5, 3.5);

            const QString countText = QStringLiteral("×%1").arg(enemy.count);
            const int countWidth = countMetrics.horizontalAdvance(countText);
            const QRectF nameRect(panel.left() + 25.0,
                                  rowTop,
                                  panelWidth - 25.0 - 12.0 - countWidth - 8.0,
                                  rowHeight);
            const QRectF countRect(panel.right() - 12.0 - countWidth,
                                   rowTop,
                                   countWidth,
                                   rowHeight);
            painter.setFont(rowFont);
            painter.setPen(QColor(235, 223, 201));
            painter.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
                             enemyTypeName(enemy.type));
            painter.setFont(countFont);
            painter.setPen(QColor(255, 220, 160));
            painter.drawText(countRect, Qt::AlignRight | Qt::AlignVCenter, countText);
        }
    }
}

namespace
{
// 在原始坐标（城门中心 y=300、城堡左上角 (880, 226)）绘制一座城堡。
void drawCastleFigure(QPainter& painter)
{
    // 城堡位于道路终点，是漏怪会去往的位置。整体控制在战场右边界以内。
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 80));
    painter.drawEllipse(QPointF(922, 320), 69, 86);

    QLinearGradient wall(880, 224, 966, 376);
    wall.setColorAt(0.0, QColor(126, 123, 110));
    wall.setColorAt(0.5, QColor(96, 93, 83));
    wall.setColorAt(1.0, QColor(69, 67, 60));

    painter.setPen(QPen(QColor(36, 33, 27), 2.2));
    painter.setBrush(wall);
    painter.drawRoundedRect(QRectF(880, 226, 86, 150), 4, 4);

    painter.setPen(QPen(QColor(44, 40, 31, 170), 1.2));
    painter.setBrush(QColor(58, 62, 46));
    painter.drawRect(QRectF(897, 244, 55, 114));

    // 角楼
    const QPointF towers[4] = {
        QPointF(884, 230), QPointF(960, 230), QPointF(884, 372), QPointF(960, 372)
    };
    for (const QPointF& t : towers) {
        painter.setPen(QPen(QColor(38, 34, 27), 1.6));
        painter.setBrush(QColor(110, 106, 94));
        painter.drawEllipse(t, 14, 14);
        painter.setPen(QPen(QColor(155, 148, 128, 160), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(t, 9, 9);
        painter.setBrush(QColor(88, 84, 75));
        painter.drawRect(QRectF(t.x() - 11, t.y() - 16, 5, 6));
        painter.drawRect(QRectF(t.x() + 6, t.y() - 16, 5, 6));
    }

    // 中央主楼
    painter.setPen(QPen(QColor(34, 30, 24), 2.0));
    painter.setBrush(QColor(132, 126, 112));
    painter.drawRect(QRectF(908, 272, 42, 60));

    QPolygonF roof;
    roof << QPointF(901, 272) << QPointF(929, 236) << QPointF(957, 272);
    QLinearGradient roofGradient(901, 236, 957, 272);
    roofGradient.setColorAt(0.0, QColor(53, 93, 150));
    roofGradient.setColorAt(0.5, QColor(36, 69, 116));
    roofGradient.setColorAt(1.0, QColor(24, 48, 86));
    painter.setPen(QPen(QColor(18, 30, 52), 2.0));
    painter.setBrush(roofGradient);
    painter.drawPolygon(roof);

    painter.setPen(QPen(QColor(48, 35, 20), 1.2));
    painter.drawLine(QPointF(929, 236), QPointF(929, 220));
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(210, 166, 78));
    QPolygonF flag;
    flag << QPointF(930, 220) << QPointF(947, 225) << QPointF(930, 231);
    painter.drawPolygon(flag);

    painter.setPen(QPen(QColor(52, 37, 19), 1.2));
    painter.setBrush(QColor(72, 49, 25));
    painter.drawRoundedRect(QRectF(921, 306, 16, 26), 7, 7);

    painter.setPen(QPen(QColor(170, 135, 68, 180), 1.2));
    painter.setBrush(QColor(35, 66, 108));
    painter.drawRect(QRectF(899, 286, 10, 28));
    painter.setBrush(QColor(113, 42, 38));
    painter.drawRect(QRectF(947, 286, 10, 28));
    painter.setBrush(QColor(224, 186, 100));
    painter.drawRect(QRectF(899, 296, 10, 3));
    painter.drawRect(QRectF(947, 296, 10, 3));

    // 城门：敌人的漏怪点正好在路口。拱门盖住道路末端，避免露出半截泥土。
    QPainterPath gate;
    gate.moveTo(869, 325);
    gate.lineTo(869, 296);
    gate.quadTo(880, 272, 891, 296);
    gate.lineTo(891, 325);
    gate.closeSubpath();
    painter.setPen(QPen(QColor(100, 96, 84), 5.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(gate);
    painter.setPen(QPen(QColor(22, 18, 13), 2.0));
    painter.setBrush(QColor(26, 22, 17));
    painter.drawPath(gate);

    painter.setPen(QPen(QColor(104, 86, 56, 160), 1.4));
    for (int i = 0; i < 4; ++i)
        painter.drawLine(QPointF(872 + i * 5, 292), QPointF(872 + i * 5, 324));
    for (int i = 0; i < 3; ++i)
        painter.drawLine(QPointF(871, 300 + i * 9), QPointF(889, 300 + i * 9));
}
}

void GameWidget::paintCastle(QPainter& painter)
{
    const BattleMap& map = world_.map();
    for (int goalId = 0; goalId < map.goalCount(); ++goalId) {
        const QPointF goal = map.goalPosition(goalId);
        painter.save();
        painter.translate(0.0, goal.y() - 300.0);
        drawCastleFigure(painter);
        painter.restore();

        // 第三关有多座城堡时，在城堡上方显示保护点名称。
        if (map.goalCount() > 1) {
            const QRectF namePlate(889, goal.y() - 124, 68, 25);
            painter.setPen(QPen(QColor(255, 198, 96, 170), 1.1));
            painter.setBrush(QColor(26, 20, 14, 220));
            painter.drawRoundedRect(namePlate, 7, 7);
            painter.setFont(gameFont(11, true));
            painter.setPen(QColor(255, 230, 180));
            painter.drawText(namePlate, Qt::AlignCenter, map.goalName(goalId));
        }
    }
}

// ---------------------------------------------------------------------------
// 建造点、防御塔、士兵与敌人
// ---------------------------------------------------------------------------

void GameWidget::paintPads(QPainter& painter)
{
    const auto& pads = world_.pads();
    for (int i = 0; i < static_cast<int>(pads.size()); ++i) {
        const auto& pad = pads[i];
        const QPointF center = pad.position;

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 60));
        painter.drawEllipse(center + QPointF(0, 6), 30, 14);

        painter.setPen(QPen(QColor(39, 33, 25), 2.0));
        painter.setBrush(QColor(101, 94, 77));
        painter.drawEllipse(center, 27, 27);

        painter.setPen(QPen(QColor(153, 140, 111), 1.1));
        painter.setBrush(QColor(113, 104, 84));
        painter.drawEllipse(center, 22, 22);

        painter.setPen(QPen(QColor(63, 55, 42, 150), 1.1));
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(center + QPointF(-15, -9), center + QPointF(-5, 0));
        painter.drawLine(center + QPointF(-5, 0), center + QPointF(-11, 8));
        painter.drawLine(center + QPointF(10, -14), center + QPointF(15, -4));

        if (!pad.tower) {
            const bool selected = i == selectedPad_;
            QColor plusColor = selected ? QColor(255, 222, 140, 230) : QColor(238, 225, 190, 150);
            painter.setPen(QPen(plusColor, 3.0, Qt::SolidLine, Qt::RoundCap));
            painter.setBrush(Qt::NoBrush);
            painter.drawLine(center + QPointF(0, -8), center + QPointF(0, 8));
            painter.drawLine(center + QPointF(-8, 0), center + QPointF(8, 0));
        }

        if (i == hoveredPad_ || i == selectedPad_) {
            const qreal pulse = 0.5 + 0.5 * std::sin(animTime_ * 5.0f);
            painter.setPen(QPen(QColor(255, 224, 152, static_cast<int>(120 + 90 * pulse)),
                                i == selectedPad_ ? 2.8 : 1.8));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(center, 29, 29);
        }
    }
}

void GameWidget::paintRangeHints(QPainter& painter)
{
    if (selectedPad_ < 0 || selectedPad_ >= static_cast<int>(world_.pads().size()))
        return;

    QPointF center;
    float radius = 0.0f;
    QColor color;

    if (Tower* tower = world_.towerAt(selectedPad_)) {
        center = tower->auraCenter();
        radius = tower->range();
        color = QColor(255, 224, 148);
    } else if (hoveredBuild_ >= 0) {
        const TowerType type = static_cast<TowerType>(hoveredBuild_);
        const QPointF padPosition = world_.pads()[selectedPad_].position;
        center = type == TowerType::Barracks ? world_.map().nearestPoint(padPosition) : padPosition;
        radius = towerBaseRangeFor(type);
        color = QColor(142, 216, 238);
    } else {
        return;
    }

    painter.setPen(QPen(alphaColor(color, 0.75f), 1.7, Qt::DashLine));
    painter.setBrush(alphaColor(color, 0.10f));
    painter.drawEllipse(center, radius, radius);

    painter.setPen(QPen(alphaColor(color, 0.35f), 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, radius - 3.0, radius - 3.0);
}

void GameWidget::paintTowers(QPainter& painter)
{
    for (const auto& pad : world_.pads()) {
        if (!pad.tower)
            continue;

        painter.save();
        painter.translate(pad.position);
        drawTowerArt(painter,
                     pad.tower->type(),
                     pad.tower->level(),
                     pad.tower->aimAngle(),
                     pad.tower->flash(),
                     animTime_,
                     pad.tower->padIndex());
        drawLevelPips(painter, pad.tower->level());
        painter.restore();
    }
}

void GameWidget::paintSoldiers(QPainter& painter)
{
    for (const auto& pad : world_.pads()) {
        if (!pad.tower || pad.tower->type() != TowerType::Barracks)
            continue;

        const BarracksTower* barracks = static_cast<const BarracksTower*>(pad.tower.get());
        for (const Soldier& soldier : barracks->soldiers()) {
            if (!soldier.alive()) {
                // 阵亡时在集结点显示复活进度环。
                const QPointF home = soldier.home();
                painter.setPen(QPen(QColor(30, 26, 20), 1.2));
                painter.setBrush(QColor(20, 17, 13, 150));
                painter.drawEllipse(home, 6, 6);

                const float done = 1.0f - qBound(0.0f,
                                                 soldier.respawnRemaining() / qMax(0.1f, soldier.respawnTime()),
                                                 1.0f);
                painter.setPen(QPen(QColor(120, 214, 238), 2.0));
                painter.setBrush(Qt::NoBrush);
                painter.drawArc(QRectF(home.x() - 6, home.y() - 6, 12, 12),
                                90 * 16,
                                static_cast<int>(-done * 360 * 16));
                continue;
            }

            painter.save();
            painter.translate(soldier.position());

            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0, 0, 0, 55));
            painter.drawEllipse(QPointF(0, 5), 9, 4);

            painter.setPen(QPen(QColor(40, 34, 28), 1.1));
            painter.setBrush(QColor(86, 105, 132));
            painter.drawRoundedRect(QRectF(-5, -9, 10, 13), 3, 3);

            painter.setBrush(QColor(228, 194, 160));
            painter.drawEllipse(QPointF(0, -13), 4.5, 4.5);
            painter.setBrush(QColor(132, 137, 145));
            painter.drawPie(QRectF(-5.5, -18, 11, 9), 0, 180 * 16);

            painter.setPen(QPen(QColor(222, 230, 236), 1.5));
            painter.drawLine(QPointF(5, -6), QPointF(11, -13));
            painter.setPen(QPen(QColor(95, 68, 39), 1.2));
            painter.setBrush(QColor(110, 78, 46));
            painter.drawEllipse(QPointF(-7, -3), 4, 5);

            if (soldier.healthRatio() < 0.999f)
                drawHealthBar(painter, QPointF(0, -24), 20, soldier.healthRatio());
            painter.restore();
        }
    }
}

void GameWidget::paintEnemies(QPainter& painter)
{
    for (const auto& enemyPtr : world_.enemies()) {
        const Enemy& enemy = *enemyPtr;
        if (!enemy.alive() || enemy.leaked())
            continue;

        const QPointF position = enemy.position();
        const float radius = enemy.radius();

        painter.save();
        painter.translate(position);

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 58));
        painter.drawEllipse(QPointF(0, radius * 0.55), radius * 1.05, radius * 0.42);

        if (enemy.slowed()) {
            painter.setPen(QPen(QColor(125, 215, 255, 180), 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(0, 1), radius * 1.25, radius * 0.5);
        }
        if (enemy.isEnraged()) {
            painter.setPen(QPen(QColor(240, 78, 62, 160), 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QPointF(0, 1), radius * 1.45, radius * 0.62);
        }

        switch (enemy.type()) {
        case EnemyType::Goblin: {
            painter.setPen(QPen(QColor(28, 45, 19), 1.2));
            painter.setBrush(QColor(104, 160, 78));
            QPolygonF ears;
            ears << QPointF(-radius * 0.85, -radius * 1.55)
                 << QPointF(-radius * 1.15, -radius * 1.95)
                 << QPointF(-radius * 0.32, -radius * 1.65);
            painter.drawPolygon(ears);
            QPolygonF ears2;
            ears2 << QPointF(radius * 0.85, -radius * 1.55)
                  << QPointF(radius * 1.15, -radius * 1.95)
                  << QPointF(radius * 0.32, -radius * 1.65);
            painter.drawPolygon(ears2);
            painter.setBrush(QColor(114, 174, 82));
            painter.drawEllipse(QPointF(0, -radius * 0.95), radius, radius * 1.05);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(246, 85, 48));
            painter.drawEllipse(QPointF(-radius * 0.33, -radius * 1.05), radius * 0.18, radius * 0.2);
            painter.drawEllipse(QPointF(radius * 0.33, -radius * 1.05), radius * 0.18, radius * 0.2);
            painter.setPen(QPen(QColor(220, 212, 190), 1.6));
            painter.drawLine(QPointF(radius * 0.85, -radius * 0.2), QPointF(radius * 1.5, -radius * 0.9));
            break;
        }
        case EnemyType::Orc: {
            painter.setPen(QPen(QColor(23, 38, 17), 1.3));
            painter.setBrush(QColor(78, 116, 61));
            painter.drawEllipse(QPointF(0, -radius), radius * 0.95, radius * 1.08);
            painter.setBrush(QColor(94, 82, 57));
            painter.drawRoundedRect(QRectF(-radius * 0.85, -radius * 0.2, radius * 1.7, radius * 0.7), 3, 3);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(242, 212, 152));
            painter.drawPolygon(QPolygonF() << QPointF(-radius * 0.35, -radius * 1.02)
                                             << QPointF(-radius * 0.55, -radius * 0.66)
                                             << QPointF(-radius * 0.25, -radius * 0.72));
            painter.drawPolygon(QPolygonF() << QPointF(radius * 0.35, -radius * 1.02)
                                             << QPointF(radius * 0.55, -radius * 0.66)
                                             << QPointF(radius * 0.25, -radius * 0.72));
            painter.setBrush(QColor(238, 165, 64));
            painter.drawEllipse(QPointF(-radius * 0.3, -radius * 1.15), radius * 0.15, radius * 0.15);
            painter.drawEllipse(QPointF(radius * 0.3, -radius * 1.15), radius * 0.15, radius * 0.15);
            painter.setPen(QPen(QColor(210, 206, 190), 2.0));
            painter.drawLine(QPointF(radius * 0.85, -radius * 0.65), QPointF(radius * 1.55, -radius * 1.5));
            painter.setBrush(QColor(160, 160, 158));
            painter.setPen(QPen(QColor(60, 55, 47), 1.0));
            painter.drawEllipse(QPointF(radius * 1.18, -radius * 1.1), radius * 0.35, radius * 0.25);
            break;
        }
        case EnemyType::Warg: {
            painter.save();
            painter.rotate(qRadiansToDegrees(enemy.facing()));
            painter.setPen(QPen(QColor(39, 36, 31), 1.2));
            painter.setBrush(QColor(128, 120, 109));
            painter.drawEllipse(QPointF(0, -radius * 0.88), radius * 1.35, radius * 0.72);
            painter.setBrush(QColor(117, 108, 97));
            painter.drawEllipse(QPointF(radius * 1.15, -radius * 1.08), radius * 0.62, radius * 0.58);
            painter.setPen(QPen(QColor(83, 74, 65), 1.5));
            painter.drawLine(QPointF(-radius * 1.15, -radius * 0.7), QPointF(-radius * 1.85, -radius * 1.35));
            painter.drawLine(QPointF(-radius * 0.7, -radius * 0.2), QPointF(-radius * 0.8, radius * 0.1));
            painter.drawLine(QPointF(radius * 0.6, -radius * 0.2), QPointF(radius * 0.55, radius * 0.1));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(245, 211, 95));
            painter.drawEllipse(QPointF(radius * 1.3, -radius * 1.2), radius * 0.13, radius * 0.13);
            painter.setBrush(QColor(52, 44, 38));
            painter.drawEllipse(QPointF(radius * 1.64, -radius * 0.95), radius * 0.18, radius * 0.15);
            painter.restore();
            break;
        }
        case EnemyType::DarkKnight: {
            painter.setPen(QPen(QColor(20, 21, 25), 1.4));
            painter.setBrush(QColor(55, 59, 67));
            painter.drawEllipse(QPointF(0, -radius), radius * 0.95, radius * 1.05);
            painter.setBrush(QColor(79, 83, 93));
            painter.drawRoundedRect(QRectF(-radius * 0.7, -radius * 1.55, radius * 1.4, radius * 0.9), 5, 5);
            painter.setPen(QPen(QColor(35, 37, 43), 1.2));
            painter.drawLine(QPointF(-radius * 0.55, -radius * 1.17), QPointF(radius * 0.55, -radius * 1.17));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(233, 60, 45));
            painter.drawEllipse(QPointF(-radius * 0.32, -radius * 1.34), radius * 0.14, radius * 0.11);
            painter.drawEllipse(QPointF(radius * 0.32, -radius * 1.34), radius * 0.14, radius * 0.11);
            painter.setPen(QPen(QColor(226, 226, 226), 1.6));
            painter.setBrush(QColor(123, 130, 145));
            painter.drawEllipse(QPointF(-radius * 0.85, -radius * 0.55), radius * 0.5, radius * 0.68);
            painter.setPen(QPen(QColor(233, 196, 96), 1.5));
            painter.drawLine(QPointF(-radius * 0.85, -radius * 0.85), QPointF(-radius * 0.85, -radius * 0.25));
            painter.setPen(QPen(QColor(190, 197, 210), 2.0));
            painter.drawLine(QPointF(radius * 0.75, -radius * 0.7), QPointF(radius * 1.65, -radius * 1.35));
            painter.setPen(QPen(QColor(233, 72, 58), 2.2));
            painter.drawLine(QPointF(-radius * 0.25, -radius * 1.7), QPointF(0, -radius * 2.0));
            painter.drawLine(QPointF(0, -radius * 2.0), QPointF(radius * 0.3, -radius * 1.76));
            break;
        }
        case EnemyType::Ogre: {
            painter.setPen(QPen(QColor(42, 33, 21), 1.5));
            painter.setBrush(QColor(128, 104, 70));
            painter.drawEllipse(QPointF(0, -radius * 0.95), radius * 0.93, radius * 1.1);
            painter.setBrush(QColor(168, 142, 95));
            painter.drawEllipse(QPointF(0, -radius * 0.7), radius * 0.58, radius * 0.62);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(243, 228, 188));
            painter.drawPolygon(QPolygonF() << QPointF(-radius * 0.3, -radius * 1.35)
                                             << QPointF(-radius * 0.48, -radius * 1.0)
                                             << QPointF(-radius * 0.18, -radius * 1.05));
            painter.drawPolygon(QPolygonF() << QPointF(radius * 0.3, -radius * 1.35)
                                             << QPointF(radius * 0.48, -radius * 1.0)
                                             << QPointF(radius * 0.18, -radius * 1.05));
            painter.setBrush(QColor(247, 192, 64));
            painter.drawEllipse(QPointF(-radius * 0.28, -radius * 1.58), radius * 0.13, radius * 0.11);
            painter.drawEllipse(QPointF(radius * 0.28, -radius * 1.58), radius * 0.13, radius * 0.11);
            painter.setPen(QPen(QColor(64, 45, 25), 2.4));
            painter.drawLine(QPointF(radius * 0.85, -radius * 0.35), QPointF(radius * 1.65, -radius * 1.5));
            painter.setPen(QPen(QColor(90, 60, 31), 3.0));
            painter.drawLine(QPointF(radius * 1.35, -radius * 0.95), QPointF(radius * 1.95, -radius * 1.72));
            break;
        }
        case EnemyType::Boss: {
            const float pulse = 0.5f + 0.5f * std::sin(animTime_ * 6.0f);
            if (enemy.isEnraged()) {
                QRadialGradient aura(QPointF(0, -radius), radius * 2.0);
                aura.setColorAt(0.0, QColor(255, 82, 58, 70));
                aura.setColorAt(1.0, QColor(255, 82, 58, 0));
                painter.setPen(Qt::NoPen);
                painter.setBrush(aura);
                painter.drawEllipse(QPointF(0, -radius), radius * 2.0, radius * 2.0);
            }

            painter.setPen(QPen(QColor(28, 15, 13), 1.8));
            painter.setBrush(QColor(94, 41, 36));
            painter.drawEllipse(QPointF(0, -radius * 0.95), radius * 0.95, radius * 1.1);
            painter.setBrush(QColor(124, 55, 44));
            painter.drawEllipse(QPointF(0, -radius * 0.75), radius * 0.55, radius * 0.65);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(44, 27, 19));
            painter.drawPolygon(QPolygonF() << QPointF(-radius * 0.65, -radius * 1.5)
                                             << QPointF(-radius * 1.05, -radius * 1.95)
                                             << QPointF(-radius * 0.35, -radius * 1.72));
            painter.drawPolygon(QPolygonF() << QPointF(radius * 0.65, -radius * 1.5)
                                             << QPointF(radius * 1.05, -radius * 1.95)
                                             << QPointF(radius * 0.35, -radius * 1.72));
            painter.setBrush(QColor(238, 197, 85));
            QPolygonF crown;
            crown << QPointF(-radius * 0.45, -radius * 1.95)
                  << QPointF(-radius * 0.32, -radius * 2.25)
                  << QPointF(-radius * 0.15, -radius * 2.02)
                  << QPointF(0, -radius * 2.35)
                  << QPointF(radius * 0.15, -radius * 2.02)
                  << QPointF(radius * 0.32, -radius * 2.25)
                  << QPointF(radius * 0.45, -radius * 1.95);
            painter.drawPolygon(crown);
            painter.setBrush(QColor(255, 237, 150, static_cast<int>(180 + 70 * pulse)));
            painter.drawEllipse(QPointF(-radius * 0.28, -radius * 1.55), radius * 0.16, radius * 0.13);
            painter.drawEllipse(QPointF(radius * 0.28, -radius * 1.55), radius * 0.16, radius * 0.13);
            painter.setPen(QPen(QColor(242, 234, 220), 2.2));
            painter.drawLine(QPointF(radius * 0.8, -radius * 0.45), QPointF(radius * 1.8, -radius * 1.7));
            painter.setPen(QPen(QColor(94, 60, 33), 3.0));
            painter.drawLine(QPointF(radius * 1.25, -radius * 0.95), QPointF(radius * 1.95, -radius * 1.85));
            break;
        }
        }

        // 血条与"被拦截"标记
        if (enemy.type() != EnemyType::Boss) {
            if (enemy.healthRatio() < 0.999f || enemy.blocked())
                drawHealthBar(painter, QPointF(0, -radius * 2.0 - 11.0),
                              qBound(26.0f, radius * 2.25f, 52.0f),
                              enemy.healthRatio());
            if (enemy.blocked()) {
                const QPointF mark(radius * 0.95, -radius * 1.35);
                painter.setPen(QPen(QColor(255, 224, 134), 2.0));
                painter.drawLine(mark + QPointF(-4, -4), mark + QPointF(4, 4));
                painter.drawLine(mark + QPointF(-4, 4), mark + QPointF(4, -4));
            }
        }

        painter.restore();
    }
}

// ---------------------------------------------------------------------------
// 弹道、特效与界面叠加层
// ---------------------------------------------------------------------------

void GameWidget::paintProjectiles(QPainter& painter)
{
    for (const auto& projectilePtr : world_.projectiles()) {
        const Projectile& projectile = *projectilePtr;
        const QPointF position = projectile.position();
        const QPointF direction = projectile.direction();

        switch (projectile.kind()) {
        case ProjectileKind::Arrow: {
            const QPointF tail = position - direction * 17.0;
            painter.setPen(QPen(QColor(238, 218, 174), 2.0, Qt::SolidLine, Qt::RoundCap));
            painter.drawLine(tail, position);

            const QPointF normal(-direction.y(), direction.x());
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255, 239, 199));
            QPolygonF head;
            head << position
                 << position - direction * 8.0 + normal * 3.0
                 << position - direction * 8.0 - normal * 3.0;
            painter.drawPolygon(head);
            painter.setBrush(QColor(236, 232, 220));
            painter.drawPolygon(QPolygonF() << tail
                                             << tail - direction * 4.0 + normal * 3.0
                                             << tail - direction * 4.0 - normal * 3.0);
            break;
        }
        case ProjectileKind::Magic: {
            QRadialGradient glow(position, 17);
            glow.setColorAt(0.0, QColor(230, 252, 255));
            glow.setColorAt(0.35, QColor(102, 206, 255, 220));
            glow.setColorAt(1.0, QColor(60, 140, 255, 0));
            painter.setPen(Qt::NoPen);
            painter.setBrush(glow);
            painter.drawEllipse(position, 17, 17);
            painter.setBrush(QColor(201, 244, 255));
            painter.drawEllipse(position, 4.5, 4.5);
            painter.setPen(QPen(QColor(132, 220, 255, 130), 1.2));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(position, 8, 8);
            break;
        }
        case ProjectileKind::Bomb: {
            painter.setPen(QPen(QColor(20, 20, 20), 1.2));
            painter.setBrush(QColor(45, 47, 50));
            painter.drawEllipse(position, 6.5, 6.5);
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(90, 95, 100));
            painter.drawEllipse(position + QPointF(-2, -2), 2.1, 1.6);
            painter.setPen(QPen(QColor(128, 89, 46), 1.6));
            painter.drawLine(position + QPointF(4, -4), position + QPointF(8, -9));
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255, 190, 72));
            painter.drawEllipse(position + QPointF(8, -9), 2.2, 2.2);
            painter.setBrush(QColor(255, 140, 55, 110));
            painter.drawEllipse(position + QPointF(9, -11), 4.5, 4.5);
            break;
        }
        }
    }
}

void GameWidget::paintEffects(QPainter& painter)
{
    for (const VisualEffect& effect : world_.effects()) {
        const float t = qBound(0.0f, effect.age / qMax(0.05f, effect.duration), 1.0f);
        const float fade = 1.0f - t;
        const QColor color = effect.color.isValid() ? effect.color : kGold;

        switch (effect.type) {
        case EffectType::Explosion: {
            const qreal radius = effect.radius * (0.35f + 0.65f * t);
            QRadialGradient blast(effect.position, radius);
            blast.setColorAt(0.0, alphaColor(QColor(255, 232, 160), 0.72f * fade));
            blast.setColorAt(0.35, alphaColor(color, 0.55f * fade));
            blast.setColorAt(1.0, alphaColor(color, 0.0f));
            painter.setPen(Qt::NoPen);
            painter.setBrush(blast);
            painter.drawEllipse(effect.position, radius, radius);
            painter.setPen(QPen(alphaColor(QColor(255, 213, 128), 0.8f * fade), 2.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(effect.position, radius * 0.75, radius * 0.75);
            break;
        }
        case EffectType::MagicBurst: {
            const qreal radius = effect.radius * (0.4f + 0.6f * t);
            painter.setPen(QPen(alphaColor(color, 0.8f * fade), 2.0));
            painter.setBrush(alphaColor(color, 0.12f * fade));
            painter.drawEllipse(effect.position, radius, radius);
            painter.setPen(Qt::NoPen);
            painter.setBrush(alphaColor(QColor(220, 249, 255), 0.85f * fade));
            for (int i = 0; i < 6; ++i) {
                const float angle = static_cast<float>(i) * 1.0472f + t * 1.7f;
                const QPointF p = effect.position
                                  + QPointF(std::cos(angle), std::sin(angle)) * radius * 0.9;
                painter.drawEllipse(p, 2.2, 2.2);
            }
            break;
        }
        case EffectType::HitSpark: {
            const qreal radius = effect.radius * (0.35f + 0.65f * t);
            painter.setPen(QPen(alphaColor(color, 0.85f * fade), 2.0));
            for (int i = 0; i < 6; ++i) {
                const float angle = static_cast<float>(i) * 1.0472f;
                const QPointF dir(std::cos(angle), std::sin(angle));
                painter.drawLine(effect.position + dir * radius * 0.25,
                                 effect.position + dir * radius);
            }
            painter.setPen(Qt::NoPen);
            painter.setBrush(alphaColor(color, 0.75f * fade));
            painter.drawEllipse(effect.position, 2.4, 2.4);
            break;
        }
        case EffectType::DeathPuff: {
            painter.setPen(Qt::NoPen);
            for (int i = 0; i < 6; ++i) {
                const float angle = static_cast<float>(i) * 1.0472f + 0.3f;
                const qreal spread = effect.radius * 0.35f + t * effect.radius * 0.8f;
                const QPointF p = effect.position
                                  + QPointF(std::cos(angle) * spread,
                                            std::sin(angle) * spread * 0.55f - t * 18.0f);
                painter.setBrush(alphaColor(color, 0.5f * fade));
                painter.drawEllipse(p, 4.0 + t * 3.0, 4.0 + t * 3.0);
            }
            break;
        }
        case EffectType::GoldText:
        case EffectType::Leak: {
            QFont font = gameFont(effect.type == EffectType::Leak ? 15 : 14, true);
            const QRectF rect(effect.position.x() - 90,
                              effect.position.y() - effect.age * 34.0 - 12,
                              180, 26);
            const int alpha = static_cast<int>(255 * fade);
            QColor textColor = color;
            textColor.setAlpha(qBound(0, alpha, 255));
            drawShadowText(painter,
                           rect,
                           Qt::AlignCenter,
                           effect.text,
                           textColor,
                           font,
                           1);
            break;
        }
        case EffectType::BossEnrage: {
            const qreal radius = effect.radius * (0.35f + 0.6f * t);
            painter.setPen(QPen(alphaColor(color, 0.8f * fade), 3.0));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(effect.position, radius, radius);
            QFont font = gameFont(16, true);
            const QRectF rect(effect.position.x() - 80,
                              effect.position.y() - radius - 28,
                              160, 24);
            painter.setFont(font);
            painter.setPen(alphaColor(QColor(255, 214, 190), fade));
            painter.drawText(rect, Qt::AlignCenter, effect.text);
            break;
        }
        case EffectType::WaveAnnouncement: {
            const float alpha = qMin(1.0f, (1.0f - t) * 2.5f);
            drawBannerText(painter, effect.position, effect.text, color, alpha, 28);
            break;
        }
        case EffectType::WaveCleared: {
            const float alpha = qMin(1.0f, (1.0f - t) * 2.5f);
            drawBannerText(painter, effect.position, effect.text, color, alpha, 22);
            break;
        }
        }
    }
}

void GameWidget::paintMessage(QPainter& painter)
{
    if (world_.messageTimer() <= 0.0f || world_.message().isEmpty())
        return;

    QFont font = gameFont(14, true);
    QFontMetrics metrics(font);
    const float fade = qMin(1.0f, world_.messageTimer() / 0.45f);
    const int textWidth = metrics.horizontalAdvance(world_.message());
    const int width = qMin(GameConfig::kFieldWidth - 40, textWidth + 48);
    const QRectF rect((GameConfig::kFieldWidth - width) * 0.5, 12, width, 32);

    painter.setPen(QPen(alphaColor(kGold, 0.65f * fade), 1.3));
    painter.setBrush(QColor(18, 14, 10, static_cast<int>(205 * fade)));
    painter.drawRoundedRect(rect, 9, 9);
    drawShadowText(painter,
                   rect,
                   Qt::AlignCenter,
                   world_.message(),
                   alphaColor(kCream, fade),
                   font,
                   1);
}

void GameWidget::paintOverlays(QPainter& painter)
{
    // Boss 血条
    const Enemy* boss = nullptr;
    for (const auto& enemy : world_.enemies()) {
        if (enemy->alive() && enemy->type() == EnemyType::Boss) {
            boss = enemy.get();
            break;
        }
    }

    if (boss) {
        const QRectF panel((GameConfig::kFieldWidth - 420) * 0.5, 52, 420, 54);
        painter.setPen(QPen(QColor(170, 68, 54, 200), 1.4));
        painter.setBrush(QColor(22, 16, 12, 205));
        painter.drawRoundedRect(panel, 9, 9);

        QFont titleFont = gameFont(14, true);
        painter.setFont(titleFont);
        painter.setPen(QColor(255, 222, 184));
        painter.drawText(QRectF(panel.left() + 14, panel.top() + 6, 240, 20),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         boss->displayName());
        if (boss->isEnraged()) {
            painter.setPen(QColor(242, 88, 70));
            painter.drawText(QRectF(panel.right() - 84, panel.top() + 6, 70, 20),
                             Qt::AlignRight | Qt::AlignVCenter,
                             QStringLiteral("狂暴"));
        }

        const QRectF bar(panel.left() + 14, panel.top() + 30, panel.width() - 28, 14);
        painter.setPen(QPen(QColor(80, 38, 30), 1.0));
        painter.setBrush(QColor(40, 25, 20));
        painter.drawRoundedRect(bar, 5, 5);
        const float ratio = boss->healthRatio();
        QLinearGradient barGradient(bar.topLeft(), bar.topRight());
        barGradient.setColorAt(0.0, QColor(224, 74, 57));
        barGradient.setColorAt(0.5, QColor(240, 113, 67));
        barGradient.setColorAt(1.0, QColor(250, 170, 82));
        painter.setPen(Qt::NoPen);
        painter.setBrush(barGradient);
        painter.drawRoundedRect(QRectF(bar.left() + 1,
                                       bar.top() + 1,
                                       (bar.width() - 2) * qBound(0.0f, ratio, 1.0f),
                                       bar.height() - 2),
                                4, 4);

        painter.setPen(QColor(245, 228, 205));
        painter.setFont(gameFont(11, true));
        painter.drawText(QRectF(panel.right() - 126, panel.top() + 29, 112, 16),
                         Qt::AlignRight | Qt::AlignVCenter,
                         QStringLiteral("%1 / %2").arg(qRound(boss->hp())).arg(qRound(boss->maxHp())));
    }

    // 控制提示
    if (!world_.isGameOver()) {
        const QRectF hint(14, GameConfig::kFieldHeight - 34, 330, 24);
        painter.setPen(QPen(QColor(235, 205, 135, 60), 1.0));
        painter.setBrush(QColor(18, 14, 10, 135));
        painter.drawRoundedRect(hint, 7, 7);
        painter.setFont(gameFont(11));
        painter.setPen(QColor(230, 220, 198, 170));
        painter.drawText(hint, Qt::AlignCenter,
                         QStringLiteral("空格 下一波 · P 暂停 · F 加速 · R 重开"));
    }

    // 暂停遮罩
    if (paused_ && !world_.isGameOver()) {
        painter.fillRect(0, 0, GameConfig::kFieldWidth, GameConfig::kFieldHeight,
                         QColor(11, 9, 7, 138));
        QFont titleFont = gameFont(42, true);
        drawShadowText(painter,
                       QRectF(0, 286, GameConfig::kFieldWidth, 64),
                       Qt::AlignCenter,
                       QStringLiteral("已暂停"),
                       QColor(255, 234, 190),
                       titleFont,
                       3);
        drawShadowText(painter,
                       QRectF(0, 354, GameConfig::kFieldWidth, 30),
                       Qt::AlignCenter,
                       QStringLiteral("按 P 继续游戏，或者继续建造防御塔"),
                       QColor(214, 200, 174),
                       gameFont(16),
                       1);
    }

    // 胜利 / 失败遮罩
    if (world_.isGameOver()) {
        painter.fillRect(0, 0, GameConfig::kFieldWidth, GameConfig::kFieldHeight,
                         QColor(14, 11, 8, 184));

        const bool victory = world_.isVictory();
        const bool finalVictory = victory && !world_.hasNextLevel();
        const QColor titleColor = victory ? QColor(255, 221, 128) : QColor(236, 104, 86);
        const QString title = victory
                                  ? (finalVictory ? QStringLiteral("全部关卡完成！")
                                                  : QStringLiteral("边境守住了！"))
                                  : QStringLiteral("防线失守");
        const QString subtitle = victory
                                     ? (finalVictory
                                            ? QStringLiteral("两路敌军尽数击退，边境重新恢复了宁静。")
                                            : QStringLiteral("巨魔酋长被击退，边境重新恢复了宁静。"))
                                     : QStringLiteral("敌人攻破了城堡，整军再战吧。");
        const QString stats = victory
                                  ? QStringLiteral("击杀 %1 · 剩余生命 %2 · 完成 %3 / %4 波")
                                        .arg(world_.kills())
                                        .arg(world_.lives())
                                        .arg(world_.waves().completedWaves())
                                        .arg(world_.waves().totalWaves())
                                  : QStringLiteral("击杀 %1 · 停止在第 %2 / %3 波")
                                        .arg(world_.kills())
                                        .arg(world_.waves().displayWaveNumber())
                                        .arg(world_.waves().totalWaves());

        drawShadowText(painter,
                       QRectF(0, 232, GameConfig::kFieldWidth, 80),
                       Qt::AlignCenter,
                       title,
                       titleColor,
                       gameFont(48, true),
                       3);
        drawShadowText(painter,
                       QRectF(0, 324, GameConfig::kFieldWidth, 32),
                       Qt::AlignCenter,
                       subtitle,
                       QColor(240, 228, 204),
                       gameFont(18),
                       1);
        drawShadowText(painter,
                       QRectF(0, 372, GameConfig::kFieldWidth, 28),
                       Qt::AlignCenter,
                       stats,
                       QColor(208, 194, 168),
                       gameFont(15),
                       1);

        const QRectF line((GameConfig::kFieldWidth - 300) * 0.5, 422, 300, 2);
        painter.setPen(Qt::NoPen);
        painter.setBrush(alphaColor(titleColor, 0.6f));
        painter.drawRect(line);

        QString hintText = QStringLiteral("按 R 重新开始，或点击右侧「重新开始」");
        if (victory && world_.hasNextLevel()) {
            hintText = QStringLiteral("点击右侧「进入第%1关」继续，或按 R 重试本关")
                           .arg(chineseNumber(world_.currentLevel() + 2));
        } else if (victory) {
            hintText = QStringLiteral("全部关卡完成，按 R 可重试本关，或点击关卡标签切换");
        }
        drawShadowText(painter,
                       QRectF(0, 444, GameConfig::kFieldWidth, 30),
                       Qt::AlignCenter,
                       hintText,
                       QColor(214, 201, 176),
                       gameFont(14),
                       1);
    }
}

// ---------------------------------------------------------------------------
// 右侧指挥面板
// ---------------------------------------------------------------------------

void GameWidget::paintLevelTabs(QPainter& painter)
{
    for (int i = 0; i < static_cast<int>(levelTabRects_.size()); ++i) {
        const QRectF rect = levelTabRects_[i];
        const bool active = world_.currentLevel() == i;
        const bool hot = rect.contains(mousePosition_);

        QColor fill;
        QColor border;
        QColor text;
        if (active) {
            fill = QColor(199, 164, 93);
            border = QColor(245, 214, 144);
            text = QColor(35, 27, 17);
        } else {
            fill = hot ? QColor(62, 51, 36) : QColor(34, 29, 22);
            border = hot ? QColor(215, 181, 104) : QColor(88, 73, 49, 160);
            text = hot ? kCream : kMuted;
        }

        painter.setPen(QPen(border, active ? 1.4 : 1.0));
        painter.setBrush(fill);
        painter.drawRoundedRect(rect, 6, 6);
        painter.setFont(gameFont(11, true));
        painter.setPen(text);
        painter.drawText(rect, Qt::AlignCenter,
                         QStringLiteral("%1关").arg(chineseNumber(i + 1)));
    }
}

void GameWidget::paintBestiaryButton(QPainter& painter)
{
    const bool hot = bestiaryRect_.contains(mousePosition_);

    QLinearGradient background(bestiaryRect_.topLeft(), bestiaryRect_.bottomLeft());
    background.setColorAt(0.0, hot ? QColor(85, 69, 46) : QColor(55, 46, 33));
    background.setColorAt(1.0, QColor(35, 29, 22));
    painter.setPen(QPen(hot ? QColor(223, 187, 106) : QColor(116, 95, 61),
                        hot ? 1.6 : 1.1));
    painter.setBrush(background);
    painter.drawRoundedRect(bestiaryRect_.adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);

    const QPointF iconCenter(bestiaryRect_.left() + 20.0, bestiaryRect_.center().y());
    QPainterPath leftPage;
    leftPage.moveTo(iconCenter.x() - 8, iconCenter.y() - 6);
    leftPage.lineTo(iconCenter.x(), iconCenter.y() - 4);
    leftPage.lineTo(iconCenter.x(), iconCenter.y() + 8);
    leftPage.lineTo(iconCenter.x() - 8, iconCenter.y() + 6);
    leftPage.closeSubpath();
    QPainterPath rightPage;
    rightPage.moveTo(iconCenter.x(), iconCenter.y() - 4);
    rightPage.lineTo(iconCenter.x() + 8, iconCenter.y() - 6);
    rightPage.lineTo(iconCenter.x() + 8, iconCenter.y() + 6);
    rightPage.lineTo(iconCenter.x(), iconCenter.y() + 8);
    rightPage.closeSubpath();

    painter.setPen(QPen(QColor(232, 198, 122), 1.2));
    painter.setBrush(QColor(74, 58, 38));
    painter.drawPath(leftPage);
    painter.setBrush(QColor(91, 71, 46));
    painter.drawPath(rightPage);
    painter.setPen(QPen(QColor(232, 198, 122), 1.0));
    painter.drawLine(QPointF(iconCenter.x(), iconCenter.y() - 4),
                     QPointF(iconCenter.x(), iconCenter.y() + 8));

    painter.setFont(gameFont(12, true));
    painter.setPen(hot ? kCream : QColor(233, 217, 184));
    painter.drawText(QRectF(bestiaryRect_.left() + 32,
                            bestiaryRect_.top(),
                            34,
                            bestiaryRect_.height()),
                     Qt::AlignCenter,
                     QStringLiteral("图鉴"));
}

void GameWidget::paintPanel(QPainter& painter)
{
    QLinearGradient background(GameConfig::kFieldWidth, 0,
                               GameConfig::kFieldWidth, GameConfig::kFieldHeight);
    background.setColorAt(0.0, kPanelTop);
    background.setColorAt(0.55, QColor(31, 26, 20));
    background.setColorAt(1.0, kPanelBottom);
    painter.fillRect(GameConfig::kFieldWidth, 0,
                     GameConfig::kPanelWidth, GameConfig::kFieldHeight,
                     background);

    QRadialGradient glow(QPointF(GameConfig::kFieldWidth + 150, 50), 260);
    glow.setColorAt(0.0, QColor(233, 190, 95, 24));
    glow.setColorAt(1.0, QColor(233, 190, 95, 0));
    painter.fillRect(GameConfig::kFieldWidth, 0,
                     GameConfig::kPanelWidth, GameConfig::kFieldHeight,
                     glow);

    painter.setPen(QPen(QColor(10, 8, 6), 3.0));
    painter.drawLine(QPointF(GameConfig::kFieldWidth, 0),
                     QPointF(GameConfig::kFieldWidth, GameConfig::kFieldHeight));
    painter.setPen(QPen(kPanelLine, 1.0));
    painter.drawLine(QPointF(GameConfig::kFieldWidth + 1.5, 0),
                     QPointF(GameConfig::kFieldWidth + 1.5, GameConfig::kFieldHeight));

    const qreal x = GameConfig::kFieldWidth + 20.0;
    const qreal width = 260.0;

    // 标题
    drawShadowText(painter,
                   QRectF(x, 14, width, 42),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("边境戍卫"),
                   kGold,
                   gameFont(28, true),
                   2);
    paintBestiaryButton(painter);
    drawShadowText(painter,
                   QRectF(x, 54, width, 24),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("第 %1 关 · %2")
                       .arg(world_.currentLevel() + 1)
                       .arg(world_.levelName()),
                   kMuted,
                   gameFont(12),
                   1);
    paintLevelTabs(painter);
    drawDivider(painter, x, x + width, 82);

    // 金币
    painter.setPen(QPen(QColor(92, 76, 50, 150), 1.0));
    painter.setBrush(QColor(19, 16, 12, 150));
    painter.drawRoundedRect(goldBoxRect_, 8, 8);
    drawCoin(painter, goldBoxRect_.center() + QPointF(-32, -1), 12);
    drawShadowText(painter,
                   QRectF(goldBoxRect_.left() + 46, goldBoxRect_.top() + 3, 76, 30),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString::number(world_.gold()),
                   kCream,
                   gameFont(22, true),
                   1);
    painter.setFont(gameFont(11));
    painter.setPen(kMuted);
    painter.drawText(QRectF(goldBoxRect_.left() + 47, goldBoxRect_.top() + 31, 70, 18),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("金币"));

    // 生命
    painter.setPen(QPen(QColor(92, 76, 50, 150), 1.0));
    painter.setBrush(QColor(19, 16, 12, 150));
    painter.drawRoundedRect(livesBoxRect_, 8, 8);
    drawHeart(painter, livesBoxRect_.center() + QPointF(-34, -1), 12);
    drawShadowText(painter,
                   QRectF(livesBoxRect_.left() + 42, livesBoxRect_.top() + 3, 78, 30),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QString::number(world_.lives()),
                   kCream,
                   gameFont(22, true),
                   1);
    painter.setFont(gameFont(11));
    painter.setPen(kMuted);
    painter.drawText(QRectF(livesBoxRect_.left() + 43, livesBoxRect_.top() + 31, 70, 18),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("生命"));

    // 波次信息
    painter.setPen(QPen(QColor(92, 76, 50, 150), 1.0));
    painter.setBrush(QColor(19, 16, 12, 150));
    painter.drawRoundedRect(waveBoxRect_, 8, 8);

    const WaveManager& waves = world_.waves();
    painter.setFont(gameFont(14, true));
    painter.setPen(kCream);
    painter.drawText(QRectF(waveBoxRect_.left() + 13, waveBoxRect_.top() + 5, 150, 22),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("波次  %1 / %2")
                         .arg(waves.displayWaveNumber())
                         .arg(waves.totalWaves()));

    painter.setFont(gameFont(11));
    painter.setPen(kMuted);
    QString remainingText;
    if (world_.state() == GameState::Fighting)
        remainingText = QStringLiteral("剩余 %1").arg(world_.enemiesRemaining());
    else if (world_.state() == GameState::Preparing)
        remainingText = QStringLiteral("准备阶段");
    else
        remainingText = QStringLiteral("—");
    painter.drawText(QRectF(waveBoxRect_.right() - 96, waveBoxRect_.top() + 5, 84, 22),
                     Qt::AlignRight | Qt::AlignVCenter,
                     remainingText);

    painter.setFont(gameFont(11));
    painter.setPen(QColor(200, 178, 132, 220));
    painter.drawText(QRectF(waveBoxRect_.left() + 13, waveBoxRect_.top() + 27, 234, 20),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     waves.currentWaveTitle());

    // 下一波按钮；任意一关胜利后该按钮变为进入下一关。
    QString nextWaveText;
    bool nextWaveEnabled = world_.canStartNextWave();
    const bool nextLevelAvailable = world_.state() == GameState::Victory && world_.hasNextLevel();
    if (nextLevelAvailable) {
        nextWaveEnabled = true;
        nextWaveText = QStringLiteral("进入第%1关")
                           .arg(chineseNumber(world_.currentLevel() + 2));
    } else if (world_.state() == GameState::Fighting) {
        nextWaveText = QStringLiteral("战斗中 · 剩余 %1").arg(world_.enemiesRemaining());
    } else if (world_.state() == GameState::Victory) {
        nextWaveText = QStringLiteral("全部关卡完成");
    } else if (world_.state() == GameState::Defeat) {
        nextWaveText = QStringLiteral("防线已经失守");
    } else if (nextWaveEnabled) {
        nextWaveText = QStringLiteral("召唤下一波 · 第 %1 波")
                           .arg(waves.displayWaveNumber());
    } else {
        nextWaveText = QStringLiteral("没有更多波次");
    }
    const bool nextHot = nextWaveRect_.contains(mousePosition_);
    drawButton(painter, nextWaveRect_, nextWaveText, nextWaveEnabled, nextHot, true);

    // 暂停与加速
    const bool controlsEnabled = !world_.isGameOver();
    drawButton(painter,
               pauseRect_,
               paused_ ? QStringLiteral("继续游戏") : QStringLiteral("暂停"),
               controlsEnabled,
               pauseRect_.contains(mousePosition_));
    drawButton(painter,
               speedRect_,
               speed_ >= 2.0f ? QStringLiteral("速度 ×2") : QStringLiteral("速度 ×1"),
               controlsEnabled,
               speedRect_.contains(mousePosition_));

    drawDivider(painter, x, x + width, 324);

    if (selectedPad_ < 0 || selectedPad_ >= static_cast<int>(world_.pads().size())) {
        // 未选中建造点时的操作说明
        drawShadowText(painter,
                       QRectF(x, 334, width, 30),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       QStringLiteral("指挥说明"),
                       kGold,
                       gameFont(17, true),
                       1);

        const QString defenseLine = world_.map().goalCount() > 1
                                        ? QStringLiteral("敌人到达北堡或南堡会扣除生命")
                                        : QStringLiteral("敌人到达右侧城堡会扣除生命");
        const QString lines[] = {
            QStringLiteral("点击地图上的圆形石台建造防御塔"),
            QStringLiteral("点击已建成的防御塔，可升级或出售"),
            defenseLine,
            QStringLiteral("兵营士兵会拦路，法师塔无视护甲"),
            QStringLiteral("火炮塔可以清理密集的敌人"),
            QStringLiteral("红色标记显示下一波路线与兵力"),
            QStringLiteral("守住全部波次即可获得胜利")
        };

        painter.setFont(gameFont(12));
        for (int i = 0; i < 7; ++i) {
            const qreal y = 384.0 + i * 36.0;
            painter.setPen(Qt::NoPen);
            painter.setBrush(alphaColor(kGold, 0.75f));
            QPolygonF diamond;
            diamond << QPointF(x + 5, y + 8)
                    << QPointF(x + 10, y + 13)
                    << QPointF(x + 5, y + 18)
                    << QPointF(x, y + 13);
            painter.drawPolygon(diamond);
            painter.setPen(QColor(224, 211, 184));
            painter.drawText(QRectF(x + 18, y, width - 18, 26),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             lines[i]);
        }

        painter.setFont(gameFont(11));
        painter.setPen(QColor(180, 164, 132, 200));
        painter.drawText(QRectF(x, 630, width, 22),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("提示：右键可取消选择"));
    } else {
        const Tower* tower = world_.towerAt(selectedPad_);
        if (!tower) {
            // 建造菜单
            drawShadowText(painter,
                           QRectF(x, 334, width, 28),
                           Qt::AlignLeft | Qt::AlignVCenter,
                           QStringLiteral("建造防御塔"),
                           kGold,
                           gameFont(17, true),
                           1);
            painter.setFont(gameFont(11));
            painter.setPen(kMuted);
            painter.drawText(QRectF(x, 360, width, 18),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QStringLiteral("选择一种防御塔守住这条道路"));

            for (int i = 0; i < 4; ++i)
                paintBuildCard(painter, i, buildCardRects_[i]);

            painter.setFont(gameFont(10));
            painter.setPen(QColor(180, 164, 132, 190));
            painter.drawText(QRectF(x, 634, width, 20),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QStringLiteral("点击地图上的其他石台可以切换位置"));
        } else {
            paintTowerInfo(painter, *tower);
        }
    }

    // 重新开始
    drawButton(painter,
               restartRect_,
               QStringLiteral("重新开始（R）"),
               true,
               restartRect_.contains(mousePosition_));
}

void GameWidget::paintBuildCard(QPainter& painter, int index, const QRectF& rect)
{
    const TowerType type = static_cast<TowerType>(index);
    const int cost = buildCostFor(type);
    const bool affordable = world_.gold() >= cost;
    const bool hot = hoveredBuild_ == index;
    const bool gameOver = world_.isGameOver();

    QLinearGradient gradient(rect.topLeft(), rect.bottomLeft());
    gradient.setColorAt(0.0, hot ? QColor(71, 60, 43) : QColor(44, 38, 29));
    gradient.setColorAt(1.0, hot ? QColor(52, 43, 31) : QColor(34, 29, 22));
    painter.setPen(QPen(hot ? QColor(219, 183, 104) : QColor(88, 73, 49, 190),
                        hot ? 1.8 : 1.0));
    painter.setBrush(gradient);
    painter.drawRoundedRect(rect, 7, 7);

    const QRectF iconRect(rect.left() + 9, rect.top() + 5, 46, 48);
    painter.setPen(QPen(QColor(90, 76, 52, 150), 1.0));
    painter.setBrush(QColor(23, 20, 15, 180));
    painter.drawRoundedRect(iconRect, 6, 6);

    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(iconRect.adjusted(1, 1, -1, -1), 5, 5);
    painter.setClipPath(clip);
    painter.translate(iconRect.center().x(), iconRect.bottom() - 14.0);
    painter.scale(0.52, 0.52);
    drawTowerArt(painter, type, 1, 0.0f, 0.0f, animTime_, index);
    painter.restore();

    const qreal textLeft = rect.left() + 64.0;
    const qreal textWidth = rect.width() - 74.0;

    QFont nameFont = gameFont(14, true);
    if (hot)
        nameFont.setBold(true);
    painter.setFont(nameFont);
    painter.setPen(gameOver || !affordable ? QColor(190, 178, 157) : kCream);
    painter.drawText(QRectF(textLeft, rect.top() + 5, textWidth - 44, 22),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     towerNameFor(type));

    QFont costFont = gameFont(12, true);
    painter.setFont(costFont);
    const QColor costColor = affordable ? kGold : kDanger;
    painter.setPen(costColor);
    painter.drawText(QRectF(rect.right() - 62, rect.top() + 6, 38, 20),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QString::number(cost));
    drawCoin(painter, QPointF(rect.right() - 13, rect.top() + 16), 5.0);

    painter.setFont(gameFont(10));
    painter.setPen(gameOver || !affordable ? QColor(148, 137, 119) : kMuted);
    painter.drawText(QRectF(textLeft, rect.top() + 29, textWidth, 22),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     towerTaglineFor(type));
}

void GameWidget::paintTowerInfo(QPainter& painter, const Tower& tower)
{
    const qreal x = GameConfig::kFieldWidth + 20.0;
    const qreal width = 260.0;

    drawShadowText(painter,
                   QRectF(x, 334, width, 30),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   tower.displayName(),
                   kGold,
                   gameFont(18, true),
                   1);
    painter.setFont(gameFont(12, true));
    painter.setPen(kCream);
    painter.drawText(QRectF(x, 334, width, 30),
                     Qt::AlignRight | Qt::AlignVCenter,
                     QStringLiteral("Lv.%1 / %2")
                         .arg(tower.level())
                         .arg(GameConfig::kMaxTowerLevel));

    painter.setFont(gameFont(11));
    painter.setPen(kMuted);
    painter.drawText(QRectF(x, 366, width, 58),
                     Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                     tower.description());

    painter.setFont(gameFont(11));
    painter.setPen(QColor(237, 221, 190));
    painter.drawText(QRectF(x, 430, width, 50),
                     Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                     tower.statsText());

    const bool maxed = tower.maxed();
    QString upgradeText;
    if (maxed)
        upgradeText = QStringLiteral("已达最高等级");
    else
        upgradeText = QStringLiteral("升级到 Lv.%1 · %2 金币")
                          .arg(tower.level() + 1)
                          .arg(tower.upgradeCost());

    drawButton(painter,
               upgradeRect_,
               upgradeText,
               !maxed,
               upgradeRect_.contains(mousePosition_),
               true);

    drawButton(painter,
               sellRect_,
               QStringLiteral("出售 · 返还 %1 金币").arg(tower.sellValue()),
               true,
               sellRect_.contains(mousePosition_));

    painter.setFont(gameFont(10));
    painter.setPen(QColor(180, 164, 132, 190));
    painter.drawText(QRectF(x, 624, width, 20),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("石台旁的圆环表示防御塔的作用范围"));
}
