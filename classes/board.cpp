#include "board.h"
#include "tables.h"
#include <bit>
#include <cassert>
#include <cstdlib>

using namespace std;

// Constructor: squares is already filled with Piece::Empty by the default
// member initializer in board.h, and the bitboards are zero-initialized, so
// there is nothing else to set up here.
Board::Board() {}

// Returns a board in the standard starting position.
//
// Each loop iteration handles one file, 0 = a through 7 = h. White's back rank
// goes on rank 1 (square file) and black's on rank 8 (square file + 56). Both
// back ranks use the same left-to-right order, so the queens share the d-file
// and the kings share the e-file.
Board Board::startingPosition() {
  Board board;
  // Both sides start able to castle on either wing. No en passant square is
  // set, because the optional starts empty.
  board.castlingRights.fill(CastlingRights{true, true});

  // Piece order on the back rank from file a to file h. Each array is indexed
  // by file.
  constexpr array<Piece, 8> whiteBackRank = {
      Piece::WhiteRook,   Piece::WhiteKnight, Piece::WhiteBishop,
      Piece::WhiteQueen,  Piece::WhiteKing,   Piece::WhiteBishop,
      Piece::WhiteKnight, Piece::WhiteRook};
  constexpr array<Piece, 8> blackBackRank = {
      Piece::BlackRook,   Piece::BlackKnight, Piece::BlackBishop,
      Piece::BlackQueen,  Piece::BlackKing,   Piece::BlackBishop,
      Piece::BlackKnight, Piece::BlackRook};

  for (int file = FILE_A; file <= FILE_H; file++) {
    board.putPiece(whiteBackRank[file], file);
    board.putPiece(Piece::WhitePawn, file + 8 * RANK_2);
    board.putPiece(Piece::BlackPawn, file + 8 * RANK_7);
    board.putPiece(blackBackRank[file], file + 8 * RANK_8);
  }

  return board;
}

// Returns the piece on a square by reading it straight from the square array.
Piece Board::pieceAt(int square) const {
  assert(validSquareIndex(square));
  return squares[square];
}

// Places a piece by updating the square array and the matching type and color
// bitboards. The target square must be empty.
void Board::putPiece(Piece piece, int square) {
  // Catch bad input early: the square must be on the board, and the target
  // square must be empty so we don't leave stale bits in the bitboards.
  assert(validSquareIndex(square));
  assert(squares[square] == Piece::Empty);

  // Look up which type and color bitboards this piece belongs to.
  const auto type = typeIndex(piece);
  const auto color = colorIndex(piece);

  // Piece::Empty and other invalid values give an out-of-range type or color
  // index, so this also checks that the piece itself is valid.
  assert(type >= 0 && type < static_cast<int>(types.size()));
  assert(color >= 0 && color < static_cast<int>(colors.size()));

  // Build a mask with only this square's bit set.
  const auto bit = uint64_t(1) << square;

  // Store the piece in the square array so pieceAt() can see it.
  updatePiece(piece,square,1);
  squares[square] = piece;

  // Set this square's bit in the matching type bitboard and color bitboard.
  types[type] |= bit;
  colors[color] |= bit;
}

// Removes a piece by clearing the square and the matching type and color bits,
// then returns the removed piece. Returns Piece::Empty if there was nothing to
// remove.
Piece Board::removePiece(int square) {
  // Read the piece that is currently on the square so we know which bitboards
  // to update and what to return. pieceAt() also asserts that square is valid.
  const Piece piece = pieceAt(square);

  // Nothing to remove, so leave the board unchanged.
  if (piece == Piece::Empty)
    return Piece::Empty;

  // Clear the square in the square array.
  updatePiece(piece,square,-1);
  squares[square] = Piece::Empty;

  // Look up the type and color indices the same way putPiece() does, and build
  // a mask with only this square's bit set.
  const auto type = typeIndex(piece);
  const auto color = colorIndex(piece);
  const auto bit = uint64_t(1) << square;

  // Clear this square's bit in the matching type bitboard and color bitboard.
  types[type] &= ~bit;
  colors[color] &= ~bit;

  return piece;
}

uint64_t Board::getOccupiedBitboard() const {
  return getWhiteBitboard() | getBlackBitboard();
}

