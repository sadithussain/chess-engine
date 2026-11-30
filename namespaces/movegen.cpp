#include "movegen.h"

using namespace std;

vector<Move> movegen::generateKnightMoves(const Board &board, Color side) {
  vector<Move> moves;

  uint64_t knightBitboard = board.getKnightBitboard(side);
  vector<int> knightSquares = Board::getOccupiedSquares(knightBitboard);
  uint64_t friendlyBitboard = side == Color::White ? board.getWhiteBitboard()
                                                   : board.getBlackBitboard();

  for (int from : knightSquares) {
    uint64_t attacks = Board::knightAttacks(from) & ~friendlyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }
  }

  return moves;
}