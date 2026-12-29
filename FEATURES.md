# StockSadit feature checklist

Checked items are implemented locally. Open boxes are future work or require validation. The desktop app uses v2. The command-line tools retain v1 for comparison. Nothing here implies a published release or a measured rating.

## Desktop UI

- [x] Windows desktop app with embedded artwork and a macOS Cocoa frontend
- [x] Easy / Medium / Hard / Rayyan / Abid / Zafir, 1–5 seconds or Unlimited
- [x] Play White, Black or Random with the board facing the player
- [x] Little Chess, Classic and Basic piece styles, preview and saved preference
- [x] Click or drag to move, legal destinations and capture markers, cancel invalid drops
- [x] Castling, en passant and promotion picker including underpromotion
- [x] Right-click highlights, straight arrows and bent knight arrows
- [x] Confirmed takeback of the last human move and bot reply, including pending replies
- [x] Nonblocking check sound for either side, including checkmate
- [x] Captured pieces and point totals for each side, turn, thinking, check and game-end status
- [x] Move list, click-to-review, first/back/next/live controls and keyboard navigation
- [x] Position review holds pending replies until live play resumes
- [x] Evaluation bar follows the selected position, with draw and mate handling
- [x] Background thinking, interruptible new game and selective board repainting
- [ ] Desktop controls for hash size, thread count and opening book
- [ ] Import/export games, paste a position, analysis mode and principal variation display in the GUI
- [ ] Verify both native interfaces manually on their target operating systems

## Engine logic

### Board, legality and speed

- [x] Piece array plus type/color bitboards, side to move, castling and en passant
- [x] All legal moves including four promotions, castling through-check restrictions and pinned en passant
- [x] Make/unmake with capture, promotion, castling, rights and en passant restoration
- [x] Incremental Zobrist piece hash with side, rights and en passant in the position key
- [x] Incremental material and middlegame/endgame piece-square scores
- [x] Precomputed knight, king and pawn attacks, slider rays and between-square masks
- [x] Direct legal move generation with pins, single/double-check evasions and king safety
- [x] Tactical generator for captures and promotions, fixed move buffers and lazy move selection
- [x] V1 copy-and-filter move generator retained as a reference for differential tests
- [ ] Staged generation that delays quiet moves until captures have failed
- [ ] Benchmark magic bitboards or hardware-assisted slider lookup against the ray implementation
- [ ] Profile allocations, cache misses and board layout, then test profile-guided builds

### Search and move ordering

- [x] Iterative deepening, negamax, alpha-beta, previous best move first and mate distance pruning
- [x] Principal variation search with narrow probes and full-window verification
- [x] Aspiration windows with widening retries and internal iterative deepening for missing PV moves
- [x] Null-move pruning with check, material, depth and synthetic-branch safeguards
- [x] Late move reductions with full-depth verification of promising moves
- [x] Shallow futility, reverse futility, late move pruning, razoring and quiescence delta pruning
- [x] Quiescence follows exchanges, promotions and all legal check evasions to a safety limit
- [x] Bounded check extensions, two killer moves per ply and per-worker quiet move history
- [x] V1 victim/attacker ordering and v2 static exchange evaluation with sliding x-rays
- [ ] Pin-aware static exchange evaluation, capture history and continuation history
- [ ] Singular extensions with a verification search excluding the candidate
- [ ] Tune each reduction and pruning margin independently against tactical and match baselines
- [ ] Expand tactical search for quiet threats, intermediate moves and defensive resources

### Position evaluation

- [x] Phase-dependent values and placement for all six piece types, blended middlegame/endgame scores
- [x] Central pawn development, minor piece development, mobility and low-mobility penalties
- [x] Mobility discounts squares attacked by enemy pawns
- [x] Basic coordination, attacked undefended pieces, multi-target threats, king pins and discovered lines
- [x] Isolated, doubled and backward pawns, islands, support, chains and wing majorities
- [x] Advanced, connected, protected and blockaded passers, king distance and basic promotion races
- [x] Per-worker pawn structure cache
- [x] Protected knight outposts resistant to pawn attacks, rim penalties and closed-position adjustment
- [x] Bishop pair, long diagonals, same-color pawn obstruction, open positions and opposite-color scaling
- [x] Rooks on open/semi-open files and seventh rank, connected/doubled rooks and rooks behind passers
- [x] Queen mobility, early exposed queen penalties, minor piece coordination and king-zone pressure
- [x] King shelter, pawn storms, exposed files, castling rights, back-rank warning and centralization
- [x] King-zone pressure by attacker type/count and potential checks outside enemy pawn control
- [ ] Fully legal safe mobility and safe checks, escape-square count and trapped-piece detection
- [ ] Candidate passers, breakthrough patterns, better pawn races and rook infiltration
- [ ] Detect overloaded defenders, tactical forks with escape analysis and long-term sacrifice compensation
- [ ] Deeper positional threats, coordinated attacks and defensive counterplay

