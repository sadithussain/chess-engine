# StockSadit

Play chess against StockSadit v1 on Windows or macOS. Both desktop apps use the same C++ move generator, evaluation, search and game controls.

[Download the latest release](https://github.com/sadithussain/chess-engine/releases/latest). On Windows, run **StockSadit.exe**. On macOS, extract **StockSadit-macOS.zip** and open the app. The Mac download is ad hoc signed and is not notarized.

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

1. Select **StockSadit v1** in the engine dropdown. This is the first and only version available.
2. Pick a difficulty and a time limit per engine move. Choose **White**, **Black** or **Random** and click **Start game**. Random picks White on even Unix seconds and Black on odd seconds.
3. Your pieces appear at the bottom. White moves first, so the engine opens when you play Black.
4. Drag a piece with the left mouse button and release on a legal destination, or click the piece and then its destination. Dropping on an illegal square or outside the board cancels the move. To castle, move the king two squares. For promotion, click the piece you want.
5. Click **New game** to return to setup and discard the current game.

**Draw on the board** by dragging with the right mouse button. Draw the same arrow again to remove it. Knight moves get an L-shaped arrow. Right-click a square to toggle a red highlight. A left click on the board or a move by either side clears the annotations.

Each move shows the piece that moved and its starting and ending squares. Click a move to review it, or step through the game with **Back** and **Next** or the left and right arrow keys. **First** shows the starting position. **Live** returns to the latest move. Review is read-only and holds any pending bot reply until you return to live play.

The board, captures and evaluation bar follow the selected position. The white portion grows when White is ahead. Positive scores favor White and negative scores favor Black. Scores are in pawns and use the engine's static evaluation of material, piece placement, pawn structure, rook files, the bishop pair and king safety or endgame activity. Draws center the bar and checkmate fills it with the winner's color.

Games end on checkmate, stalemate or insufficient material. The app also declares a draw automatically on threefold repetition or after 50 moves by each side without a pawn move or capture.

## Piece style

Choose **Little Chess** (the default) or **Classic** before starting a game. The board previews your choice immediately. The app remembers it for future games and uses the same artwork for captures and promotions.

Both builds bundle the [Little Chess](https://gexclash.itch.io/little-chess) sprite sheet by gexclash under [CC0](assets/pieces/little-chess/LICENSE.txt). Players don't need a separate assets folder.

## Difficulty and engine time

Click or type **1–5** to set the maximum number of seconds StockSadit can spend on each move. The default is **3 seconds**. Click **Unlimited** or press **U** to remove the timer. Your own moves are untimed.

Easy searches up to 3 half-moves, Medium up to 5 and Hard up to 10. The engine follows captures, promotions and replies to check for up to 12 additional half-moves to avoid stopping mid-exchange.

The engine plays an only legal move or mate in one immediately and stops after finding a forced mate. With a timer, it can also finish from depth 4 onward if the same move leads for three consecutive depths with score changes of at most 0.35 pawns. It needs a lead of at least 0.70 pawns or at least one fifth of the allotted time spent searching. This is a confidence estimate. A deeper search can still change the choice. At timeout the engine keeps the last completed result, falling back to a legal move if no depth finished.

Unlimited keeps the depth limit. Hard with Unlimited can take a long time. Click **New game** to interrupt the search and return to setup.

## Optional Make targets

If you have MinGW Make installed, `mingw32-make game` builds the same Windows executable. Run `mingw32-make test` to build and run the test suite. The default target builds the tests only.

On macOS and Linux, run `make test` with a C++23 compiler. The Windows frontend uses GDI+ and the Mac frontend uses Cocoa.

## Build both downloads from GitHub

1. Push the code to `main`. In **Actions**, choose **Build StockSadit** and click **Run workflow** on `main`. This manual workflow runs the tests and builds both apps without publishing a release.
2. Open the completed run and download **Windows** and **macOS** under **Artifacts**. Extract each outer archive once to get `StockSadit.exe` and `StockSadit-macOS.zip`.
3. Test the apps before publishing. Check that the game starts on both sides and that captures appear and clear after **New game**.
4. Under **Releases**, draft a release using a new tag on the same commit you built. Attach both files and select **Set as latest release** before publishing. Keep older tags and their downloads intact.

## Publishing a release

Update the version and build number in app/Info.plist and commit the changes. From a tested main branch, replace the example version and message below. Pushing a new version tag publishes both downloads once the Windows and macOS jobs pass. The annotated tag message becomes the release notes.

```sh
git push origin main
git tag -a v1.5.0 -m "Describe what changed for players"
git push origin v1.5.0
```

Use [Build StockSadit](https://github.com/sadithussain/chess-engine/actions/workflows/desktop.yml) to check progress. Running the workflow manually builds test artifacts without publishing a release.
