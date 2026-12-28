#pragma once
#include "../namespaces/movegen.h"
#include "../namespaces/search.h"
#include <algorithm>
#include <array>
#include <bit>
#include <ctime>
#include <map>
#include <string>

enum class SideChoice { White, Black, Random };

inline Color chooseColor(SideChoice choice, std::time_t seconds) {
  if (choice == SideChoice::Random)
    return seconds % 2 == 0 ? Color::White : Color::Black;
  return choice == SideChoice::White ? Color::White : Color::Black;
}

inline int squareAt(int column, int row, Color bottom) {
  return bottom == Color::White ? (7 - row) * 8 + column : row * 8 + 7 - column;
}

struct Difficulty {
  const wchar_t *name;
  int maxDepth;
};

inline constexpr Difficulty levels[] = {
    {L"Easy", 3}, {L"Medium", 5}, {L"Hard", 10}};

struct Engine {
  const wchar_t *name;
  std::optional<Move> (*play)(const Board &, Color, Difficulty,
                              std::optional<std::chrono::seconds>,
                              const std::atomic_bool *);
};

inline constexpr Engine engines[] = {
    {L"StockSadit v1", [](const Board &board, Color side, Difficulty level,
                          std::optional<std::chrono::seconds> budget,
                          const std::atomic_bool *cancel) {
       return search::timedMove(board, side, level.maxDepth, budget, cancel);
     }}};

class Game {
  // Include an en passant target only when it changes the legal moves.
  std::string positionKey() const {
    std::string key;
    for (int i = 0; i < 64; i++)
      key += char(board.pieceAt(i));
    key += char(turn);
    for (auto c : {Color::White, Color::Black}) {
      key += char(board.hasKingsideCastlingRight(c));
      key += char(board.hasQueensideCastlingRight(c));
    }
    if (board.hasEnPassantSquare()) {
      for (auto m : legal)
        if (m.to == board.getEnPassantSquare() &&
            typeIndex(board.pieceAt(m.from)) == 0) {
          key += char(m.to);
          break;
        }
    }
    return key;
  }

  bool insufficientMaterial() const {
    uint64_t bishops = 0, knights = 0;
    for (auto c : {Color::White, Color::Black}) {
      if (board.getPawnBitboard(c) || board.getRookBitboard(c) ||
          board.getQueenBitboard(c))
        return false;
      bishops |= board.getBishopBitboard(c);
      knights |= board.getKnightBitboard(c);
    }
    constexpr uint64_t dark = 0xaa55aa55aa55aa55ULL;
    if (knights)
      return std::popcount(knights | bishops) == 1;
    return !(bishops & dark) || !(bishops & ~dark);
  }

  std::map<std::string, int> repetitions;
  int quiet = 0;

public:
  Board board = Board::startingPosition();
  Color turn = Color::White;
  std::vector<Move> legal = movegen::generateLegalMoves(board, turn);
  std::vector<Move> history;
  bool brilliant = false;
  // Indexed by the player who took the piece.
  std::array<std::vector<Piece>, 2> captures;
  std::wstring result;

  Game() { repetitions[positionKey()] = 1; }

  bool play(Move m) {
    if (!result.empty() ||
        std::find(legal.begin(), legal.end(), m) == legal.end())
      return false;
    const bool pawn = typeIndex(board.pieceAt(m.from)) == 0;
    Piece taken = board.pieceAt(m.to);
    // A legal diagonal pawn move to an empty square is en passant.
    if (pawn && taken == Piece::Empty && m.from % 8 != m.to % 8)
      taken = board.pieceAt(m.from / 8 * 8 + m.to % 8);
    if (taken != Piece::Empty)
      captures[colorIndex(turn)].push_back(taken);
    quiet = pawn || taken != Piece::Empty ? 0 : quiet + 1;
    board.makeMove(m);
    history.push_back(m);
    turn = turn == Color::White ? Color::Black : Color::White;
    // Check after captures, en passant and promotions have changed the board.
    brilliant = board.isSquareAttacked(m.to, turn);
    legal = movegen::generateLegalMoves(board, turn);
    if (legal.empty()) {
      if (!board.inCheck(turn))
        result = L"Stalemate";
      else
        result = turn == Color::White ? L"Black wins by mate"
                                      : L"White wins by mate";
    } else if (insufficientMaterial())
      result = L"Draw by material";
    else if (quiet >= 100)
      result = L"Draw by 50-move rule";
    else if (++repetitions[positionKey()] >= 3)
      result = L"Draw by repetition";
    return true;
  }
};
