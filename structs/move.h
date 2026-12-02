#ifndef MOVE_H
#define MOVE_H

#include "../enums/piece.h"

/**
 * A move from one square to another.
 *
 * from and to are square indices in the range 0-63. promotion is Piece::Empty
 * for an ordinary move, or the piece a pawn becomes on the last rank. Two
 * moves compare equal when from, to, and promotion all match.
 */
struct Move {
  int from;
  int to;
  // Piece::Empty unless this move promotes a pawn.
  Piece promotion = Piece::Empty;

  bool operator==(const Move&) const = default;
};

#endif // MOVE_H
