# StockSadit

Play chess against StockSadit v1 on Windows or macOS. Both desktop apps use the same C++ move generator, evaluation, search and game controls.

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
2. Pick a difficulty and a time limit per engine move. Choose **White**, **Black** or **Random** and click **Start game**. Random picks White on even Unix seconds and Black on odd seconds.
3. Your pieces appear at the bottom. White moves first, so the engine opens when you play Black.
4. Click a piece to see its legal destinations, then click a destination. To castle, move the king two squares. For promotion, click the piece you want.
5. Click **New game** to return to setup and discard the current game.

The sidebar shows recent moves and both capture totals. **White took** shows the black pieces captured by White. **Black took** shows the white pieces captured by Black. Captures appear in move order and reset with each new game.

Games end on checkmate, stalemate or insufficient material. The app also declares a draw automatically on threefold repetition or after 50 moves by each side without a pawn move or capture.

## Difficulty and engine time

Click or type **1–5** to set the maximum number of seconds StockSadit can spend on each move. The default is **3 seconds**. Click **Unlimited** or press **U** to remove the timer. Your own moves are untimed.

Difficulty sets the maximum number of half-moves the engine looks ahead. Easy searches up to 3, Medium up to 5 and Hard up to 10. The engine can finish early. If time runs out, it uses the best move from the last completed depth.

Unlimited keeps the depth limit. Hard with Unlimited can take a long time. Click **New game** to interrupt the search and return to setup.

## Optional Make targets

If you have MinGW Make installed, `mingw32-make game` builds the same Windows executable. Run `mingw32-make test` to build and run the test suite. The default target builds the tests only.

On macOS and Linux, run `make test` with a C++23 compiler. The Windows frontend uses GDI+ and the Mac frontend uses Cocoa.

## Build both downloads from GitHub

1. Push the code to `main`. In **Actions**, choose **Build StockSadit** and click **Run workflow** on `main`. This manual workflow runs the tests and builds both apps without publishing a release.
2. Open the completed run and download **Windows** and **macOS** under **Artifacts**. Extract each outer archive once to get `StockSadit.exe` and `StockSadit-macOS.zip`.
3. Test the apps before publishing. Check that the game starts on both sides and that captures appear and clear after **New game**.
4. Under **Releases**, draft a release using a new tag on the same commit you built. Attach both files and select **Set as latest release** before publishing. Keep older tags and their downloads intact.
