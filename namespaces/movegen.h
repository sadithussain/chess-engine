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
 * included. Moves are pseudo-legal: they are not filtered for moving into or
 * through check, and castling is not generated.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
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
 * in check. En passant and promotion handling are not included.
 *
 * Precondition (checked with assert in debug builds): side is Color::White or
 * Color::Black.
 *
 * @param board The board to read pieces and occupancy from.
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

void appendPawnMove(std::vector<Move> &moves, int from, int to, Color side);

std::vector<Move> generateLegalMoves(const Board &board, Color side);
} // namespace movegen

#endif // MOVEGEN_H