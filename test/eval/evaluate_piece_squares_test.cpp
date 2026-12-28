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
            material + knightScore,
        "position evaluation should combine material and piece placement");

  if (failures == 0) {
    std::cout << "All piece-square evaluation tests passed.\n";
  }
  return failures == 0 ? 0 : 1;
}
