#include "GameWindow.h"
#include "Layout.h"
#include "Art.h"
#include "../dialogs/Overlay.h"
#include "../mock/MockGame.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <algorithm>

namespace gems {
using namespace layout;
GameWindow::GameWindow(std::unique_ptr<Game> game, bool isDemo, bool silent)
    : normal(std::move(game)), script(std::make_unique<MockGame>(true)), demo(isDemo) {
    setWindowTitle("星夜鎏金");
    setMouseTracking(true);
    setMinimumSize(750, 500);
    setAttribute(Qt::WA_OpaquePaintEvent);
    resize(1080, 720);
    loadArt();
    setWindowIcon(QIcon(stones[4]));
    sound.muted = silent;
    if (!silent)
        sound.start();
    restart();
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, [this]() {
        int ms = int(std::clamp<qint64>(clock.restart(), 1, 64));
        if (!isMinimized())
            tick(ms);
    });
    clock.start();
    timer.start(16);
}

void GameWindow::restart() {
    rules = finished = false;
    selected = hover = {};
    effects = {};
    shake = messageTime = hintTime = 0;
    anim.reset(engine().start());
    score = anim.shown.score;
    suggestion = demo ? engine().hint() : std::nullopt;
    update();
}
void GameWindow::changeMode() {
    demo = !demo;
    restart();
}
void GameWindow::showHint() {
    selected = {};
    suggestion = engine().hint();
    hintTime = 3.5;
    if (!suggestion)
        toast("当前没有提示");
}
void GameWindow::toast(QString s) {
    message = s;
    messageTime = 1.45;
}

void GameWindow::click(Cell cell) {
    if (anim.busy() || rules || finished)
        return;
    if (!cell.valid() || selected == cell) {
        selected = {};
        return;
    }
    if (!demo)
        suggestion.reset();
    if (!selected.valid() || std::abs(selected.r - cell.r) + std::abs(selected.c - cell.c) != 1) {
        selected = cell;
        sound.play(Sound::Tap);
        return;
    }
    Cell a = selected;
    selected = {};
    messageTime = 0;
    anim.play(a, cell, engine().swap(a, cell));
    sound.play(Sound::Swap);
}

// 每次进入新阶段只触发一次音效和粒子。结算必须等待最后一轮动画。
void GameWindow::transition(Playback::Phase previous) {
    using P = Playback;
    if (anim.phase == P::Return)
        sound.play(Sound::Back);
    if (anim.phase == P::Clear) {
        auto &round = anim.round();
        QPointF pos;
        for (Cell c : round.clear)
            pos += center(c);
        effects.score(pos / round.clear.size(), round.points, int(anim.index) + 1);
        sound.play(anim.index ? Sound::Chain : Sound::Clear);
    }
    if (previous == P::Clear || anim.phase == P::Rest)
        sound.play(Sound::Land);
    if (anim.phase == P::Idle) {
        if (previous == P::Return)
            toast(demo ? "请交换标记的两颗宝石" : "未形成三连，步数不变");
        if (previous == P::Shuffle)
            toast("无可用交换，已重新排布");
        finished = anim.shown.result != Result::Playing;
        if (finished)
            sound.play(anim.shown.result == Result::Win ? Sound::Win : Sound::Lose);
    }
}
void GameWindow::tick(int ms) {
    double dt = ms * .001;
    seconds += dt;
    effects.update(dt);
    shake = std::max(0., shake - dt);
    messageTime -= dt;
    if (!demo && (hintTime -= dt) <= 0)
        suggestion.reset();
    auto previous = anim.phase;
    double old = anim.progress();
    if (anim.advance(ms))
        transition(previous);
    if (previous == Playback::Clear && old < .42 && anim.progress() >= .42) {
        for (auto c : anim.round().clear)
            effects.burst(center(c), anim.shown.board[c.r][c.c]);
        if (anim.round().clear.size() >= 4 || anim.index >= 2)
            shake = .2;
    }
    score += (anim.shown.score - score) * (1 - std::exp(-dt * 11));
    if (!anim.busy() || std::abs(score - anim.shown.score) < .5)
        score = anim.shown.score;
    update();
}

QTransform GameWindow::view() const {
    double k = std::min(width() / W, height() / H);
    QTransform m;
    m.translate((width() - W * k) * .5, (height() - H * k) * .5);
    m.scale(k, k);
    return m;
}
void GameWindow::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton)
        return;
    mouse = view().inverted().map(e->position());
    if (rules || finished) {
        if (overlay::accept.contains(mouse)) {
            if (rules)
                rules = false;
            else
                restart();
        }
        return;
    }
    if (speaker.contains(mouse)) {
        sound.toggle();
        sound.start();
        return;
    }
    if (anim.busy())
        return;
    if (mode.contains(mouse))
        changeMode();
    else if (help.contains(mouse))
        rules = true;
    else if (reset.contains(mouse))
        restart();
    else if (hint.contains(mouse))
        showHint();
    else
        click(cellAt(mouse));
    update();
}
void GameWindow::mouseMoveEvent(QMouseEvent *e) {
    mouse = view().inverted().map(e->position());
    hover = cellAt(mouse);
    bool hand = (rules || finished)
                    ? overlay::accept.contains(mouse)
                    : (speaker.contains(mouse) ||
                       (!anim.busy() && (hover.valid() || mode.contains(mouse) || help.contains(mouse) ||
                                         hint.contains(mouse) || reset.contains(mouse))));
    setCursor(hand ? Qt::PointingHandCursor : Qt::ArrowCursor);
}
void GameWindow::leaveEvent(QEvent *) {
    mouse = {-1, -1};
    hover = {};
}
void GameWindow::keyPressEvent(QKeyEvent *e) {
    if (e->isAutoRepeat())
        return;
    int k = e->key();
    if (k == Qt::Key_M) {
        sound.toggle();
        sound.start();
        return;
    }
    if (anim.busy())
        return;
    if (k == Qt::Key_Escape) {
        rules = false;
        selected = {};
        if (!demo)
            suggestion.reset();
        return;
    }
    if (rules) {
        if (k == Qt::Key_Return)
            rules = false;
        return;
    }
    if (k == Qt::Key_D)
        changeMode();
    else if (k == Qt::Key_R || (finished && k == Qt::Key_Return))
        restart();
    else if (!finished && k == Qt::Key_H)
        showHint();
    else if (!finished && k == Qt::Key_F1)
        rules = true;
    else if (!finished && demo && k == Qt::Key_Space) {
        selected = {};
        if (auto p = engine().hint()) {
            click(p->first);
            click(p->second);
        }
    }
}
void GameWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    p.fillRect(rect(), QColor("#03091e"));
    p.setTransform(view());
    p.drawPixmap(0, 0, 1200, 800, sky);
    Effects::sky(p, seconds);
    drawHud(p);
    p.save();
    p.translate(shake * 19 * std::sin(seconds * 141), shake * 12 * std::cos(seconds * 167));
    drawBoard(p);
    effects.draw(p);
    p.restore();
    if (rules || finished)
        overlay::draw(p, anim.shown, rules, demo, mouse);
}
} // namespace gems
