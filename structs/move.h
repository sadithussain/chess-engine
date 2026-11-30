#ifndef MOVE_H
#define MOVE_H

#include "../enums/piece.h"

struct Move {
  int from;
  int to;
  Piece promotion = Piece::Empty;
};

#endif // MOVE_H