// Returns true if any piece of byColor attacks the given square.
//
// Attacks are tested from the target square rather than from each piece.
// Knight and king moves are symmetric, so a piece attacks the square exactly
// when it stands on a square the target attacks. Pawn captures are not
// symmetric: the squares a pawn of byColor would capture from are the squares
// a pawn of the other color attacks. Sliding rays use the full occupancy, and
// queens are tested on both the bishop rays and the rook rays.
bool Board::isSquareAttacked(int square, Color byColor) const {
  // Catch bad input early: the square must be on the board, and byColor must
  // be Color::White or Color::Black.
  assert(validSquareIndex(square));
  validColorIndex(byColor);

  // Blockers for the sliding rays. A piece of either color ends a ray.
  uint64_t occupied = getOccupiedBitboard();

  // One bitboard per piece type for the attacking color.
  uint64_t pawns = getPawnBitboard(byColor);
  uint64_t knights = getKnightBitboard(byColor);
  uint64_t bishops = getBishopBitboard(byColor);
  uint64_t rooks = getRookBitboard(byColor);
  uint64_t queens = getQueenBitboard(byColor);
  uint64_t kings = getKingBitboard(byColor);

  // A pawn attacks one rank forward, so the pawns that can capture onto this
  // square sit one rank behind it. Those squares are exactly the attack map of
  // a pawn of the other color standing on the target square.
  const Color oppositeColor =
      byColor == Color::White ? Color::Black : Color::White;

  // Each term is non-zero when at least one piece of that type stands on a
  // square attacked from the target. Queens ride both the diagonal rays and
  // the orthogonal rays. A piece on the target square is not in any of these
  // maps, so it does not count as attacking itself.
  return (knightAttacks(square) & knights) != 0 ||
         (pawnAttacks(square, oppositeColor) & pawns) != 0 ||
         (kingAttacks(square) & kings) != 0 ||
         (bishopAttacks(square, occupied) & (bishops | queens)) != 0 ||
         (rookAttacks(square, occupied) & (rooks | queens)) != 0;
}

// Returns the index of the king of the given color. The king bitboard has
// exactly one bit set when there is exactly one king. Its index is the square.
int Board::getKingSquare(Color side) const {
  // Any other color would index past the end of the colors array.
  validColorIndex(side);

  // Keep only the kings of this color.
  uint64_t kingBoard = getKingBitboard(side);

  // Exactly one king. Zero or several kings would make the square ambiguous.
  assert(std::has_single_bit(kingBoard));

  // countr_zero counts the zero bits below the lowest set bit, which is the
  // index of that set bit.
  return std::countr_zero(kingBoard);
}

// Returns true if the king of the given color is attacked by the opposite
// color. The king's square is found first, then tested as an attack target.
bool Board::inCheck(Color side) const {
  validColorIndex(side);

  // Locate the king. getKingSquare() checks that exactly one king exists.
  int kingSquare = getKingSquare(side);

  // The attacker is the other side. A white king is in check from black pieces
  // and a black king from white pieces.
  return isSquareAttacked(kingSquare,
                          side == Color::White ? Color::Black : Color::White);
}

// Returns a bitboard of the knights of the given color. The knight type
// bitboard is intersected with that color's bitboard, so only knights of side
// remain.
uint64_t Board::getKnightBitboard(Color side) const {
  validColorIndex(side);
  return types[1] & colors[colorIndex(side)];
}

// Returns a bitboard of the bishops of the given color. The bishop type
// bitboard is intersected with that color's bitboard.
uint64_t Board::getBishopBitboard(Color side) const {
  validColorIndex(side);
  return types[2] & colors[colorIndex(side)];
}

// Returns a bitboard of the rooks of the given color. The rook type bitboard is
// intersected with that color's bitboard.
uint64_t Board::getRookBitboard(Color side) const {
  validColorIndex(side);
  return types[3] & colors[colorIndex(side)];
}

// Returns a bitboard of the queens of the given color. The queen type bitboard
// is intersected with that color's bitboard.
uint64_t Board::getQueenBitboard(Color side) const {
  validColorIndex(side);
  return types[4] & colors[colorIndex(side)];
}

// Returns a bitboard of the king of the given color. The result is 0 if that
// side has no king on the board.
uint64_t Board::getKingBitboard(Color side) const {
  validColorIndex(side);
  return types[5] & colors[colorIndex(side)];
}

// Returns a bitboard of the pawns of the given color. The pawn type bitboard is
// intersected with that color's bitboard.
uint64_t Board::getPawnBitboard(Color side) const {
  validColorIndex(side);
  return types[0] & colors[colorIndex(side)];
}

// Returns a bitboard of every white piece.
uint64_t Board::getWhiteBitboard() const {
  return colors[colorIndex(Color::White)];
}

