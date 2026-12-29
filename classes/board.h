#ifndef BOARD_H
#define BOARD_H

#include "../enums/color.h"
#include "../enums/piece.h"
#include "../structs/castlingRights.h"
#include "../structs/move.h"
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

// Rank and file numbers, 0-based. Rank 1 is row 0 and file a is column 0, so
// square = rank * 8 + file. Names are used instead of bare numbers in the
// bounds checks.
#define RANK_1 0
#define RANK_2 1
#define RANK_3 2
#define RANK_4 3
#define RANK_5 4
#define RANK_6 5
#define RANK_7 6
#define RANK_8 7

#define FILE_A 0
#define FILE_B 1
#define FILE_C 2
#define FILE_D 3
#define FILE_E 4
#define FILE_F 5
#define FILE_G 6
#define FILE_H 7

class Board {
public:
  /**
   * Creates an empty board.
   *
   * All squares start as Piece::Empty, and no bits are set in the bitboards.
   */
  Board();

  /**
   * Returns a board in the standard chess starting position.
   *
   * Squares are numbered from white's perspective. Square 0 is a1 at the
   * bottom left, and indices increase left to right along a rank (a, b, c,
   * d, e, f, g, h), then upward one rank at a time. Rank r, file f is square
   * (r - 1) * 8 + f, with files a-h numbered 0-7.
   *
   * For each file i from 0 to 7:
   *  - square i is white's back rank (rank 1, a1-h1)
   *  - square i + 8 is a white pawn (rank 2, a2-h2)
   *  - square i + 48 is a black pawn (rank 7, a7-h7)
   *  - square i + 56 is black's back rank (rank 8, a8-h8)
   *
 * Both back ranks, from file a to file h, are rook, knight, bishop, queen,
 * king, bishop, knight, rook. The remaining squares are empty. Both sides
 * start with kingside and queenside castling rights, and no en passant
 * square is set.
 *
 * @return A new Board with all 32 pieces on their starting squares.
   */
  static Board startingPosition();

  /**
   * Returns the piece currently on a square.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the square to query, in the range 0-63 inclusive.
   * @return The Piece on that square, or Piece::Empty if the square is empty.
   */
  Piece pieceAt(int square) const;

  /**
   * Returns a bitboard of the squares a knight attacks from a given square.
   *
   * A knight jumps over pieces, so the result depends only on the square and
   * not on what is on the board. Jumps that would land off the board are
   * dropped, so a knight on a corner attacks only 2 squares and one in the
   * center attacks 8. For example, a knight on a1 (square 0) attacks b3 and c2
   * (squares 17 and 10).
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the knight's square, in the range 0-63 inclusive.
   * @return A bitboard with bit i set for each on-board square with index i
   *         that a knight on square attacks.
   */
  static uint64_t knightAttacks(int square);

  /**
   * Returns a bitboard of the squares a bishop on a given square attacks.
   *
   * A bishop slides along the four diagonals. Each ray includes every empty
   * square up to and including the first occupied square, then stops. Squares
   * past that blocker are left out. A blocker of either color ends the ray and
   * is itself included; piece color is not consulted.
   *
   * The result depends only on the square and the occupancy bitboard, so the
   * same routine covers the diagonal moves of a queen.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square   Index of the bishop's square, in the range 0-63 inclusive.
   * @param occupied Bitboard with bit i set for every square i that blocks a
   *                 ray. Bits past the first blocker in each direction have no
   *                 effect.
   * @return A bitboard with bit i set for each square i the bishop attacks,
   *         including the first occupied square on each diagonal.
   */
  static uint64_t bishopAttacks(int square, uint64_t occupied);

  /**
   * Returns a bitboard of the squares a rook on a given square attacks.
   *
   * A rook slides along the four orthogonal directions (up, down, left, and
   * right). Each ray includes every empty square up to and including the first
   * occupied square, then stops. Squares past that blocker are left out. A
   * blocker of either color ends the ray and is itself included; piece color
   * is not consulted.
   *
   * The result depends only on the square and the occupancy bitboard.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square   Index of the rook's square, in the range 0-63 inclusive.
   * @param occupied Bitboard with bit i set for every square i that blocks a
   *                 ray. Bits past the first blocker in each direction have no
   *                 effect.
   * @return A bitboard with bit i set for each square i the rook attacks,
   *         including the first occupied square in each direction.
   */
  static uint64_t rookAttacks(int square, uint64_t occupied);

