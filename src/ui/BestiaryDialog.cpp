#include "BestiaryDialog.h"

#include "core/Enemy.h"

#include <QEvent>
#include <QFont>
#include <QIcon>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRadialGradient>
#include <QtGlobal>

namespace
{
const QColor kPanelTop(39, 33, 25);
const QColor kPanelBottom(23, 19, 14);
const QColor kPanelLine(92, 75, 48);
const QColor kGold(231, 198, 112);
const QColor kCream(247, 237, 216);
const QColor kMuted(174, 160, 134);

QFont bookFont(int pixelSize, bool bold = false)
{
    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPixelSize(pixelSize);
    font.setBold(bold);
    return font;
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
                    int shadowOffset = 1)
{
    painter.setFont(font);
    painter.setPen(QColor(0, 0, 0, 150));
    painter.drawText(rect.translated(shadowOffset, shadowOffset), flags, text);
    painter.setPen(color);
    painter.drawText(rect, flags, text);
}

QColor accentColor(EnemyType type)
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

QString descriptionFor(EnemyType type)
{
    switch (type) {
    case EnemyType::Goblin:
        return QStringLiteral("速度快、血量低，常成群试探防线。");
    case EnemyType::Orc:
        return QStringLiteral("中等血量并带少量护甲，适合用魔法或集火处理。");
    case EnemyType::Warg:
        return QStringLiteral("高速突进单位，容易越过火力空隙。");
    case EnemyType::DarkKnight:
        return QStringLiteral("重甲单位，物理伤害大幅减免，并具有减速抗性。");
    case EnemyType::Ogre:
        return QStringLiteral("高血量，会持续缓慢自愈。");
    case EnemyType::Boss:
        return QStringLiteral("最终 Boss，低血量时狂暴加速，并具有减速抗性。");
    }
    return {};
}

void drawMedallion(QPainter& painter, const QPointF& center, EnemyType type)
{
    const QColor accent = accentColor(type);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 65));
    painter.drawEllipse(center + QPointF(0, 4), 39, 39);

    QRadialGradient glow(center + QPointF(-9, -12), 55);
    glow.setColorAt(0.0, alphaColor(accent.lighter(130), 0.5f));
    glow.setColorAt(1.0, QColor(16, 13, 10, 240));
    painter.setPen(QPen(QColor(47, 39, 28), 2.0));
    painter.setBrush(glow);
    painter.drawEllipse(center, 37, 37);

    painter.setPen(QPen(alphaColor(accent, 0.75f), 1.2));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(center, 31, 31);

    painter.save();
    painter.translate(center);
    painter.scale(1.15, 1.15);

    switch (type) {
    case EnemyType::Goblin: {
        painter.setPen(QPen(QColor(28, 45, 19), 1.3));
        painter.setBrush(QColor(104, 160, 78));
        painter.drawPolygon(QPolygonF() << QPointF(-19, -13)
                                        << QPointF(-28, -23)
                                        << QPointF(-9, -19));
        painter.drawPolygon(QPolygonF() << QPointF(19, -13)
                                        << QPointF(28, -23)
                                        << QPointF(9, -19));
        painter.setBrush(QColor(114, 174, 82));
        painter.drawEllipse(QPointF(0, 0), 19, 21);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(246, 85, 48));
        painter.drawEllipse(QPointF(-7, -3), 4, 4.5);
        painter.drawEllipse(QPointF(7, -3), 4, 4.5);
        painter.setPen(QPen(QColor(40, 55, 26), 1.5));
        painter.drawLine(QPointF(-5, 10), QPointF(5, 10));
        break;
    }
    case EnemyType::Orc: {
        painter.setPen(QPen(QColor(23, 38, 17), 1.3));
        painter.setBrush(QColor(78, 116, 61));
        painter.drawEllipse(QPointF(0, 0), 19, 22);
        painter.setBrush(QColor(94, 82, 57));
        painter.drawRoundedRect(QRectF(-17, 8, 34, 10), 4, 4);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(242, 212, 152));
        painter.drawPolygon(QPolygonF() << QPointF(-9, -16)
                                        << QPointF(-13, -4)
                                        << QPointF(-3, -6));
        painter.drawPolygon(QPolygonF() << QPointF(9, -16)
                                        << QPointF(13, -4)
                                        << QPointF(3, -6));
        painter.setBrush(QColor(238, 165, 64));
        painter.drawEllipse(QPointF(-7, -6), 3.4, 3.4);
        painter.drawEllipse(QPointF(7, -6), 3.4, 3.4);
        break;
    }
    case EnemyType::Warg: {
        painter.setPen(QPen(QColor(39, 36, 31), 1.3));
        painter.setBrush(QColor(128, 120, 109));
        painter.drawPolygon(QPolygonF() << QPointF(-20, -18)
                                        << QPointF(-25, -32)
                                        << QPointF(-8, -22));
        painter.drawPolygon(QPolygonF() << QPointF(20, -18)
                                        << QPointF(25, -32)
                                        << QPointF(8, -22));
        painter.drawEllipse(QPointF(0, 0), 21, 17);
        painter.setBrush(QColor(117, 108, 97));
        painter.drawEllipse(QPointF(0, 12), 14, 10);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(245, 211, 95));
        painter.drawEllipse(QPointF(-8, -3), 3.2, 3.2);
        painter.drawEllipse(QPointF(8, -3), 3.2, 3.2);
        painter.setBrush(QColor(52, 44, 38));
        painter.drawEllipse(QPointF(0, 12), 5, 4);
        painter.setPen(QPen(QColor(234, 228, 212), 1.6));
        painter.drawLine(QPointF(-8, 19), QPointF(-5, 25));
        painter.drawLine(QPointF(8, 19), QPointF(5, 25));
        break;
    }
    case EnemyType::DarkKnight: {
        painter.setPen(QPen(QColor(20, 21, 25), 1.4));
        painter.setBrush(QColor(64, 68, 78));
        painter.drawEllipse(QPointF(0, 1), 18, 21);
        painter.setBrush(QColor(79, 83, 93));
        painter.drawRoundedRect(QRectF(-17, -26, 34, 20), 6, 6);
        painter.setPen(QPen(QColor(35, 37, 43), 1.5));
        painter.drawLine(QPointF(-16, -13), QPointF(16, -13));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(233, 60, 45));
        painter.drawEllipse(QPointF(-7, -8), 3.4, 2.4);
        painter.drawEllipse(QPointF(7, -8), 3.4, 2.4);
        painter.setPen(QPen(QColor(226, 226, 226), 1.8));
        painter.setBrush(QColor(123, 130, 145));
        painter.drawEllipse(QPointF(-19, 7), 8, 11);
        painter.setPen(QPen(QColor(233, 196, 96), 1.4));
        painter.drawLine(QPointF(-19, 1), QPointF(-19, 13));
        break;
    }
    case EnemyType::Ogre: {
        painter.setPen(QPen(QColor(42, 33, 21), 1.4));
        painter.setBrush(QColor(128, 104, 70));
        painter.drawEllipse(QPointF(0, 0), 22, 24);
        painter.setBrush(QColor(168, 142, 95));
        painter.drawEllipse(QPointF(0, 7), 13, 13);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(243, 228, 188));
        painter.drawPolygon(QPolygonF() << QPointF(-9, -18)
                                        << QPointF(-14, -5)
                                        << QPointF(-4, -8));
        painter.drawPolygon(QPolygonF() << QPointF(9, -18)
                                        << QPointF(14, -5)
                                        << QPointF(4, -8));
        painter.setBrush(QColor(247, 192, 64));
        painter.drawEllipse(QPointF(-8, -9), 3.2, 2.8);
        painter.drawEllipse(QPointF(8, -9), 3.2, 2.8);
        break;
    }
    case EnemyType::Boss: {
        painter.setPen(QPen(QColor(28, 15, 13), 1.6));
        painter.setBrush(QColor(94, 41, 36));
        painter.drawEllipse(QPointF(0, 2), 19, 22);
        painter.setBrush(QColor(124, 55, 44));
        painter.drawEllipse(QPointF(0, 8), 11, 12);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(44, 27, 19));
        painter.drawPolygon(QPolygonF() << QPointF(-13, -19)
                                        << QPointF(-21, -30)
                                        << QPointF(-7, -25));
        painter.drawPolygon(QPolygonF() << QPointF(13, -19)
                                        << QPointF(21, -30)
                                        << QPointF(7, -25));
        painter.setBrush(QColor(238, 197, 85));
        painter.drawPolygon(QPolygonF() << QPointF(-10, -27)
                                        << QPointF(-7, -35)
                                        << QPointF(-3, -29)
                                        << QPointF(0, -38)
                                        << QPointF(3, -29)
                                        << QPointF(7, -35)
                                        << QPointF(10, -27));
        painter.setBrush(QColor(255, 237, 150));
        painter.drawEllipse(QPointF(-6, -9), 3.4, 2.8);
        painter.drawEllipse(QPointF(6, -9), 3.4, 2.8);
        break;
    }
    }

    painter.restore();
}