// Returns a bitboard of every black piece.
uint64_t Board::getBlackBitboard() const {
  return colors[colorIndex(Color::Black)];
}

// Collects the index of every set bit in bitboard, in ascending order. Each
// iteration finds the lowest set bit, records its square, and clears it, so the
// loop runs once per occupied square rather than once per bit position.
vector<int> Board::getOccupiedSquares(uint64_t bitboard) {
  vector<int> occupiedSquares;
  while (bitboard != 0) {
    // Index of the lowest set bit. bitboard is nonzero here, so this is 0-63.
    int square = countr_zero(bitboard);
    occupiedSquares.push_back(square);
    // Clear the lowest set bit so the next iteration finds the next occupied
    // square.
    bitboard &= ~(uint64_t(1) << square);
  }
  return occupiedSquares;
}

// Returns true if the square is on the starting rank for a pawn of the given
// color. Pawns begin on rank 2 for white and rank 7 for black, and only a pawn
// still on its starting rank may push two squares.
bool Board::pawnStartingRank(int square, Color color) {
  // Catch bad input early: the square must be on the board, and the color must
  // be Color::White or Color::Black.
  assert(validSquareIndex(square));
  validColorIndex(color);

  // Split out the rank (row, 0-7) from the square index; the file does not
  // matter here.
  int rank = square / 8;

  // White pawns start on rank 2 and black pawns on rank 7.
  return rank == (color == Color::White ? RANK_2 : RANK_7);
}

// Returns true if the index refers to a square on the board, that is, one in
// the range 0-63 inclusive. This is the range check the other square routines
// assert on.
bool Board::validSquareIndex(int square) { return square >= 0 && square < 64; }

// Applies a move that was already accepted as legal. The mover is lifted, a
// capture (including en passant) is removed, a castling rook is slid beside the
// king, and the piece is placed on the destination. Castling rights and the en
// passant square are updated to match.
Board::Undo Board::makeMove(const Move &move) {
  auto rights = castlingRights;
  auto ep = enPassantSquare;
  // Lift the mover. Its type decides the special cases below.
  const Piece fromPiece = removePiece(move.from);
  const bool pawn =
      fromPiece == Piece::WhitePawn || fromPiece == Piece::BlackPawn;
  const bool king =
      fromPiece == Piece::WhiteKing || fromPiece == Piece::BlackKing;
  const Color side = static_cast<Color>(colorIndex(fromPiece));
  // One rank forward as a square-index change: up for white, down for black.
  const int step = side == Color::White ? 8 : -8;

  // A diagonal pawn step onto the en passant square captures the pawn one rank
  // behind the empty landing square. Every other capture is on move.to.
  int captureSquare = move.to;
  if (pawn && enPassantSquare == move.to && move.from % 8 != move.to % 8 &&
      pieceAt(move.to) == Piece::Empty) {
    captureSquare = move.to - step;
  }
  const Piece captured = removePiece(captureSquare);

  if (king) {
    // Moving the king loses both castling rights.
    clearKingsideCastlingRight(side);
    clearQueensideCastlingRight(side);
    const int home = (side == Color::White ? RANK_1 : RANK_8) * 8 + FILE_E;
    // Kingside: the h-file rook slides to the f-file, beside the king on g.
    // Queenside: the a-file rook slides to the d-file, beside the king on c.
    if (move.from == home && move.to == home + 2) {
      putPiece(removePiece(home + 3), home + 1);
    } else if (move.from == home && move.to == home - 2) {
      putPiece(removePiece(home - 4), home - 1);
    }
  }
  // A rook that leaves its corner, or is captured there, loses that wing.
  clearCastlingRightForRook(fromPiece, move.from);
  clearCastlingRightForRook(captured, captureSquare);

  // An empty promotion field means the piece stays what it was.
  const Piece placedPiece =
      move.promotion == Piece::Empty ? fromPiece : move.promotion;
  putPiece(placedPiece, move.to);

  // A two-square pawn push leaves the skipped square as the en passant target.
  // Every other move clears it.
  if (pawn && move.to - move.from == 2 * step) {
    setEnPassantSquare(move.from + step);
  } else {
    clearEnPassantSquare();
  }
  return {rights,ep,fromPiece,captured,captureSquare};
}

void Board::unmakeMove(Move m,const Undo &u){
  removePiece(m.to);
  putPiece(u.mover,m.from);
  if(u.captured!=Piece::Empty) putPiece(u.captured,u.captureSquare);
  if(typeIndex(u.mover)==5 && abs(m.to-m.from)==2){
    bool shortSide=m.to>m.from;
    putPiece(removePiece(m.from+(shortSide?1:-1)),m.from+(shortSide?3:-4));
  }
  castlingRights=u.rights;
  enPassantSquare=u.ep;
}

