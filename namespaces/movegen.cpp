#include "movegen.h"
#include <algorithm>
#include <cassert>

using namespace std;

// Generates pseudo-legal knight moves by walking each knight's attack map and
// dropping squares occupied by friendly pieces.
vector<Move> movegen::generateKnightMoves(const Board &board, Color side) {
  Board::validColorIndex(side);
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
  Board::validColorIndex(side);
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
  Board::validColorIndex(side);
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
  Board::validColorIndex(side);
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
// and dropping squares occupied by friendly pieces. Castling is added when the
// king is on its home square and the path is clear and not attacked.
vector<Move> movegen::generateKingMoves(const Board &board, Color side) {
  Board::validColorIndex(side);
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
    const bool white = side == Color::White;
    const int home = (white ? RANK_1 : RANK_8) * 8 + FILE_E;
    const Color enemy = white ? Color::Black : Color::White;
    const Piece rook = white ? Piece::WhiteRook : Piece::BlackRook;

    // Ordinary king moves are already in the list.
    if (from != home || board.isSquareAttacked(home, enemy)) {
      continue;
    }

    // Kingside: rook on H, empty F and G, king crosses F and lands on G.
    if (board.hasKingsideCastlingRight(side) &&
        board.pieceAt(home + 3) == rook &&
        board.pieceAt(home + 1) == Piece::Empty &&
        board.pieceAt(home + 2) == Piece::Empty &&
        !board.isSquareAttacked(home + 1, enemy) &&
        !board.isSquareAttacked(home + 2, enemy)) {
      moves.push_back(Move{from, home + 2});
    }

    // Queenside: rook on A, empty B, C, and D, king crosses D and lands on C.
    if (board.hasQueensideCastlingRight(side) &&
        board.pieceAt(home - 4) == rook &&
        board.pieceAt(home - 3) == Piece::Empty &&
        board.pieceAt(home - 2) == Piece::Empty &&
        board.pieceAt(home - 1) == Piece::Empty &&
        !board.isSquareAttacked(home - 1, enemy) &&
        !board.isSquareAttacked(home - 2, enemy)) {
      moves.push_back(Move{from, home - 2});
    }
  }

  return moves;
}

