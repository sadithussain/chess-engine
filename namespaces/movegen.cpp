#include "movegen.h"
#include <cassert>

using namespace std;

// Generates pseudo-legal knight moves by walking each knight's attack map and
// dropping squares occupied by friendly pieces.
vector<Move> movegen::generateKnightMoves(const Board &board, Color side) {
  // side must be Color::White or Color::Black.
  assert(side == Color::White || side == Color::Black);
  vector<Move> moves;

  // The squares holding knights of this color, one iteration each below.
  uint64_t knightBitboard = board.getKnightBitboard(side);
  vector<int> knightSquares = Board::getOccupiedSquares(knightBitboard);

  // Our own pieces block us, so their squares are masked out of every move.
  uint64_t friendlyBitboard = side == Color::White ? board.getWhiteBitboard()
                                                   : board.getBlackBitboard();

  for (int from : knightSquares) {
    // Knight destinations, minus any square holding a friendly piece. Enemy
    // pieces remain as captures.
    uint64_t attacks = Board::knightAttacks(from) & ~friendlyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }
  }

  return moves;
}

// Generates pseudo-legal bishop moves by walking each bishop's diagonal attack
// map for the current occupancy and dropping squares occupied by friendly
// pieces.
vector<Move> movegen::generateBishopMoves(const Board &board, Color side) {
  // side must be Color::White or Color::Black.
  assert(side == Color::White || side == Color::Black);
  vector<Move> moves;

  // The squares holding bishops of this color, one iteration each below.
  uint64_t bishopBitboard = board.getBishopBitboard(side);
  vector<int> bishopSquares = Board::getOccupiedSquares(bishopBitboard);

  // Our own pieces block us, so their squares are masked out of every move.
  uint64_t friendlyBitboard = side == Color::White ? board.getWhiteBitboard()
                                                   : board.getBlackBitboard();

  // Sliding rays stop at the first piece of either color, so pass the full
  // occupancy as blockers.
  uint64_t occupiedBitboard = friendlyBitboard | board.getOccupiedBitboard();

  for (int from : bishopSquares) {
    // Diagonal destinations for this occupancy, minus friendly squares. An
    // enemy blocker stays in as a capture; squares past it were never set.
    uint64_t attacks =
        Board::bishopAttacks(from, occupiedBitboard) & ~friendlyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }
  }

  return moves;
}

// Generates pseudo-legal rook moves by walking each rook's orthogonal attack
// map for the current occupancy and dropping squares occupied by friendly
// pieces.
vector<Move> movegen::generateRookMoves(const Board &board, Color side) {
  // side must be Color::White or Color::Black.
  assert(side == Color::White || side == Color::Black);
  vector<Move> moves;

  // The squares holding rooks of this color, one iteration each below.
  uint64_t rookBitboard = board.getRookBitboard(side);
  vector<int> rookSquares = Board::getOccupiedSquares(rookBitboard);

  // Our own pieces block us, so their squares are masked out of every move.
  uint64_t friendlyBitboard = side == Color::White ? board.getWhiteBitboard()
                                                   : board.getBlackBitboard();

  // Sliding rays stop at the first piece of either color, so pass the full
  // occupancy as blockers.
  uint64_t occupiedBitboard = friendlyBitboard | board.getOccupiedBitboard();

  for (int from : rookSquares) {
    // Orthogonal destinations for this occupancy, minus friendly squares. An
    // enemy blocker stays in as a capture; squares past it were never set.
    uint64_t attacks =
        Board::rookAttacks(from, occupiedBitboard) & ~friendlyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }
  }

  return moves;
}