// Drops the queenside right when a rook leaves or is taken on the a-file, and
// the kingside right for the h-file. Other pieces and other squares do nothing.
void Board::clearCastlingRightForRook(Piece piece, int square) {
  if (piece != Piece::WhiteRook && piece != Piece::BlackRook)
    return;
  const Color side = static_cast<Color>(colorIndex(piece));
  const int rank = side == Color::White ? RANK_1 : RANK_8;
  // The a-file rook is queenside and the h-file rook is kingside.
  if (square == rank * 8 + FILE_A)
    clearQueensideCastlingRight(side);
  else if (square == rank * 8 + FILE_H)
    clearKingsideCastlingRight(side);
}

// True while an en passant target square is set.
bool Board::hasEnPassantSquare() const { return enPassantSquare.has_value(); }

// The en passant target square. Call only when hasEnPassantSquare() is true.
int Board::getEnPassantSquare() const { return enPassantSquare.value(); }

// Records the square a pawn skipped, which the opponent may capture onto.
void Board::setEnPassantSquare(int square) {
  assert(validSquareIndex(square));
  enPassantSquare = square;
}

// Clears the en passant target. Most moves do this.
void Board::clearEnPassantSquare() { enPassantSquare.reset(); }

// True while this side may still castle kingside.
bool Board::hasKingsideCastlingRight(Color side) const {
  validColorIndex(side);
  return castlingRights[colorIndex(side)].kingSide;
}

// True while this side may still castle queenside.
bool Board::hasQueensideCastlingRight(Color side) const {
  validColorIndex(side);
  return castlingRights[colorIndex(side)].queenSide;
}

// Forgets the kingside castling right for this side.
void Board::clearKingsideCastlingRight(Color side) {
  validColorIndex(side);
  castlingRights[colorIndex(side)].kingSide = false;
}

// Forgets the queenside castling right for this side.
void Board::clearQueensideCastlingRight(Color side) {
  validColorIndex(side);
  castlingRights[colorIndex(side)].queenSide = false;
}

// Any other color would index past the end of the per-color arrays.
void Board::validColorIndex(Color side) {
  assert(side == Color::White || side == Color::Black);
}

bool Board::insufficientMaterial() const {
  uint64_t bishops = 0, knights = 0;
  for (auto c : {Color::White, Color::Black}) {
    if (getPawnBitboard(c) || getRookBitboard(c) || getQueenBitboard(c))
      return false;
    bishops |= getBishopBitboard(c);
    knights |= getKnightBitboard(c);
  }
  constexpr uint64_t dark = 0xaa55aa55aa55aa55ULL;
  if (knights)
    return std::popcount(knights | bishops) == 1;
  return !(bishops & dark) || !(bishops & ~dark);
}

using namespace tables;
void Board::updatePiece(Piece p, int sq, int sign) {
  placement ^= dataTables.keys[int(p) * 64 + sq];
  for (int eg = 0; eg < 2; eg++)
    scores[eg] += sign * dataTables.value[eg][int(p)][sq];
}
uint64_t Board::key(Color side) const {
  int rights = castlingRights[0].kingSide + 2 * castlingRights[0].queenSide +
               4 * castlingRights[1].kingSide + 8 * castlingRights[1].queenSide;
  return placement ^ dataTables.keys[960 + rights] ^
         dataTables.keys[976 + int(side)] ^
         (enPassantSquare ? dataTables.keys[512 + *enPassantSquare] : 0);
}
uint64_t Board::between(int a, int b) { return geo.gaps[a][b]; }
uint64_t Board::knightAttacks(int s) { return geo.knights[s]; }
uint64_t Board::kingAttacks(int s) { return geo.kings[s]; }
uint64_t Board::pawnAttacks(int s, Color c) { return geo.pawns[int(c)][s]; }
uint64_t Board::bishopAttacks(int s, uint64_t occ) { return slide(s, occ, 4); }
uint64_t Board::rookAttacks(int s, uint64_t occ) { return slide(s, occ, 0); }
uint64_t Board::queenAttacks(int s, uint64_t occ) {
  return slide(s, occ, 0) | slide(s, occ, 4);
}
bool Board::squareIsOccupied(int s, uint64_t occ) {
  assert(validSquareIndex(s));
  return occ & (1ULL << s);
}
