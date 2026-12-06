#ifndef EVAL_H
#define EVAL_H

#include "../classes/board.h"
#include "../enums/color.h"

namespace eval {
int evaluateMaterial(const Board &board, Color side);

int evaluatePosition(const Board &board, Color side);
} // namespace eval

#endif // EVAL_H