void drawStatPill(QPainter& painter,
                  const QRectF& rect,
                  const QString& text,
                  const QColor& fill,
                  const QColor& border,
                  const QColor& textColor)
{
    painter.setPen(QPen(border, 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(rect, 7, 7);
    painter.setFont(bookFont(11, true));
    painter.setPen(textColor);
    painter.drawText(rect, Qt::AlignCenter, text);
}
}

BestiaryDialog::BestiaryDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("敌军图鉴"));
    setWindowFlags(Qt::Dialog | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    setWindowIcon(parent ? parent->windowIcon() : QIcon());
    setModal(true);
    setFixedSize(1040, 620);
    setMouseTracking(true);

    closeRect_ = QRectF(930, 22, 80, 30);
    buildEntries();
}

void BestiaryDialog::buildEntries()
{
    entries_.clear();
    for (EnemyType type : allEnemyTypes()) {
        std::unique_ptr<Enemy> enemy = createEnemy(type, 1);
        Entry entry;
        entry.type = type;
        entry.name = enemy->displayName();
        entry.hp = enemy->maxHp();
        entry.speed = enemy->speed();
        entry.armor = enemy->armor();
        entry.bounty = enemy->bounty();
        entry.leakDamage = enemy->leakDamage();
        entry.description = descriptionFor(type);
        entries_.push_back(entry);
    }
}