// Generates pseudo-legal queen moves by walking each queen's combined attack
// map for the current occupancy and dropping squares occupied by friendly
// pieces.
vector<Move> movegen::generateQueenMoves(const Board &board, Color side) {
  // side must be Color::White or Color::Black.
  assert(side == Color::White || side == Color::Black);
  vector<Move> moves;

  // The squares holding queens of this color, one iteration each below.
  uint64_t queenBitboard = board.getQueenBitboard(side);
  vector<int> queenSquares = Board::getOccupiedSquares(queenBitboard);

  // Our own pieces block us, so their squares are masked out of every move.
  uint64_t friendlyBitboard = side == Color::White ? board.getWhiteBitboard()
                                                   : board.getBlackBitboard();

  // Sliding rays stop at the first piece of either color, so pass the full
  // occupancy as blockers.
  uint64_t occupiedBitboard = friendlyBitboard | board.getOccupiedBitboard();

  for (int from : queenSquares) {
    // Combined diagonal and orthogonal destinations for this occupancy, minus
    // friendly squares. An enemy blocker stays in as a capture; squares past it
    // were never set.
    uint64_t attacks =
        Board::queenAttacks(from, occupiedBitboard) & ~friendlyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }
  }

  return moves;
}

// Generates pseudo-legal king moves by walking the king's one-square attack map
// and dropping squares occupied by friendly pieces. Castling is not generated.
vector<Move> movegen::generateKingMoves(const Board &board, Color side) {
  // side must be Color::White or Color::Black.
  assert(side == Color::White || side == Color::Black);
  vector<Move> moves;

  // The king's square. A normal position has one king, so this loop usually
  // runs once.
  uint64_t kingBitboard = board.getKingBitboard(side);
  vector<int> kingSquares = Board::getOccupiedSquares(kingBitboard);

  // Our own pieces block us, so their squares are masked out of every move.
  uint64_t friendlyBitboard = side == Color::White ? board.getWhiteBitboard()
                                                   : board.getBlackBitboard();

  for (int from : kingSquares) {
    // Adjacent destinations, minus any square holding a friendly piece. Enemy
    // pieces remain as captures.
    uint64_t attacks = Board::kingAttacks(from) & ~friendlyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }
  }

  return moves;
}

// Generates pseudo-legal pawn moves: diagonal captures onto enemy pieces, a
// one-square push onto an empty square, and a two-square push from the starting
// rank when both squares ahead are empty.
vector<Move> movegen::generatePawnMoves(const Board &board, Color side) {
  // side must be Color::White or Color::Black.
  assert(side == Color::White || side == Color::Black);
  vector<Move> moves;

  // The squares holding pawns of this color, one iteration each below.
  uint64_t pawnBitboard = board.getPawnBitboard(side);
  vector<int> pawnSquares = Board::getOccupiedSquares(pawnBitboard);

  // Pawns capture only onto enemy pieces, so the capture map is intersected
  // with the enemy occupancy below.
  uint64_t enemyBitboard = side == Color::White ? board.getBlackBitboard()
                                                : board.getWhiteBitboard();

  // A pawn push is blocked by a piece of either color, so pushes test the full
  // occupancy.
  uint64_t occupiedBitboard = board.getOccupiedBitboard();

  // One rank forward as a square-index change: up the board for white, down for
  // black. Adding it twice reaches the double-push square.
  const int step = side == Color::White ? 8 : -8;

  for (int from : pawnSquares) {
    // Diagonal captures: pawn attack squares that actually hold an enemy piece.
    uint64_t attacks = Board::pawnAttacks(from, side) & enemyBitboard;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      moves.push_back(Move{from, to});
    }

    // One-square push. Skip the pawn entirely if the square ahead is off the
    // board (a pawn on the last rank) or blocked; a blocked pawn also cannot
    // make the double push below.
    const int one = from + step;
    if (!Board::validSquareIndex(one) ||
        Board::squareIsOccupied(one, occupiedBitboard)) {
      continue;
    }
    moves.push_back(Move{from, one});

    // Two-square push, allowed only from the pawn's starting rank. The square
    // one ahead is already known empty, so only the landing square is tested.
    // It is on the board because a starting-rank pawn has two ranks ahead.
    if (Board::pawnStartingRank(from, side)) {
      const int two = one + step;
      if (!Board::squareIsOccupied(two, occupiedBitboard)) {
        moves.push_back(Move{from, two});
      }
    }
  }

  return moves;
}