  /**
   * Returns a bitboard of the squares a queen on a given square attacks.
   *
   * A queen moves like a rook and a bishop combined, so the result is the
   * union of rookAttacks() and bishopAttacks() for the same square and
   * occupancy. Each ray stops at the first occupied square, which is included.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square   Index of the queen's square, in the range 0-63 inclusive.
   * @param occupied Bitboard with bit i set for every square i that blocks a
   *                 ray. Bits past the first blocker in each direction have no
   *                 effect.
   * @return A bitboard with bit i set for each square i the queen attacks,
   *         including the first occupied square in each direction.
   */
  static uint64_t queenAttacks(int square, uint64_t occupied);

  /**
   * Returns a bitboard of the squares a king attacks from a given square.
   *
   * A king moves one square in any of the eight directions. Steps that would
   * land off the board are dropped, so a king on a corner attacks 3 squares
   * and one in the center attacks 8. For example, a king on a1 (square 0)
   * attacks a2, b1, and b2 (squares 8, 1, and 9).
   *
   * The result does not depend on the occupancy of the board. Checking whether
   * a king would move into check is left to the caller.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the king's square, in the range 0-63 inclusive.
   * @return A bitboard with bit i set for each on-board square with index i
   *         that a king on square attacks.
   */
  static uint64_t kingAttacks(int square);

  /**
   * Returns a bitboard of the squares a pawn of a given color attacks from a
   * given square.
   *
   * A pawn attacks one square diagonally forward, one file to either side. The
   * forward direction depends on color: white pawns move toward higher ranks
   * (up the board) and black pawns toward lower ranks (down the board). Pawn
   * attacks are captures only. Forward pushes are not included, and the result
   * does not depend on the occupancy of the board.
   *
   * A diagonal step that would land off the board is dropped. So a pawn on the
   * a-file or h-file attacks only one square, and a pawn on the last rank
   * attacks nothing. For example, a white pawn on e4 (square 28) attacks d5
   * and f5 (squares 35 and 37), and a black pawn on e5 (square 36) attacks d4
   * and f4 (squares 27 and 29).
   *
   * Preconditions (checked with assert in debug builds):
   *  - square is in the range 0-63 inclusive.
   *  - color is Color::White or Color::Black.
   *
   * @param square Index of the pawn's square, in the range 0-63 inclusive.
   * @param color  Color of the pawn. White attacks toward higher ranks and
   *               black attacks toward lower ranks. Must be Color::White or
   *               Color::Black.
   * @return A bitboard with bit i set for each on-board square with index i
   *         that a pawn of color on square attacks.
   */
  static uint64_t pawnAttacks(int square, Color color);

  /**
   * Returns a bitboard of every occupied square.
   *
   * The result is the union of the white and black color bitboards. Bit i is
   * set exactly when square i holds a piece of either color.
   *
   * @return A bitboard with bit i set for each occupied square i.
   */
  uint64_t getOccupiedBitboard() const;

  /**
   * Returns whether any piece of a given color attacks a square.
   *
   * Attacks are tested from the target square, then intersected with that
   * color's pieces. Knight and king moves are symmetric, so a piece attacks
   * the square when it stands on a square the target attacks. Pawn captures
   * are not symmetric: the squares a pawn of byColor would capture from are
   * the squares a pawn of the other color attacks, so the pawn map is built
   * for the opposite color. Sliding rays use the occupancy of both colors and
   * stop at the first piece. Queens are counted on both the bishop rays and
   * the rook rays.
   *
   * A piece of either color ends a sliding ray, so a blocker of the opposite
   * color stops an attack just as a same-color piece would. The square being
   * tested is never in its own attack maps, so a piece on that square does not
   * count as attacking it.
   *
   * Preconditions (checked with assert in debug builds):
   *  - square is in the range 0-63 inclusive.
   *  - byColor is Color::White or Color::Black.
   *
   * @param square  Index of the square to test, in the range 0-63 inclusive.
   * @param byColor Color of the pieces that might be attacking the square.
   *                Must be Color::White or Color::Black.
   * @return true if at least one piece of byColor attacks square.
   */
  bool isSquareAttacked(int square, Color byColor) const;