// Generates pseudo-legal pawn moves: diagonal captures onto enemy pieces, a
// one-square push onto an empty square, and a two-square push from the starting
// rank when both squares ahead are empty. The en passant square is an extra
// capture, and a landing on the last rank expands into the four promotions.
vector<Move> movegen::generatePawnMoves(const Board &board, Color side) {
  Board::validColorIndex(side);
  vector<Move> moves;

  // The squares holding pawns of this color, one iteration each below.
  uint64_t pawnBitboard = board.getPawnBitboard(side);
  vector<int> pawnSquares = Board::getOccupiedSquares(pawnBitboard);

  // Ordinary captures land on enemy pieces. The en passant square, when set,
  // is added to that set below.
  uint64_t enemyBitboard = side == Color::White ? board.getBlackBitboard()
                                                : board.getWhiteBitboard();

  // A pawn push is blocked by a piece of either color, so pushes test the full
  // occupancy.
  uint64_t occupiedBitboard = board.getOccupiedBitboard();

  // One rank forward as a square-index change: up the board for white, down for
  // black. Adding it twice reaches the double-push square.
  const int step = side == Color::White ? 8 : -8;

  // Enemy pieces are capture targets. The en passant square is an extra target
  // when it sits on the rank this side captures onto, even though it is empty.
  uint64_t captureTargets = enemyBitboard;

  if (board.hasEnPassantSquare()) {
    const int target = board.getEnPassantSquare();
    // White captures onto rank 6, black onto rank 3: the rank a double push
    // skips.
    const int targetRank = side == Color::White ? RANK_6 : RANK_3;

    if (target / 8 == targetRank) {
      captureTargets |= uint64_t{1} << target;
    }
  }

  for (int from : pawnSquares) {
    // Diagonal captures onto an enemy piece, or onto the en passant square.
    uint64_t attacks = Board::pawnAttacks(from, side) & captureTargets;
    vector<int> attackSquares = Board::getOccupiedSquares(attacks);
    for (int to : attackSquares) {
      appendPawnMove(moves, from, to, side);
    }

    // One-square push. Skip the pawn entirely if the square ahead is off the
    // board (a pawn on the last rank) or blocked; a blocked pawn also cannot
    // make the double push below.
    const int one = from + step;
    if (!Board::validSquareIndex(one) ||
        Board::squareIsOccupied(one, occupiedBitboard)) {
      continue;
    }
    appendPawnMove(moves, from, one, side);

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

// Adds a pawn move. A landing on the last rank becomes queen, rook, bishop,
// and knight promotions; any other destination is a single move.
void movegen::appendPawnMove(vector<Move> &moves, int from, int to,
                             Color side) {
  int toRank = to / 8;

  // Reaching the last rank replaces the pawn. Each choice is its own move.
  if ((toRank == RANK_8 && side == Color::White) ||
      (toRank == RANK_1 && side == Color::Black)) {
    moves.push_back(
        Move{from, to,
             side == Color::White ? Piece::WhiteQueen : Piece::BlackQueen});
    moves.push_back(Move{
        from, to, side == Color::White ? Piece::WhiteRook : Piece::BlackRook});
    moves.push_back(
        Move{from, to,
             side == Color::White ? Piece::WhiteBishop : Piece::BlackBishop});
    moves.push_back(
        Move{from, to,
             side == Color::White ? Piece::WhiteKnight : Piece::BlackKnight});
  } else {
    // Not a promotion, so this is one quiet move or capture.
    moves.push_back(Move{from, to});
  }
}

// Collects every pseudo-legal move for a color by concatenating the per-piece
// generators. The result is not filtered for leaving the mover's king in check.
vector<Move> movegen::generatePseudoLegalMoves(const Board &board, Color side) {
  vector<Move> moves;

  vector<Move> knightMoves = generateKnightMoves(board, side);
  vector<Move> bishopMoves = generateBishopMoves(board, side);
  vector<Move> rookMoves = generateRookMoves(board, side);
  vector<Move> queenMoves = generateQueenMoves(board, side);
  vector<Move> kingMoves = generateKingMoves(board, side);
  vector<Move> pawnMoves = generatePawnMoves(board, side);

  // Fixed order: knights, bishops, rooks, queens, king, then pawns.
  moves.insert(moves.end(), knightMoves.begin(), knightMoves.end());
  moves.insert(moves.end(), bishopMoves.begin(), bishopMoves.end());
  moves.insert(moves.end(), rookMoves.begin(), rookMoves.end());
  moves.insert(moves.end(), queenMoves.begin(), queenMoves.end());
  moves.insert(moves.end(), kingMoves.begin(), kingMoves.end());
  moves.insert(moves.end(), pawnMoves.begin(), pawnMoves.end());

  return moves;
}

// Keeps the pseudo-legal moves that do not leave the mover's king in check.
// Each candidate is played on a copy of the board.
vector<Move> movegen::generateLegalMoves(const Board &board, Color side) {
  vector<Move> pseudoLegalMoves = generatePseudoLegalMoves(board, side);
  vector<Move> legalMoves;

  for (const Move &move : pseudoLegalMoves) {
    Board tempBoard = board;
    tempBoard.makeMove(move);
    // A move that leaves this side's king attacked is illegal.
    if (!tempBoard.inCheck(side)) {
      legalMoves.push_back(move);
    }
  }

  return legalMoves;
}

// Plays the requested move when it is one of the legal moves for side.
// Otherwise the board is left unchanged.
bool movegen::tryMakeLegalMove(Board &board, Color side,
                               const Move &requested) {
  const auto legalMoves = generateLegalMoves(board, side);
  // Equality includes the promotion piece, so a wrong promotion is rejected.
  if (std::find(legalMoves.begin(), legalMoves.end(), requested) ==
      legalMoves.end())
    return false;

  board.makeMove(requested);
  return true;
}

long long movegen::perft(const Board &board, Color side, int depth) {
  assert(depth >= 0);

  // Reaching the requested depth counts as one leaf, even in a terminal position.
  if (depth == 0)
    return 1;

  const auto moves = generateLegalMoves(board, side);
  const Color opponent = side == Color::White ? Color::Black : Color::White;

  // With no legal moves before the cutoff, this branch contributes zero.
  long long nodes = 0;
  for (const Move &move : moves) {
    Board child = board;
    child.makeMove(move);
    nodes += perft(child, opponent, depth - 1);
  }

  return nodes;
}