void BestiaryDialog::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QLinearGradient background(0, 0, 0, height());
    background.setColorAt(0.0, kPanelTop);
    background.setColorAt(0.55, QColor(31, 26, 20));
    background.setColorAt(1.0, kPanelBottom);
    painter.fillRect(rect(), background);

    QRadialGradient glow(QPointF(width() * 0.5, 0), 520);
    glow.setColorAt(0.0, QColor(233, 190, 95, 22));
    glow.setColorAt(1.0, QColor(233, 190, 95, 0));
    painter.fillRect(rect(), glow);

    painter.setPen(QPen(kPanelLine, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(rect().adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);

    drawShadowText(painter,
                   QRectF(34, 16, 500, 42),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("敌军图鉴"),
                   kGold,
                   bookFont(28, true),
                   2);
    drawShadowText(painter,
                   QRectF(36, 56, 760, 24),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("查看敌方血量、移动速度与特殊能力，守住每一条路线"),
                   kMuted,
                   bookFont(12),
                   1);

    QLinearGradient divider(34, 90, width() - 34, 90);
    divider.setColorAt(0.0, QColor(200, 160, 80, 30));
    divider.setColorAt(0.5, QColor(200, 160, 80, 140));
    divider.setColorAt(1.0, QColor(200, 160, 80, 30));
    painter.setPen(QPen(QBrush(divider), 1.0));
    painter.drawLine(QPointF(34, 90), QPointF(width() - 34, 90));

    const qreal cardWidth = 480.0;
    const qreal cardHeight = 140.0;
    const qreal gapX = 20.0;
    for (int i = 0; i < static_cast<int>(entries_.size()); ++i) {
        const Entry& entry = entries_[i];
        const int column = i % 2;
        const int row = i / 2;
        const QRectF card(30.0 + column * (cardWidth + gapX),
                          106.0 + row * (cardHeight + 14.0),
                          cardWidth,
                          cardHeight);

        painter.setPen(QPen(QColor(92, 75, 48, 190), 1.1));
        painter.setBrush(QColor(30, 25, 19, 232));
        painter.drawRoundedRect(card, 10, 10);

        painter.setPen(Qt::NoPen);
        painter.setBrush(alphaColor(accentColor(entry.type), 0.7f));
        painter.drawRoundedRect(QRectF(card.left() + 12, card.top() + 9, 3, card.height() - 18),
                                1.5, 1.5);

        drawMedallion(painter, card.topLeft() + QPointF(66, 70), entry.type);

        drawShadowText(painter,
                       QRectF(card.left() + 122, card.top() + 10, 270, 30),
                       Qt::AlignLeft | Qt::AlignVCenter,
                       entry.name,
                       kCream,
                       bookFont(20, true),
                       1);

        if (entry.type == EnemyType::Boss) {
            const QRectF badge(card.right() - 66, card.top() + 14, 50, 22);
            painter.setPen(QPen(QColor(221, 112, 91, 200), 1.0));
            painter.setBrush(QColor(101, 37, 31, 220));
            painter.drawRoundedRect(badge, 11, 11);
            painter.setFont(bookFont(10, true));
            painter.setPen(QColor(255, 220, 200));
            painter.drawText(badge, Qt::AlignCenter, QStringLiteral("首领"));
        }

        painter.setFont(bookFont(11));
        painter.setPen(QColor(208, 194, 168));
        painter.drawText(QRectF(card.left() + 122, card.top() + 40, 342, 36),
                         Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
                         entry.description);

        const qreal pillY = card.top() + 84;
        const QRectF hpPill(card.left() + 122, pillY, 92, 24);
        const QRectF speedPill(card.left() + 222, pillY, 136, 24);
        const QRectF armorPill(card.left() + 366, pillY, 88, 24);
        drawStatPill(painter,
                     hpPill,
                     QStringLiteral("血量 %1").arg(qRound(entry.hp)),
                     QColor(73, 30, 27, 210),
                     QColor(177, 76, 66, 190),
                     QColor(255, 212, 202));
        drawStatPill(painter,
                     speedPill,
                     QStringLiteral("移动速度 %1").arg(qRound(entry.speed)),
                     QColor(25, 55, 67, 210),
                     QColor(83, 156, 174, 190),
                     QColor(200, 238, 247));
        drawStatPill(painter,
                     armorPill,
                     QStringLiteral("护甲 %1%").arg(qRound(entry.armor * 100.0f)),
                     QColor(54, 47, 37, 210),
                     QColor(134, 112, 77, 190),
                     QColor(232, 215, 182));

        painter.setFont(bookFont(10));
        painter.setPen(QColor(174, 160, 134, 200));
        painter.drawText(QRectF(card.left() + 122, card.top() + 112, 338, 18),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QStringLiteral("赏金 %1 · 漏怪伤害 %2")
                             .arg(entry.bounty)
                             .arg(entry.leakDamage));
    }

    QLinearGradient closeGradient(closeRect_.topLeft(), closeRect_.bottomLeft());
    closeGradient.setColorAt(0.0, closeHot_ ? QColor(151, 117, 58) : QColor(119, 92, 46));
    closeGradient.setColorAt(1.0, closeHot_ ? QColor(96, 70, 32) : QColor(76, 55, 26));
    painter.setPen(QPen(closeHot_ ? QColor(232, 197, 120) : QColor(199, 163, 88), 1.2));
    painter.setBrush(closeGradient);
    painter.drawRoundedRect(closeRect_, 8, 8);
    painter.setFont(bookFont(12, true));
    painter.setPen(QColor(255, 240, 206));
    painter.drawText(closeRect_, Qt::AlignCenter, QStringLiteral("关闭"));

    painter.setFont(bookFont(11));
    painter.setPen(QColor(174, 160, 134, 190));
    painter.drawText(QRectF(34, 574, 760, 22),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("按 Esc 或点击右上角「关闭」返回战场；以上为未受伤时的基础属性"));
}

void BestiaryDialog::mouseMoveEvent(QMouseEvent* event)
{
    closeHot_ = closeRect_.contains(event->position());
    setCursor(closeHot_ ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void BestiaryDialog::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && closeRect_.contains(event->position())) {
        accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void BestiaryDialog::leaveEvent(QEvent* event)
{
    Q_UNUSED(event);
    closeHot_ = false;
    setCursor(Qt::ArrowCursor);
    update();
}
