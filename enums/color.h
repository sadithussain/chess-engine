#ifndef COLOR_H
#define COLOR_H

#include <cstdint>

/**
 * The side to move, or the color of a piece.
 *
 * White is 0 and black is 1, so a Color indexes the per-color arrays on Board
 * the same way colorIndex() does.
 */
enum class Color : uint8_t {
  White = 0,
  Black = 1,
};

/**
 * Returns the index of a color, used to index a per-color array.
 *
 * Color::White is 0 and Color::Black is 1. That matches colorIndex(Piece),
 * which also returns 0 for white and 1 for black.
 *
 * @param color A color. Values other than Color::White and Color::Black are
 *              not valid indices.
 * @return 0 for white, 1 for black.
 */
constexpr int colorIndex(Color color) {
  return static_cast<int>(color);
}

#endif