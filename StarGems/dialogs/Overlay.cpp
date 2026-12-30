#include "Overlay.h"
#include "../ui/Art.h"

namespace gems::overlay {
// 临时绘制的规则与结算层，整合时可替换为组员 4 的窗口。
void draw(QPainter &p, const State &s, bool rules, bool demo, QPointF mouse) {
    using namespace art;
    p.save();
    p.fillRect(QRectF(-3000, -3000, 6000, 6000), QColor(0, 3, 20, 180));
    p.setBrush(QColor("#0d1939"));
    p.setPen(QPen(metal(174, 626), 2));
    p.drawRoundedRect(QRectF(294, 174, 612, 452), 24, 24);
    star(p, {600, 215}, 20, gold);
    QString title = rules ? "游戏规则" : (s.result == Result::Win ? "挑战成功" : "步数用尽");
    text(p, {305, 238, 590, 68}, title, 45, light, "STZhongsong");
    QStringList lines;
    if (rules && demo)
        lines = {"点击第 4 行第 4 列的红宝石，再点它下方的蓝宝石。",
                 "连续三轮消除，依次获得 90、180、360 分。", "其他交换会回退，演示结束后可以重播。"};
    else if (rules)
        lines = {"依次点击上下或左右相邻的宝石交换位置。", "横向或纵向连成三个及以上即可消除。",
                 "每颗 30 分，乘以本次交换中的连锁轮数。", "无效交换不扣步，达到目标分数即可过关。"};
    else
        lines = {QString("本局得分    %1     /     %2").arg(s.score).arg(s.target),
                 QString("剩余步数    %1").arg(s.steps),
                 demo ? "三轮连锁已完成"
                      : (s.result == Result::Win ? "已达到目标分数" : "再试一次，寻找连锁机会")};
    for (int i = 0; i < lines.size(); ++i)
        text(p, {308., 408. + (i - lines.size() * .5) * 46, 584., 46.}, lines[i], 20);
    button(p, accept, rules ? "我知道了" : (demo ? "再次演示" : "再来一局"), accept.contains(mouse),
           true);
    p.restore();
}
} // namespace gems::overlay