  /**
   * Returns whether the king of a given color is in check.
   *
   * The king is located with getKingSquare(), and then tested with
   * isSquareAttacked() using the opposite color as the attacker.
   *
   * Preconditions (checked with assert in debug builds):
   *  - side is Color::White or Color::Black.
   *  - side has exactly one king on the board.
   *
   * @param side Color of the king to test. Must be Color::White or
   *             Color::Black.
   * @return true if the king of side is attacked by the opposite color.
   */
  bool inCheck(Color side) const;

  // Neither side has enough material for a possible checkmate.
  bool insufficientMaterial() const;

  /**
   * Places a piece on a square and updates the bitboards to match.
   *
   * The target square must be empty. A square cannot be overwritten, because
   * the old piece's bits would stay set in the bitboards.
   *
   * Preconditions (checked with assert in debug builds):
   *  - piece is a valid Piece enumerator: WhitePawn through WhiteKing, or
   *    BlackPawn through BlackKing. Piece::Empty is not valid.
   *  - square is in the range 0-63 inclusive.
   *  - The target square is currently Piece::Empty.
   *
   * @param piece  The piece to place. Must not be Piece::Empty.
   * @param square Index of the target square, in the range 0-63 inclusive. Bit
   *               0 is the least significant bit of the uint64_t bitboards.
   */
  void putPiece(Piece piece, int square);

  /**
   * Returns a bitboard of the knights of a given color.
   *
   * Bit i is set exactly when square i holds a knight of side.
   *
   * @param side Color of the knights to find. Must be Color::White or
   *             Color::Black.
   * @return A bitboard with bit i set for each square i holding a knight of
   *         side.
   */
  uint64_t getKnightBitboard(Color side) const;

  /**
   * Returns a bitboard of the bishops of a given color.
   *
   * Bit i is set exactly when square i holds a bishop of side.
   *
   * @param side Color of the bishops to find. Must be Color::White or
   *             Color::Black.
   * @return A bitboard with bit i set for each square i holding a bishop of
   *         side.
   */
  uint64_t getBishopBitboard(Color side) const;

  /**
   * Returns a bitboard of the rooks of a given color.
   *
   * Bit i is set exactly when square i holds a rook of side.
   *
   * @param side Color of the rooks to find. Must be Color::White or
   *             Color::Black.
   * @return A bitboard with bit i set for each square i holding a rook of
   *         side.
   */
  uint64_t getRookBitboard(Color side) const;

  /**
   * Returns a bitboard of the queens of a given color.
   *
   * Bit i is set exactly when square i holds a queen of side.
   *
   * @param side Color of the queens to find. Must be Color::White or
   *             Color::Black.
   * @return A bitboard with bit i set for each square i holding a queen of
   *         side.
   */
  uint64_t getQueenBitboard(Color side) const;

  /**
   * Returns a bitboard of the king of a given color.
   *
   * Bit i is set exactly when square i holds a king of side. A normal game
   * has one king per side, so the result usually has a single bit set. The
   * result is 0 if side has no king on the board.
   *
   * @param side Color of the king to find. Must be Color::White or
   *             Color::Black.
   * @return A bitboard with bit i set for each square i holding a king of
   *         side.
   */
  uint64_t getKingBitboard(Color side) const;

  /**
   * Returns a bitboard of the pawns of a given color.
   *
   * Bit i is set exactly when square i holds a pawn of side.
   *
   * @param side Color of the pawns to find. Must be Color::White or
   *             Color::Black.
   * @return A bitboard with bit i set for each square i holding a pawn of
   *         side.
   */
  uint64_t getPawnBitboard(Color side) const;

  /**
   * Returns a bitboard of every white piece.
   *
   * Bit i is set exactly when square i holds a white piece of any type.
   *
   * @return A bitboard with bit i set for each square i holding a white piece.
   */
  uint64_t getWhiteBitboard() const;

  /**
   * Returns a bitboard of every black piece.
   *
   * Bit i is set exactly when square i holds a black piece of any type.
   *
   * @return A bitboard with bit i set for each square i holding a black piece.
   */
  uint64_t getBlackBitboard() const;

