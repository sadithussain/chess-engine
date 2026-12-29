#include "../../namespaces/eval.h"
#include "../test_support.h"

using namespace testsupport;

int main() {
  const Board mirrored = makeBoard({{WK, Square::E1}, {BK, Square::E8},
                                    {WB, Square::C3}, {BB, Square::C6}});
  CHECK(eval::evaluatePieceSquares(mirrored, White) == 0 &&
            eval::evaluatePieceSquares(mirrored, Black) == 0,
        "bishops on mirrored ranks should receive equal bonuses");

  const Board knights = makeBoard({{WK, Square::E1}, {BK, Square::E8},
                                   {WN, Square::D4}, {BN, Square::A8}});
  const int knightScore = eval::evaluatePieceSquares(knights, White);
  CHECK(knightScore > 0, "a central knight should score above a corner knight");
  CHECK(eval::evaluatePieceSquares(knights, Black) == -knightScore,
        "switching sides should flip the placement score");

  const Board bishops = makeBoard({{WK, Square::E1}, {BK, Square::E8},
                                   {WB, Square::C3}, {BB, Square::C8}});
  CHECK(eval::evaluatePieceSquares(bishops, White) > 0,
        "a developed bishop should score above a back-rank bishop");

  Board withMaterialAdvantage = knights;
  withMaterialAdvantage.putPiece(WR, index(Square::A1));
  const int material = eval::evaluateMaterial(withMaterialAdvantage, White);
  CHECK(eval::evaluatePosition(withMaterialAdvantage, White) ==
            material + knightScore + 18,
        "position evaluation should include the rook on an open file");

  const Board passed = makeBoard({{WK, Square::E1}, {BK, Square::E8},
                                  {WP, Square::B6}, {BP, Square::H7}});
  CHECK(eval::evaluatePosition(passed, White) > 50, "advanced passed pawn");
  CHECK(eval::evaluatePosition(passed, Black) == -eval::evaluatePosition(passed, White),
        "perspective should flip the entire score");
  const Board doubled = makeBoard({{WK, Square::E1}, {BK, Square::E8},
      {WP, Square::A2}, {WP, Square::A3}, {BP, Square::A7}, {BP, Square::B7}});
  CHECK(eval::evaluatePosition(doubled, White) < 0, "isolated doubled pawns");
  const Board kings = makeBoard({{WK, Square::D4}, {BK, Square::A8},
                                 {WP, Square::A2}, {BP, Square::A7}});
  CHECK(eval::evaluatePosition(kings, White) > 0, "active endgame king");
  CHECK(eval::evaluatePosition(Board::startingPosition(), White) == 0,
        "starting position is balanced");

  if (failures == 0) {
    std::cout << "All piece-square evaluation tests passed.\n";
  }
  return failures == 0 ? 0 : 1;
}
