#pragma once
#include "../common/Game.h"
#include <QPainter>

namespace gems::overlay {
inline const QRectF accept{490, 534, 220, 56};
void draw(QPainter &p, const State &s, bool rules, bool demo, QPointF mouse);
} // namespace gems::overlay
