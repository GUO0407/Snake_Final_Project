# 10-minute code walkthrough

Use the Windows build to record. Open the test terminal and code tabs in advance. Use your own wording and verify each explanation against the source. Paths and function names below are the references to show. Keep the edit, compile command and rerun visible in one continuous recording.

| Time | On screen |
| --- | --- |
| 0:00–0:40 | Launch screen, select Classic and a pilot, edit both grid dimensions, start a run |
| 0:40–1:35 | `src/main.c`, `AppFrame` in `src/app.c` |
| 1:35–3:15 | `Game`, `GameStart`, `GameDestroy`, `AddRocks` and `PlaceFood` |
| 3:15–4:35 | `GameSegment`, `GameStep`, turn input and collision checks |
| 4:35–5:55 | `ApplyBooster`, `GameInterval`, `Crash` and triggered feedback |
| 5:55–7:15 | Sector update, `FloorConnected`, relay gates, cargo chains and display scaling |
| 7:15–7:50 | Core test output, repository commit history and Web build |
| 7:50–9:35 | Live edit, recompile, run and show the timing difference |
| 9:35–10:00 | State the win condition and show the submission links |

## 0:00–0:40 · What the player does

“This is Wiggle Express, a Snake game about carrying cargo through three debris sectors. Coil has the normal pace, Kite trades a faster pace for an extra brake, and Shell starts with a shield. I will choose Coil and Classic on an eleven by seven field. WASD changes my direction. Mint cargo counts toward my delivery goal, amber cargo awards a random booster, and Space activates a brake pulse.”

## 0:40–1:35 · Entry point and structure

“The game is written in C11 with Raylib. In `main.c`, I allocate one zero-initialized `App` and pass its address to the app functions. On Windows there is a short loop that dispatches frames and then frees resources. The browser schedules the same frame function through Emscripten and receives the same app address. The screenshots on screen are produced by the C renderer in both builds.

“`AppFrame` handles the current screen. Setup edits dimensions. Ready accepts turns while the countdown runs. Play advances the rules. Pause holds the current run and its effect timers. Result shows either relay complete or signal lost. Files are split by responsibility. `game.c` owns rules, `app.c` owns input and timing, `view.c` draws the state, and `audio.c` builds the sound cues. The rules can run in tests without opening a window.”

## 1:35–3:15 · Map, allocation and placement

“The setup reads two separate numbers. Each must be at least five and the maximum is thirty-six. The game repeats the validation before allocating. The `map` member is a pointer to an array of row pointers. `tiles` points to a single allocation holding all cells. Row zero points to the start, row one points one width later, and so on. That gives me `map[y][x]` while keeping the cell data contiguous. For eleven by seven, there are seven row pointers and seventy-seven tiles.

“The snake body and both search buffers also use `malloc`. The `Game` struct owns the five allocations. Start builds a temporary, independent state. On failure the partially built state is destroyed, so an existing run stays valid. On success, it frees the old state and takes ownership of the new state.

“Food sits on one free tile. I mark occupied cells, scan the grid, and when I find the nth eligible tile, I select it with probability one in n. This produces one random eligible tile without saving a second list or repeatedly guessing random positions. `RandomBelow` uses the C library's `rand()` and rejects the uneven tail of its range. The obstacle generator also uses it to sample x and y. It protects the launch bay, avoids the snake and cargo, and applies an extra reachability check.”

## 3:15–4:35 · Movement and collision

“The snake is a circular array sized to the map area. `first` is the head index. To read the nth part, add n and wrap by the capacity. A move writes a new head one slot before the current head. When length stays the same, the old tail falls outside the logical array. When I eat, length increases by one and the old tail stays.

“Input is queued two turns deep. Each proposed turn is checked against the previous accepted heading, and one turn is applied per grid step. In `GameStep` I compute the target first, check bounds before accessing the tile, then check debris and the body. A normal step can enter the old tail's position because the tail vacates during that movement. A food step checks the whole snake because the tail stays. The delivery target is map area divided by five, bounded from six to twenty-four. Meeting it wins the run.”

## 4:35–5:55 · Boosters and lives

“Every third cargo is marked `CHARGED`. Its special appearance tells you a booster is coming. The effect is decided at pickup by a random integer covering the three booster values. A normal pickup and a charged pickup both add one segment before effect handling.

“Speed Booster sets a five-second timer. The movement interval is temporarily multiplied by 0.66, so steps happen more often. Size Reducer removes up to three tail segments and clamps the length at three. It leaves the delivery total intact. Extra Life increments the shield count. On a crash with a shield, the code spends one, places the coil in its protected bay at the starting length, and gives a short countdown. Cargo and sector progress remain. The crash handler reports a loss only when there is no shield. The HUD shows speed time, shield count, and the latest pickup effect.”

## 5:55–7:15 · Advanced play and feedback

“At the one-third and two-thirds delivery thresholds, the relay advances to a new sector. Steps become faster and the game attempts more debris placements. For each candidate, I temporarily mark the cell as rock and flood-fill from the launch bay. The queue visits each reachable non-rock neighbor once. I undo a rock if the visited count is too low or if a floor tile has fewer than two possible exits. A moving snake can still block its own escape.

“When Sector 2 opens, `OpenGates` samples two free tiles outside the bay. `GameGateAhead` uses the next queued turn to preview the paired exit and heading. Classic checks the snake's body, and overlap mode lets the head cross it. The two modes share wall and debris collisions. The gate has its own synthesized cue.

“Space spends one brake charge. Deliver four cargo or chain three quick pickups to recharge it. Blue strips give more time for each move and pink strips give less. `AdvanceMotion` keeps fractional progress when the pace changes, and the renderer uses the full step interval to slide each segment. Settings actions, wall hits, gates and terrain transitions have distinct cues synthesized in `audio.c`. Press L to switch the HUD language.”

## 7:15–7:50 · Tests and packaging

“The tests compile the model alone. They try 320 seeded layouts, exercise all three boosters, and cover gate placement and travel, chain expiry, and winning. The repository history separates the rules, interface, build, and documentation. The Web target uses Emscripten to package the same sources with an `index.html` entry point for itch.io.”

## 7:50–9:35 · Live edit, rebuild and confirm

1. Have a running baseline build. Choose **Coil**, set **16 × 12**, and start. After **Get ready**, let the coil travel the first two clear cells to the right. Say, “The Sector 1 baseline advances once every 0.30 seconds.” Close the window.
2. Open `src/game.c` at `GameInterval`. Edit and save the single line:

   ```c
   const float starting_interval = 0.48f;
   ```

   Say, “I am increasing the time between grid steps. The sector penalties and the booster multipliers still work the same way.”
3. In a PowerShell window at the repository root, run these commands on camera:

   ```powershell
   & ./scripts/build.ps1 Windows
   & ./dist/windows/SignalCoil.exe
   ```

4. Launch **Coil** on **16 × 12** again. Watch the first two cells after the countdown, then turn. Say, “The interval rose from 0.30 to 0.48 seconds. The coil takes 60% more time to advance one cell, so there is more time to steer.” Do the before-and-after at the start of the run with no speed or brake active.
5. After recording, restore `0.30f`. Rebuild Windows and Web so the upload uses the tested baseline. Run the test target and check the Git diff before committing anything.

## 9:35–10:00 · Close

“On the result screen, I can pick a new size, retry the same dimensions, or end the session. The objective is to deliver the amount on the HUD and finish the relay. The repository README has the build commands, controls, playable game and showcase link.”