  /**
   * Returns the indices of every set bit in a bitboard.
   *
   * Each square i whose bit is set in bitboard contributes i to the result.
   * The indices are returned in ascending order, so the square with the
   * lowest index comes first. The result is empty when bitboard is 0.
   *
   * @param bitboard Bitboard to scan. Bit i corresponds to square i, where
   *                 square = rank * 8 + file.
   * @return A vector of square indices (0-63), one for each set bit in
   *         bitboard, in ascending order.
   */
  static std::vector<int> getOccupiedSquares(uint64_t bitboard);

  /**
   * Returns whether a square is on the pawn starting rank for a color.
   *
   * Pawns begin the game on rank 2 (RANK_2) for white and rank 7 (RANK_7) for
   * black. A pawn may push two squares only from its starting rank, so callers
   * use this to decide whether a double push is allowed. Only the rank of the
   * square is considered; the file does not matter.
   *
   * Preconditions (checked with assert in debug builds):
   *  - square is in the range 0-63 inclusive.
   *  - color is Color::White or Color::Black.
   *
   * @param square Index of the square to test, in the range 0-63 inclusive.
   * @param color  Color of the pawn. White starts on rank 2 and black on rank
   *               7. Must be Color::White or Color::Black.
   * @return true if square is on the starting rank for a pawn of color.
   */
  static bool pawnStartingRank(int square, Color color);

  /**
   * Returns whether a square is occupied according to an occupancy bitboard.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square   Index of the square to test, in the range 0-63 inclusive.
   * @param occupied Bitboard with bit i set for every occupied square i.
   * @return true if bit square of occupied is set, false otherwise.
   */
  static bool squareIsOccupied(int square, uint64_t occupied);

  /**
   * Returns whether a square is valid.
   *
   * A square is valid if it is in the range 0-63 inclusive. This is the range
   * check the other square routines assert on, so callers can test an index
   * before using it instead of repeating the comparison.
   *
   * @param square Index to test. May be any int, including values outside the
   *               range 0-63.
   * @return true if square is in the range 0-63 inclusive, false otherwise.
   */
  static bool validSquareIndex(int square);

  struct Undo {
    std::array<CastlingRights, 2> rights;
    std::optional<int> ep;
    Piece mover, captured;
    int captureSquare;
  };

  /**
   * Applies a move that has already been accepted as legal.
   *
   * The piece on move.from is lifted, then any capture is removed. An en
   * passant capture is a diagonal pawn step onto the en passant square; the
   * captured pawn sits one rank behind that empty square. A king move clears
   * both castling rights, and a two-square step from the king's home square
   * also slides the rook (kingside: h-file rook to the f-file, queenside:
   * a-file rook to the d-file). A rook that leaves its corner, or is captured
   * there, loses that wing. If move.promotion is not Piece::Empty, that piece
   * is placed instead of the mover. A two-square pawn push sets the skipped
   * square as the en passant target; every other move clears it.
   *
   * This does not check that the move is legal. Use movegen::tryMakeLegalMove
   * for player input.
   *
   * @param move The move to apply. from and to are square indices. promotion
   *             is Piece::Empty unless the move promotes a pawn.
   */
  Undo makeMove(const Move &move);
  void unmakeMove(Move move, const Undo &undo);
  uint64_t key(Color side) const;
  int staticScore(bool endgame) const { return scores[endgame]; }
  void setRights(Color side, CastlingRights rights) {
    castlingRights[colorIndex(side)] = rights;
  }
  static uint64_t between(int a, int b);

  /**
   * Returns whether an en passant target square is currently set.
   *
   * The target is the square a pawn skipped on its previous double push, and
   * it stays set only for the one reply that follows.
   *
   * @return true if a target square is set.
   */
  bool hasEnPassantSquare() const;

  /**
   * Returns the en passant target square.
   *
   * Precondition: hasEnPassantSquare() is true.
   *
   * @return Index of the en passant target square, in the range 0-63.
   */
  int getEnPassantSquare() const;

  /**
   * Records an en passant target square.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the skipped square, in the range 0-63 inclusive.
   */
  void setEnPassantSquare(int square);

  /**
   * Clears the en passant target square.
   *
   * After this, hasEnPassantSquare() is false.
   */
  void clearEnPassantSquare();

