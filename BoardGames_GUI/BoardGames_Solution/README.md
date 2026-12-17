# Board Game Hub (11 games, dark GUI)

* `Prebuilt/BoardGameHub.exe` - ready to run (keep `dic.txt` next to it; Word Tic-Tac-Toe needs it).
* `BoardGames_Solution.sln` - open in Visual Studio 2019/2022, pick x64, **Rebuild Solution**, F5.
  The exe is produced in `x64\Debug` or `x64\Release` (named BoardGameHub.exe, dic.txt is copied beside it).

Games: Numerical, Infinity, Obstacles, SUS, Four in a Row, 5x5, Word, Pyramid, 4x4 Moving, Diamond, Misere.

Add a game: write `build_MyGame()` in `BoardGames/win32/GameFactory.cpp` and add ONE line to `registry()`
(title, rules, player labels, accent colour, badge). The GUI (`main_win32.cpp`) never names a game.

Controls: click to play - Esc goes back - mouse wheel scrolls the menu - type a letter/digit to pick it in Word / Numerical.
4x4 Moving: place 4 pieces each, then click your piece (gold outline) and an adjacent empty cell.
