#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "../classes/board.h"
#include "../structs/move.h"
#include <vector>

namespace movegen {
/**
 * Generates the pseudo-legal knight moves for a color.
 *
 * Each knight of side contributes the squares in its Board::knightAttacks()
 * map, with squares holding a friendly piece removed. Captures of enemy pieces
 * are included. Moves are pseudo-legal: they are not filtered for leaving the
 * side's own king in check.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
 * @param side  Color of the knights to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of pseudo-legal knight moves for side, in no particular
 *         order.
 */
std::vector<Move> generateKnightMoves(const Board &board, Color side);

/**
 * Generates the pseudo-legal bishop moves for a color.
 *
 * Each bishop of side contributes the squares in its Board::bishopAttacks()
 * map for the current occupancy, with squares holding a friendly piece removed.
 * Each diagonal ray stops at the first piece, so an enemy blocker is reachable
 * as a capture while squares past it are not. Moves are pseudo-legal: they are
 * not filtered for leaving the side's own king in check.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
 * @param side  Color of the bishops to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of pseudo-legal bishop moves for side, in no particular
 *         order.
 */
std::vector<Move> generateBishopMoves(const Board &board, Color side);

/**
 * Generates the pseudo-legal rook moves for a color.
 *
 * Each rook of side contributes the squares in its Board::rookAttacks() map for
 * the current occupancy, with squares holding a friendly piece removed. Each
 * orthogonal ray stops at the first piece, so an enemy blocker is reachable as
 * a capture while squares past it are not. Moves are pseudo-legal: they are not
 * filtered for leaving the side's own king in check.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
 * @param side  Color of the rooks to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of pseudo-legal rook moves for side, in no particular order.
 */
std::vector<Move> generateRookMoves(const Board &board, Color side);

/**
 * Generates the pseudo-legal queen moves for a color.
 *
 * Each queen of side contributes the squares in its Board::queenAttacks() map
 * for the current occupancy, with squares holding a friendly piece removed.
 * Each ray stops at the first piece, so an enemy blocker is reachable as a
 * capture while squares past it are not. Moves are pseudo-legal: they are not
 * filtered for leaving the side's own king in check.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
 * @param side  Color of the queens to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of pseudo-legal queen moves for side, in no particular
 *         order.
 */
std::vector<Move> generateQueenMoves(const Board &board, Color side);

/**
 * Generates the pseudo-legal king moves for a color.
 *
 * The king of side contributes the squares in its Board::kingAttacks() map,
 * with squares holding a friendly piece removed. Captures of enemy pieces are
 * included. Those one-square steps are pseudo-legal: they are not filtered for
 * moving into check.
 *
 * Castling is added when the king is on e1 or e8, that square is not attacked,
 * the side still has the right, and the rook is still on its corner. Kingside
 * needs f and g empty and safe; queenside needs b, c, and d empty, with d and
 * c safe. The b-file is not checked for attack.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces, occupancy, and castling rights from.
 * @param side  Color of the king to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of pseudo-legal king moves for side, in no particular order.
 */
std::vector<Move> generateKingMoves(const Board &board, Color side);

/**
 * Generates the pseudo-legal pawn moves for a color.
 *
 * Each pawn of side contributes, for its forward direction (up the board for
 * white, down for black):
 *  - diagonal captures onto squares holding an enemy piece, from
 *    Board::pawnAttacks().
 *  - a one-square push onto the square ahead, when that square is on the board
 *    and empty.
 *  - a two-square push, only when Board::pawnStartingRank() is true for the
 *    pawn and both the one-square and two-square squares ahead are empty.
 *
 * Moves are pseudo-legal: they are not filtered for leaving the side's own king
 * in check. A capture onto the en passant square is included when one is set
 * on the rank just ahead (rank 6 for white, rank 3 for black). A move onto the
 * last rank is expanded into queen, rook, bishop, and knight promotions.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces, occupancy, and the en passant square
 *              from.
 * @param side  Color of the pawns to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of pseudo-legal pawn moves for side, in no particular order.
 */
std::vector<Move> generatePawnMoves(const Board &board, Color side);

/**
 * Generates all pseudo-legal moves for a color.
 *
 * The result is the combination of the per-piece generators above for side:
 * knight, bishop, rook, queen, king, and pawn moves. Moves are pseudo-legal:
 * they are not filtered for leaving the side's own king in check.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
 * @param side  Color of the pieces to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of every pseudo-legal move for side, in no particular order.
 */
std::vector<Move> generatePseudoLegalMoves(const Board &board, Color side);

/**
 * Appends one pawn step, expanding a last-rank landing into four promotions.
 *
 * A white pawn arriving on rank 8, or a black pawn arriving on rank 1, adds
 * queen, rook, bishop, and knight promotions, in that order. Any other
 * destination adds a single move with promotion left as Piece::Empty. The
 * move is not checked for legality.
 *
 * Preconditions (checked by the caller): from and to are in the range 0-63,
 * and side is Color::White or Color::Black.
 *
 * @param moves The list to append to.
 * @param from  Index of the pawn's square, in the range 0-63 inclusive.
 * @param to    Index of the destination square, in the range 0-63 inclusive.
 * @param side  Color of the pawn. Must be Color::White or Color::Black.
 */
void appendPawnMove(std::vector<Move> &moves, int from, int to, Color side);

/**
 * Generates the legal moves for a color.
 *
 * Starts from generatePseudoLegalMoves(), then keeps a move only when playing
 * it does not leave side's own king in check. Castling, en passant, and
 * promotions are included when the pseudo-legal generators produced them.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black, and side has exactly one king on the board.
 *
 * @param board The board to read pieces and occupancy from. It is not changed.
 * @param side  Color of the pieces to move. Must be Color::White or
 *              Color::Black.
 * @return A vector of legal moves for side, in no particular order.
 */
std::vector<Move> generateLegalMoves(const Board &board, Color side);

/**
 * Plays a move when it is legal for the side to move.
 *
 * The request is compared against generateLegalMoves(), including the
 * promotion piece, so a wrong promotion is rejected. A rejected request leaves
 * the board unchanged.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black, and side has exactly one king on the board.
 *
 * @param board     The board to update when the move is accepted.
 * @param side      Color that is moving. Must be Color::White or Color::Black.
 * @param requested The move to try. from and to are square indices, and
 *                  promotion is Piece::Empty unless the move promotes.
 * @return true if the move was legal and has been applied.
 */
[[nodiscard]] bool tryMakeLegalMove(Board &board, Color side,
                                    const Move &requested);

/**
 * Counts legal move sequences of exactly depth plies.
 *
 * Depth zero counts the current position as one leaf. A branch that reaches
 * checkmate or stalemate before the requested depth contributes zero.
 *
 * @param board The starting position. Both kings must be present.
 * @param side  Color to move first. Must be Color::White or Color::Black.
 * @param depth Number of plies to play. Must be nonnegative.
 * @return The number of leaves at the requested depth.
 */
long long perft(const Board &board, Color side, int depth);
} // namespace movegen

#endif // MOVEGEN_H
