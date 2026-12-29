#pragma once
#include "../namespaces/choice.h"
#include "../namespaces/movegen.h"
#include "../namespaces/search.h"
#include "../namespaces/v2.h"
#include <algorithm>
#include <array>
#include <bit>
#include <ctime>
#include <map>
#include <random>
#include <string>
#include <thread>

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
  choice::Policy mistakes;
  int depth(bool timed) const {
    return timed ? maxDepth : std::min(10, maxDepth);
  }
};

inline constexpr Difficulty levels[] = {
    {L"Easy", 2, {35, 250}}, {L"Medium", 4, {20, 150}}, {L"Hard", 6, {10, 75}},
    {L"Rayyan", 8, {3, 30}}, {L"Abid", 10, {0, 0}},     {L"Zafir", 64, {0, 0}}};

// Keep separate shuffled bags for White and for each common White opener.
// The window owns this state across games. The search and UCI do not share it.
class OpeningRotation {
  struct Bag {
    std::array<int, 5> order{0, 1, 2, 3, 4};
    size_t next = 5;
    int last = -1;
  };
  std::array<Bag, 6> bags{};
  std::mt19937 random{std::random_device{}()};

public:
  std::optional<Move> pick(const v2::Position &p,
                           const std::vector<Move> &history) {
    if (history.size() > 1)
      return std::nullopt;
    static constexpr const char *moves[][5] = {
        {"e2e4", "d2d4", "c2c4", "g1f3", "g2g3"},
        {"e7e5", "c7c5", "e7e6", "c7c6", "d7d5"}, // e4
        {"d7d5", "g8f6", "e7e6", "f7f5", "g7g6"}, // d4
        {"e7e5", "g8f6", "c7c5", "e7e6", "g7g6"}, // c4
        {"d7d5", "g8f6", "c7c5", "g7g6", "e7e6"}, // Nf3
        {"d7d5", "e7e5", "g8f6", "c7c5", "g7g6"}, // g3
    };
    size_t row = 0;
    if (!history.empty()) {
      auto first = v2::coord(history.front());
      auto match = std::find(std::begin(moves[0]), std::end(moves[0]), first);
      if (match == std::end(moves[0]))
        return std::nullopt;
      row = 1 + (match - std::begin(moves[0]));
    }
    auto &bag = bags[row];
    if (bag.next == bag.order.size()) {
      do {
        std::shuffle(bag.order.begin(), bag.order.end(), random);
      } while (bag.order.front() == bag.last);
      bag.next = 0;
    }
    bag.last = bag.order[bag.next++];
    return v2::parseMove(p, moves[row][bag.last]);
  }
};

inline v2::Options desktopOptions(Difficulty level,
                                  std::optional<std::chrono::seconds> budget) {
  v2::Options options;
  options.time = budget;
  options.depth = level.depth(budget.has_value());
  options.lossLimit = level.mistakes.sample();
  // Easy starts calculating on its second turn instead of playing theory.
  options.useBook = level.maxDepth > 2;
  if (level.maxDepth >= 6)
    options.threads =
        std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 4);
  return options;
}

struct Engine {
  const wchar_t *name;
  std::optional<Move> (*play)(const v2::Position &, v2::Engine *, Difficulty,
                              std::optional<std::chrono::seconds>,
                              const std::atomic_bool *);
};

inline constexpr Engine engines[] = {
    {L"StockSadit v1",
     [](const v2::Position &p, v2::Engine *, Difficulty level,
        std::optional<std::chrono::seconds> budget,
        const std::atomic_bool *cancel) {
       return search::timedMove(p.board, p.side,
                                level.depth(budget.has_value()), budget, cancel,
                                level.mistakes.sample());
     }},
    {L"StockSadit v2",
     [](const v2::Position &p, v2::Engine *engine, Difficulty level,
        std::optional<std::chrono::seconds> budget,
        const std::atomic_bool *cancel) {
       return engine->think(p, desktopOptions(level, budget), cancel).move;
     }}};

struct Position {
  Board board = Board::startingPosition();
  Color turn = Color::White;
  // Indexed by the player who took the piece.
  std::array<std::vector<Piece>, 2> captures;
  std::wstring result;
};

class Game : public Position {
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

  std::map<std::string, int> repetitions;
  int quiet = 0;

public:
  std::vector<Move> legal = movegen::generateLegalMoves(board, turn);
  std::vector<Move> history;
  std::vector<Position> before;

  Game() { repetitions[positionKey()] = 1; }

  v2::Position snapshot() const {
    v2::Position p{board, turn, quiet, 1 + int(history.size() / 2), {}};
    for (size_t i = before.size() - quiet; i < before.size(); ++i)
      p.prior.push_back(v2::repetitionKey(before[i].board, before[i].turn));
    return p;
  }

  bool play(Move m) {
    if (!result.empty() ||
        std::find(legal.begin(), legal.end(), m) == legal.end())
      return false;
    before.push_back(*this);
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
    legal = movegen::generateLegalMoves(board, turn);
    if (legal.empty()) {
      if (!board.inCheck(turn))
        result = L"Stalemate";
      else
        result = turn == Color::White ? L"Black wins by mate"
                                      : L"White wins by mate";
    } else if (board.insufficientMaterial())
      result = L"Draw by material";
    else if (quiet >= 100)
      result = L"Draw by 50-move rule";
    else if (++repetitions[positionKey()] >= 3)
      result = L"Draw by repetition";
    return true;
  }
};
