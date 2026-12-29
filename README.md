# StockSadit

Play chess against StockSadit v2 on Windows or macOS. Both desktop apps use the same C++ move generator, evaluation, search and game controls.

[Download the latest release](https://github.com/sadithussain/chess-engine/releases/latest). On Windows, run **StockSadit.exe**. For macOS, build from source using the steps below.

See [FEATURES.md](FEATURES.md) for the implementation checklist and roadmap.

## Build and play on macOS

Use a Mac running macOS 13 or later with recent Xcode Command Line Tools that support C++23. To install the tools, run `xcode-select --install` in Terminal. From the extracted repository or clone, run

```sh
make game
open build/StockSadit.app
```

The app includes Apple silicon and Intel binaries. Run `make mac-zip` to verify both architectures and package the bundle as `build/StockSadit-macOS.zip`. Keep the app inside this ZIP when sharing it so the executable permissions survive the transfer.

The Mac build is ad hoc signed and has no Apple notarization. [macOS may block downloaded copies](https://support.apple.com/en-us/102445). You can build from source locally using the commands above.

## Build and play on Windows

Download the repository ZIP from GitHub and extract it, or clone the repository. Open PowerShell in the folder containing this README and the Makefile.

### 1. Check your compiler

```powershell
g++ --version
```

If you already have a recent MinGW-w64 GCC with C++23 support, skip to step 2. Otherwise, install [MSYS2](https://www.msys2.org/), open **MSYS2 UCRT64** and run this command there.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

Back in PowerShell, add the compiler to the current session. Adjust the path if you installed MSYS2 elsewhere.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
g++ --version
```

### 2. Build the game

Close any running copy of StockSadit. From the repository root in PowerShell, run the local build script. It embeds the chess pieces into the executable. No Make installation or GitHub Actions run is required.

```powershell
.\build-windows.cmd
```

### 3. Launch

```powershell
.\build\StockSadit.exe
```

You can also double-click **StockSadit.exe** in the **build** folder. Close the game before rebuilding after source changes.

## How to play

1. Pick a difficulty and a time limit per engine move. Choose **White**, **Black** or **Random** and click **Start game**. Random picks White on even Unix seconds and Black on odd seconds.
2. Your pieces appear at the bottom. White moves first, so the engine opens when you play Black.
3. Drag a piece with the left mouse button and release on a legal destination, or click the piece and then its destination. Dropping on an illegal square or outside the board cancels the move. To castle, move the king two squares. For promotion, click the piece you want.
4. To retry your last move, select **Takeback** in live play. **Yes, undo** removes your last move and any bot reply, or cancels a pending reply. **Cancel** keeps the game. If you play Black, the bot’s first move stays on the board.
5. Click **New game** to return to setup and discard the current game.

A short sound plays when either side gives check, including checkmate. Other moves, review and takebacks are silent.

**Draw on the board** by dragging with the right mouse button. Draw the same arrow again to remove it. Knight moves get an L-shaped arrow. Right-click a square to toggle a red highlight. A left click on the board or a move by either side clears the annotations.

Each move shows the piece that moved and its starting and ending squares. Click a move to review it, or step through the game with **Back** and **Next** or the left and right arrow keys. **First** shows the starting position. **Live** returns to the latest move. Review is read-only and holds any pending bot reply until you return to live play.

Capture totals count 1 point per pawn, 3 per knight or bishop, 5 per rook and 9 per queen. The board, capture totals and evaluation bar follow the selected position. The white portion grows when White is ahead. Positive scores favor White and negative scores favor Black. Scores are in pawns and use the engine's static evaluation of material, piece placement, pawn structure, rook files, the bishop pair and king safety or endgame activity. Draws center the bar and checkmate fills it with the winner's color.

Games end on checkmate, stalemate or insufficient material. The app also declares a draw automatically on threefold repetition or after 50 moves by each side without a pawn move or capture.

## Piece style

Choose **Little Chess** (the default), **Classic** or **Basic** before starting a game. The board previews your choice immediately. The app remembers it for future games and uses the same artwork for captures and promotions.

Both builds bundle the [Little Chess](https://gexclash.itch.io/little-chess) sprite sheet by gexclash under [CC0](assets/pieces/little-chess/LICENSE.txt) and the Basic images from `assets/pieces/basic`. Players don't need a separate assets folder.

## Difficulty and engine time

Click or type **1–5** to set the maximum number of seconds StockSadit can spend on each move. The default is **3 seconds**. Click **Unlimited** or press **U** to remove the timer. Your own moves are untimed.

The desktop engine uses the settings below. One ply means one move by one side. On Easy the engine considers its move and your reply. Tactical exchanges and checks can extend beyond the normal limit. A timer can stop the search sooner. Click **New game** to interrupt a long search.

| Difficulty | Timed depth (plies) | Unlimited depth | Weaker move chance | Maximum loss (pawns) |
| --- | ---: | ---: | ---: | ---: |
| Easy | 2 | 2 | 35% | 2.50 |
| Medium | 4 | 4 | 20% | 1.50 |
| Hard | 6 | 6 | 10% | 0.75 |
| Rayyan | 8 | 8 | 3% | 0.30 |
| Abid | 10 | 10 | 0% | 0 |
| Zafir | 64 | 10 | 0% | 0 |

The bot rolls once per searched turn. When selected, it chooses among strictly lower-scoring alternatives within the limit at the last completed depth. It keeps the best move if no alternative qualifies or a mate score is involved. The limit is based on the engine’s estimate at that depth. Book moves and forced replies bypass this selection. UCI and match tools play without deliberate mistakes. Zafir restores the original timed ceiling. Unlimited preserves the original ten-ply cap.

In the desktop app, **Opening** defaults to **Random**, which shuffles five first moves as White (e4, d4, c4, Nf3 and g3) and five replies as Black for each of those starts. Each set is tracked separately across games in the same window, each choice appears once per shuffle and the next shuffle avoids an immediate repeat. Unusual first moves go straight to search.

Switch **Opening** to **Choose** to pick a specific opening or gambit (including the Alien Gambit, King's Gambit, Evans Gambit, Stafford Gambit, Englund Gambit and Budapest Gambit) from the picker overlay or cycle through them with **<** and **>**. StockSadit follows the chosen line for its own moves until the line ends or you play a different move, then switches straight to search without falling back to the random book.

V2 on Easy leaves the opening book after the first bot move. On Medium and above, v2 can follow a short book line while the position matches. Outside the book it immediately plays sole legal replies and mates in one. It can finish early when a candidate stays ahead over three depths and its score stays stable. It compares the lead to alternatives, elapsed time and the cost of the next iteration. At timeout it plays the last completed result or a legal fallback.

V2 uses a 64 MiB in-memory position table per game. New game clears it. Hard, Rayyan, Abid and Zafir use up to four search workers, depending on available CPU threads. Easier levels use one worker.

## Optional local engine tools

The desktop app works without these tools. To build them in Windows PowerShell, run

```powershell
.\build-tools.cmd
.\build\StockSadit-uci.exe
```

In the engine console, enter each line separately. Wait for `bestmove` before entering `quit`.

```text
uci
isready
setoption name Threads value 2
setoption name Hash value 64
position startpos moves e2e4 c7c5
go movetime 1000
quit
```

The UCI engine accepts FEN, coordinate moves, depth and time limits, clock increments, stop, ponderhit and new-game commands. OwnBook defaults to false for reproducible positions. Use `--v1` for the older search. Desktop difficulty and opening rotation do not change UCI settings.

For a five-pair comparison at 35 milliseconds per move, run

```powershell
.\build\StockSadit-match.exe 5 35 1 > build\games.pgn
Get-Content build\games.pgn | .\build\StockSadit-match.exe --replay
```

Arguments are opening pairs, milliseconds per move and v2 threads. Add `self` as a fourth argument for v2 self-play. The runner alternates colors, uses 12 fixed openings cyclically and disables book moves. It checks every move against the reference generator, scores games reaching 300 plies as draws and sends results to standard error. Replay accepts plain SAN mainlines, including this runner's PGN output. Small samples and repeated openings do not establish a rating.

## Optional Make targets

If you have MinGW Make installed, `mingw32-make game` builds the same Windows executable. Run `mingw32-make test` to build and run the test suite. The default target builds the tests only.

On macOS and Linux, run `make test` with a C++23 compiler. The Windows frontend uses GDI+ and the Mac frontend uses Cocoa.

## Publish a Windows release manually

1. Run `.\build-windows.cmd` in PowerShell and test `.\build\StockSadit.exe`.
2. Push the tested source to GitHub. Open [New release](https://github.com/sadithussain/chess-engine/releases/new) and select the tag for that commit, or create a new tag on that commit.
3. Enter the title and release notes, attach `build\StockSadit.exe`, then select **Publish release**. Creating a tag alone does not publish a download.