### Endgames and draws

- [x] Checkmate, stalemate, insufficient material, automatic threefold and 50-move draws
- [x] Search uses actual game history, checks repetitions inside lines and gives mate precedence
- [x] Repetition keys ignore unavailable en passant, including illegal pinned captures
- [x] King and pawn versus king win/draw solver for both colors, including opposition and key-square effects
- [x] Rule-of-the-square estimate, wrong-colored rook-pawn bishop draw with king in corner
- [x] Bare-king conversion incentives, draw scaling and safeguards against null moves in pawn endings
- [ ] Exact conversion distances, stronger rook endings, more fortress and zugzwang recognition
- [ ] Explicit perpetual-check threat detection beyond repetition counting
- [ ] Optional Syzygy WDL and DTZ probes with rule-aware root move selection

### Caching and parallel search

- [x] Per-game v2 table reused across turns, cleared on new game. V1 has 65,536 entries per move
- [x] 64 MiB desktop default, UCI Hash 1–256 MiB, four-entry buckets and depth/age replacement
- [x] Root-relative mate score normalization and history/halfmove checks for cached bounds
- [x] Lazy SMP helpers with different root orders, shared locked buckets and independent histories
- [x] Coordinated cancellation and joining. Hard, Rayyan, Abid and Zafir select 1–4 workers based on hardware
- [x] UCI Threads 1–8 and optional UCI pondering with ponderhit
- [ ] Desktop pondering with battery controls, thread scaling tests and memory contention profiling

### Opening play and timing

- [x] Small hand-written weighted book indexed by position, validated against legal moves
- [x] Italian, Ruy Lopez, Sicilian, French, Caro-Kann, Scandinavian, Queen's Gambit, London, King's Indian, English and a knight-first line
- [x] Instant book replies and fallback to search. UCI book optional, v2 desktop continuations on Medium and above
- [x] Immediate forced replies, mate-in-one exits and stopping on a found mate
- [x] Hard deadline, soft target, score volatility, best-move stability and challenger margin
- [x] Next iteration cost estimate, faster stable captures, last completed result and legal timeout fallback
- [x] The desktop engine uses 2, 4, 6, 8, 10 and 64 plies respectively. Zafir uses 10 with Unlimited
- [x] Bounded weaker-move selection on Easy through Rayyan, with no artificial errors on Abid or Zafir
- [x] Shuffled five-move sets for White and for Black after e4, d4, c4, Nf3 or g3, retained across games in one window
- [x] Selectable Random vs. Choose opening mode with named openings and gambits (including the Alien Gambit), falling back to search on line end or deviation
- [ ] Polyglot import, larger licensed repertoire and configurable book depth
- [ ] Endgame-specific time allocation and tablebase replies

## Testing and development

- [x] Local Windows game build, optional UCI and match executables, FEN parsing and export
- [x] UCI position/moves, depth, movetime, clock and increment handling, stop, new game and hash reset
- [x] UCI depth, search score, nodes, time, nodes/second and table-hit count
- [x] V1 versus v2 match runner, v2 self-play, color-reversed openings and legal move validation
- [x] SAN-based PGN output and replay of plain mainlines. Comments and variations are unsupported
- [x] Paired sample score and approximate Elo interval when the sample supports it
- [x] Perft positions, randomized move comparison, make/unmake and FEN round trips
- [x] Tactical, endgame, timing, draw, cache and desktop state tests
- [ ] Full UCI feature coverage, multi-PV, search traces and automated benchmark history
- [ ] Larger tactical, strategic and endgame suites and long, diverse paired matches
- [ ] SPRT, reproducible evaluation tuning, Texel tuning and SPSA search tuning
- [ ] Establish a rating with confidence bounds. A 300–500 Elo gain is an aspiration only

## Experimental neural evaluation

- [ ] Design an original NNUE architecture and feature encoding
- [ ] Generate, label, filter, deduplicate and split training positions from self-play
- [ ] Train and validate a network, then quantize and serialize its weights
- [ ] Implement incremental accumulators, SIMD inference and a classical fallback
- [ ] Benchmark accuracy, speed and match strength against the classical engine

## Local verification

Run the commands in [README.md](README.md). A check means the implementation exists. Search heuristics can still miss tactics. Use held-out tests and paired games before claiming a strength gain. The release process is manual.