  /**
   * Returns whether a side may still castle kingside.
   *
   * A true result is the stored right only. The path still has to be clear
   * and safe before a castle can be played.
   *
   * Precondition (checked with assert in debug builds): side is Color::White
   * or Color::Black.
   *
   * @param side Color whose kingside right to read. Must be Color::White or
   *             Color::Black.
   * @return true if that side still has the kingside castling right.
   */
  bool hasKingsideCastlingRight(Color side) const;

  /**
   * Returns whether a side may still castle queenside.
   *
   * A true result is the stored right only. The path still has to be clear
   * and safe before a castle can be played.
   *
   * Precondition (checked with assert in debug builds): side is Color::White
   * or Color::Black.
   *
   * @param side Color whose queenside right to read. Must be Color::White or
   *             Color::Black.
   * @return true if that side still has the queenside castling right.
   */
  bool hasQueensideCastlingRight(Color side) const;

  /**
   * Removes a side's kingside castling right.
   *
   * Precondition (checked with assert in debug builds): side is Color::White
   * or Color::Black.
   *
   * @param side Color whose kingside right to clear. Must be Color::White or
   *             Color::Black.
   */
  void clearKingsideCastlingRight(Color side);

  /**
   * Removes a side's queenside castling right.
   *
   * Precondition (checked with assert in debug builds): side is Color::White
   * or Color::Black.
   *
   * @param side Color whose queenside right to clear. Must be Color::White or
   *             Color::Black.
   */
  void clearQueensideCastlingRight(Color side);

  /**
   * Checks that a color is Color::White or Color::Black.
   *
   * This is the check the other color routines assert on. In debug builds an
   * invalid color fails the assert. In release builds the check does nothing.
   *
   * @param side Color to test.
   */
  static void validColorIndex(Color side);

  /**
   * Drops a castling right when a rook leaves or is captured on its corner.
   *
   * Only a white or black rook on its back-rank a-file or h-file has an
   * effect: the a-file clears queenside and the h-file clears kingside. Any
   * other piece or square leaves the rights unchanged.
   *
   * @param piece  The piece that moved from square, or was captured there.
   * @param square Index of that square, in the range 0-63 inclusive.
   */
  void clearCastlingRightForRook(Piece piece, int square);

private:
  uint64_t placement = 0;
  int scores[2]{};
  void updatePiece(Piece p, int sq, int sign);
  // The piece on each square, indexed 0-63. Every square starts as
  // Piece::Empty. See piece.h for how Piece values are encoded.
  std::array<Piece, 64> squares{Piece::Empty};

  // One bitboard per piece type, regardless of color. Bit i of types[t] is set
  // if square i holds a piece of type t. Indexed by typeIndex():
  // 0 = pawn, 1 = knight, 2 = bishop, 3 = rook, 4 = queen, 5 = king.
  std::array<uint64_t, 6> types{};

  // One bitboard per color. Bit i of colors[c] is set if square i holds a piece
  // of color c. Indexed by colorIndex(): 0 = white, 1 = black.
  std::array<uint64_t, 2> colors{};

  // One set of castling rights per color. Indexed by colorIndex():
  // 0 = white, 1 = black.
  std::array<CastlingRights, 2> castlingRights{};

  // The square a pawn skipped on a double push, while the opponent can still
  // capture en passant. Empty after any other move.
  std::optional<int> enPassantSquare;

  /**
   * Removes whatever piece is on a square and updates the bitboards to match.
   *
   * If the square is already empty, nothing changes and Piece::Empty is
   * returned.
   *
   * Precondition (checked with assert in debug builds): square is in the range
   * 0-63 inclusive.
   *
   * @param square Index of the square to clear, in the range 0-63 inclusive.
   * @return The piece that was removed, or Piece::Empty if the square was
   *         already empty.
   */
  Piece removePiece(int square);

  /**
   * Returns the index of the king of a given color.
   *
   * Finds the single set bit in the intersection of that color's bitboard and
   * the king bitboard. The result is not defined if there is no king of that
   * color, so the caller must ensure one exists.
   *
   * Preconditions (checked with assert in debug builds):
   *  - side is Color::White or Color::Black.
   *  - side has exactly one king on the board.
   *
   * @param side Color of the king to find. Must be Color::White or
   *             Color::Black.
   * @return Index of that king's square, in the range 0-63 inclusive.
   */
  int getKingSquare(Color side) const;
};

#endif // BOARD_H
