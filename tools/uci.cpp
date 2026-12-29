#include "../namespaces/search.h"
#include "../namespaces/v2.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <syncstream>
#include <thread>
using namespace std;
using namespace chrono;
using namespace v2;

static optional<Position> setup(istringstream &in) {
  string kind, token;
  if (!(in >> kind))
    return nullopt;
  Position p;
  if (kind == "fen") {
    string f;
    for (int i = 0; i < 6; i++) {
      if (!(in >> token))
        return nullopt;
      f += token + " ";
    }
    auto parsed = parseFen(f);
    if (!parsed)
      return nullopt;
    p = *parsed;
  } else if (kind != "startpos")
    return nullopt;
  if (in >> token) {
    if (token != "moves")
      return nullopt;
    while (in >> token) {
      auto m = parseMove(p, token);
      if (!m)
        return nullopt;
      p.play(*m);
    }
  }
  return p;
}
static Options limits(istringstream &in, Color c, Options opt) {
  string token;
  int clock = -1, inc = 0, mtg = 30, n;
  opt.depth = 64;
  opt.time.reset();
  while (in >> token) {
    if (token == "infinite" || token == "ponder")
      continue;
    if (!(in >> n))
      break;
    n = clamp(n, 0, 100000000);
    if (token == "depth")
      opt.depth = clamp(n, 1, 64);
    if (token == "movetime")
      opt.time = milliseconds(n);
    if (token == (int(c) ? "btime" : "wtime"))
      clock = n;
    if (token == (int(c) ? "binc" : "winc"))
      inc = n;
    if (token == "movestogo")
      mtg = max(1, n);
  }
  if (!opt.time && clock >= 0)
    opt.time = milliseconds(max(0, min(clock - 20, clock / mtg + inc * 3 / 4)));
  return opt;
}
int main(int argc, char **argv) {
  bool legacy = argc == 2 && string(argv[1]) == "--v1";
  Engine engine;
  int mb = 64;
  Position p;
  Options options;
  options.keepOnStop = true;
  atomic_bool cancel{false}, hit{false}, warmStop{false};
  thread job;
  auto stop = [&] {
    cancel = true;
    warmStop = true;
    if (job.joinable())
      job.join();
  };
  string line;
  while (getline(cin, line)) {
    istringstream in(line);
    string cmd;
    in >> cmd;
    if (cmd == "uci") {
      cout << "id name StockSadit " << (legacy ? "1.4.0" : "2.0.0")
           << "\nid author StockSadit\n";
      if (!legacy)
        cout << "option name Hash type spin default 64 min 1 max 256\n"
                "option name Threads type spin default 1 min 1 max 8\n"
                "option name OwnBook type check default false\n"
                "option name Clear Hash type button\n";
      cout << "uciok" << endl;
    } else if (cmd == "isready")
      osyncstream(cout) << "readyok" << endl;
    else if (cmd == "quit")
      break;
    else if (cmd == "stop")
      stop();
    else if (cmd == "ponderhit") {
      hit = true;
      warmStop = true;
    } else if (cmd == "ucinewgame") {
      stop();
      engine.reset(mb);
      p = Position{};
    } else if (cmd == "position") {
      stop();
      auto pos = setup(in);
      if (pos)
        p = *pos;
      else
        cout << "info string invalid position" << endl;
    } else if (cmd == "setoption") {
      stop();
      string name, key, word, v;
      int n;
      in >> word >> name >> key;
      if (name == "Clear" && key == "Hash")
        engine.reset(mb);
      if (name == "Hash" && in >> n) {
        mb = clamp(n, 1, 256);
        engine.reset(mb);
      }
      if (name == "Threads" && in >> n)
        options.threads = clamp(n, 1, 8);
      if (name == "OwnBook" && in >> v)
        options.useBook = v == "true";
    } else if (cmd == "go") {
      stop();
      cancel = false;
      hit = false;
      warmStop = false;
      bool ponder = !legacy && line.find(" ponder") != string::npos;
      bool infinite = line.find(" infinite") != string::npos;
      auto opt = limits(in, p.side, options);
      job = thread([&, opt, ponder, infinite] {
        auto t = steady_clock::now();
        Result r;
        if (legacy)
          r.move = search::timedMove(p.board, p.side, min(10, opt.depth),
                                     opt.time, &cancel);
        else if (ponder) {
          Options warm = opt;
          warm.time.reset();
          warm.useBook = false;
          r = engine.think(p, warm, &warmStop);
          while (!hit && !cancel)
            this_thread::sleep_for(milliseconds(1));
          if (hit && !cancel) {
            t = steady_clock::now();
            auto timed = engine.think(p, opt, &cancel);
            if (timed.depth >= r.depth || !r.move)
              r = timed;
          }
        } else
          r = engine.think(p, opt, &cancel);
        while (infinite && !cancel && !hit)
          this_thread::sleep_for(milliseconds(1));
        auto ms = max<int64_t>(
            1, duration_cast<milliseconds>(steady_clock::now() - t).count());
        if (cancel && !r.move) {
          auto moves = generate(p.board, p.side);
          if (moves.n)
            r.move = moves.m[0];
        }
        osyncstream out(cout);
        if (r.depth) {
          out << "info depth " << r.depth << " score ";
          if (abs(r.score) > 99000)
            out << "mate "
                << (r.score > 0 ? 1 : -1) * ((100001 - abs(r.score)) / 2);
          else
            out << "cp " << r.score;
          out << " nodes " << r.nodes << " time " << ms << " nps "
              << r.nodes * 1000 / ms << " pv " << coord(*r.move) << "\n";
          out << "info string table hits " << r.hits << "\n";
        }
        out << "bestmove " << (r.move ? coord(*r.move) : "0000") << endl;
      });
    } else if (cmd == "d")
      cout << "info string " << fen(p) << endl;
  }
  stop();
}
