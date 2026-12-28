# StockSadit

Play chess against StockSadit v1 in a native Windows desktop window. The game uses the project's C++ move generator, evaluation and alpha-beta search.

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

Run these commands in PowerShell from the repository root. No Make installation is required.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
g++ -std=c++23 -O2 -static -mwindows app/main.cpp classes/board.cpp namespaces/eval.cpp namespaces/movegen.cpp namespaces/search.cpp -o build/StockSadit.exe -lgdiplus -lgdi32 -luser32
```

### 3. Launch

```powershell
.\build\StockSadit.exe
```

You can also double-click **StockSadit.exe** in the **build** folder. Close the game before rebuilding after source changes.

## How to play

1. Select **StockSadit v1** in the engine dropdown. This is the first and only version available.
2. Pick **Easy**, **Medium** or **Hard**, then choose **White**, **Black** or **Random** and click **Start game**. Random picks White on even Unix seconds and Black on odd seconds.
3. Your pieces appear at the bottom. White moves first, so the engine opens when you play Black.
4. Click a piece to see its legal destinations, then click a destination. To castle, move the king two squares. For promotion, click the piece you want.
5. Click **New game** to return to setup and discard the current game.

The sidebar shows the latest moves. Games end on checkmate, stalemate or insufficient material. The app also declares a draw automatically on threefold repetition or after 50 moves by each side without a pawn move or capture.

## Difficulty

| Level | Maximum depth | Thinking time per move |
| --- | ---: | --- |
| Easy (default) | 3 | Stops after depth 3 |
| Medium | 5 | About 1 second or less |
| Hard | 10 | About 5 seconds or less |

One depth level represents one move by one side. All levels finish depth 3 even if that takes longer than the budget. Medium and Hard then search one level deeper at a time. When time runs out, the engine plays the best move from the last completed depth. The actual depth depends on the position and your computer. Different levels can choose the same move.

## Optional Make targets

If you have MinGW Make installed, `mingw32-make game` builds the same Windows executable. Run `mingw32-make test` to build and run the test suite. The default target builds the tests only.

The desktop UI uses Windows APIs and GDI+. On other systems, the engine and game logic tests can be built separately with `make test` and a C++23 compiler.
