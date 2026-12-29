#pragma once
#include "../namespaces/choice.h"
#include "../namespaces/movegen.h"
#include "../namespaces/v2.h"
#include <algorithm>
#include <array>
#include <bit>
#include <ctime>
#include <map>
#include <random>
#include <sstream>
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

enum class OpeningMode { Random, Selected };

struct OpeningOption {
  const wchar_t *name;
  const wchar_t *display;
  const char *line;
  bool gambit = false;
};

// Keep the standard openings aligned with v2::book. Gambits are only played
// when explicitly selected so Random mode keeps the default repertoire.
inline constexpr OpeningOption openingOptions[] = {
    {L"Ruy Lopez", L"1. e4 e5 2. Nf3 Nc6 3. Bb5 a6 4. Ba4 Nf6 5. O-O",
     "e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1", false},
    {L"Italian Game", L"1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. c3 Nf6 5. d4",
     "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4", false},
    {L"Sicilian Defense", L"1. e4 c5 2. Nf3 d6 3. d4 cxd4 4. Nxd4 Nf6 5. Nc3",
     "e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3", false},
    {L"French Defense", L"1. e4 e6 2. d4 d5 3. Nc3 Nf6 4. e5",
     "e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5", false},
    {L"Caro-Kann Defense", L"1. e4 c6 2. d4 d5 3. Nc3 dxe4 4. Nxe4",
     "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4", false},
    {L"Scandinavian Defense", L"1. e4 d5 2. exd5 Qxd5 3. Nc3 Qa5 4. d4",
     "e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4", false},
    {L"Queen's Gambit", L"1. d4 d5 2. c4 e6 3. Nc3 Nf6 4. Bg5",
     "d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5", false},
    {L"London System", L"1. d4 d5 2. Nf3 Nf6 3. Bf4 e6 4. e3",
     "d2d4 d7d5 g1f3 g8f6 c1f4 e7e6 e2e3", false},
    {L"King's Indian", L"1. d4 Nf6 2. c4 g6 3. Nc3 Bg7 4. e4 d6",
     "d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6", false},
    {L"English Opening", L"1. c4 e5 2. Nc3 Nf6 3. g3 d5 4. cxd5",
     "c2c4 e7e5 b1c3 g8f6 g2g3 d7d5 c4d5", false},
    {L"Reti Opening", L"1. Nf3 d5 2. d4 Nf6 3. c4 e6 4. Nc3",
     "g1f3 d7d5 d2d4 g8f6 c2c4 e7e6 b1c3", false},
    {L"Alien Gambit",
     L"1. e4 c6 2. d4 d5 3. Nc3 dxe4 4. Nxe4 Nf6 5. Ng5 h6 6. Nxf7 Kxf7 7. Nf3",
     "e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 e4g5 h7h6 g5f7 e8f7 g1f3", true},
    {L"King's Gambit", L"1. e4 e5 2. f4 exf4 3. Nf3 g5 4. Bc4",
     "e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4", true},
    {L"Evans Gambit",
     L"1. e4 e5 2. Nf3 Nc6 3. Bc4 Bc5 4. b4 Bxb4 5. c3 Ba5 6. d4",
     "e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4", true},
    {L"Stafford Gambit", L"1. e4 e5 2. Nf3 Nf6 3. Nxe5 Nc6 4. Nxc6 dxc6",
     "e2e4 e7e5 g1f3 g8f6 f3e5 b8c6 e5c6 d7c6", true},
    {L"Englund Gambit", L"1. d4 e5 2. dxe5 Nc6 3. Nf3 Qe7",
     "d2d4 e7e5 d4e5 b8c6 g1f3 d8e7", true},
    {L"Budapest Gambit", L"1. d4 Nf6 2. c4 e5 3. dxe5 Ng4",
     "d2d4 g8f6 c2c4 e7e5 d4e5 f6g4", true},
};

inline constexpr int openingOptionCount = int(std::size(openingOptions));

inline int openingGroupCount(bool gambit) {
  int count = 0;
  for (const auto &entry : openingOptions)
    if (entry.gambit == gambit)
      ++count;
  return count;
}

inline std::optional<Move> pickOpeningMove(const OpeningOption &opening,
                                           const v2::Position &p,
                                           const std::vector<Move> &history) {
  std::istringstream moves(opening.line);
  std::string token;
  v2::Position cursor;
  for (Move played : history) {
    if (!(moves >> token))
      return std::nullopt;
    auto expected = v2::parseMove(cursor, token);
    if (!expected || *expected != played)
      return std::nullopt;
    cursor.play(*expected);
  }
  if (!(moves >> token))
    return std::nullopt;
  return v2::parseMove(p, token);
}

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
                                  std::optional<std::chrono::seconds> budget,
                                  OpeningMode mode = OpeningMode::Random) {
  v2::Options options;
  options.time = budget;
  options.depth = level.depth(budget.has_value());
  options.lossLimit = level.mistakes.sample();
  // Easy starts calculating on its second turn instead of playing theory.
  // Selected mode disables the random book so deviations go straight to search.
  options.useBook = mode == OpeningMode::Random && level.maxDepth > 2;
  if (level.maxDepth >= 6)
    options.threads =
        std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 4);
  return options;
}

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
