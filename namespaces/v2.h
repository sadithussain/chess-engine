#pragma once
#include "../classes/board.h"
#include <atomic>
#include <bit>
#include <chrono>
#include <memory>
#include <string>

namespace v2 {
inline Color flip(Color c) { return Color(1 - int(c)); }
inline uint64_t bit(int s) { return 1ULL << s; }
inline int pop(uint64_t &mask) {
  int s = std::countr_zero(mask);
  mask &= mask - 1;
  return s;
}
inline uint64_t pieces(const Board &b, Color c) {
  return c == Color::White ? b.getWhiteBitboard() : b.getBlackBitboard();
}
struct List {
  Move m[256];
  int n = 0;
  const Move *begin() const { return m; }
  const Move *end() const { return m + n; }
};
List generate(const Board &, Color, bool tactical = false);
uint64_t attackers(const Board &, int, Color, uint64_t);
uint64_t repetitionKey(const Board &, Color);
std::optional<int> ending(const Board &, Color);
int evaluate(const Board &, Color);
int exchange(const Board &, Move);

struct Position {
  Board board = Board::startingPosition();
  Color side = Color::White;
  int half = 0, full = 1;
  std::vector<uint64_t> prior;
  void play(Move);
};
std::optional<Position> parseFen(const std::string &);
std::string fen(const Position &);
std::string coord(Move);
std::optional<Move> parseMove(const Position &, const std::string &);
std::optional<Move> book(const Position &);
struct Options {
  int depth = 64, threads = 1;
  std::optional<std::chrono::milliseconds> time;
  bool useBook = false;
  bool keepOnStop = false;
  int lossLimit = 0; // Centipawns. Zero keeps normal best-move search.
};
struct Result {
  std::optional<Move> move;
  int depth = 0, score = 0;
  uint64_t nodes = 0, hits = 0;
  bool fromBook = false;
};
class Table;
class Engine {
  std::shared_ptr<Table> table;

public:
  explicit Engine(int mb = 64);
  void reset(int mb = 64);
  Result think(const Position &, Options,
               const std::atomic_bool *cancel = nullptr);
};
} // namespace v2
