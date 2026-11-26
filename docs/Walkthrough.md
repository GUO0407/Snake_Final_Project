# 10-minute code walkthrough

Use the Windows build to record. Open the test terminal and code tabs in advance. Use your own wording and verify each explanation against the source. Paths and function names below are the references to show. Keep the edit, compile command and rerun visible in one continuous recording.

| Time | On screen |
| --- | --- |
| 0:00–0:40 | Launch screen, select Classic and a pilot, edit both grid dimensions, start a run |
| 0:40–1:35 | `src/main.c`, `AppFrame` in `src/app.c` |
| 1:35–3:15 | `Game`, `StartGame`, `GameDestroy`, `AddRocks` and `PlaceFood` |
| 3:15–4:35 | `GameSegment`, `GameStep`, turn input and collision checks |
| 4:35–5:55 | `ApplyBooster`, `GameInterval`, `Crash` and triggered feedback |
| 5:55–7:15 | Exit placement, `EnterStage`, `PlanChaseMove` and the boss HUD |
| 7:15–7:50 | Core test output, repository commit history and Web build |
| 7:50–9:35 | Live edit, recompile, run and show the timing difference |
| 9:35–10:00 | State the win condition and show the submission links |

## 0:00–0:40 · What the player does

“This is Hiss & Run. I collect cargo and drive through the gold exit in each of the first four stages. In the finale, I grow to six segments and reach the newly unlocked hatch while two Vipers chase me. Jade Lock has a brake, Solar Flash phases through walls as light, and Onyx Ram smashes one wall before slowing down. I will choose Jade Lock and Classic on an eleven by seven field. WASD steers, every third cargo in the early stages spawns as a random booster, and Space activates the selected pilot’s ability.”

## 0:40–1:35 · Entry point and structure

“The game is written in C11 with Raylib. In `main.c`, I allocate one zero-initialized `App` and pass its address to the app functions. On Windows there is a short loop that dispatches frames and then frees resources. The browser schedules the same frame function through Emscripten and receives the same app address. The screenshots on screen are produced by the C renderer in both builds.

“`AppFrame` handles the current screen. Setup edits dimensions. Ready accepts turns while the countdown runs. Play advances the rules. Pause holds the run and its effect timers while the view keeps the board visible. The footer provides resume and setup controls. `game.c` owns rules, `app.c` owns input and timing, `view.c` draws the state, and `audio.c` builds the sound cues.”

## 1:35–3:15 · Map, allocation and placement

“The setup reads two separate numbers. Each must be at least five and the maximum is thirty-six. The game repeats the validation before allocating. The `map` member is a pointer to an array of row pointers. `tiles` points to a single allocation holding all cells. Row zero points to the start, row one points one width later, and so on. That gives me `map[y][x]` while keeping the cell data contiguous. For eleven by seven, there are seven row pointers and seventy-seven tiles.

“The snake body and both search buffers also use `malloc`. The `Game` struct owns the five allocations. `StartGame` reserves enough rows and cells for both the chosen cargo board and the thirty-by-twenty chase board. It builds a temporary state and destroys that partial state on failure. On success it frees the previous state and takes ownership of the new one.

“Food sits on one free tile. I mark occupied cells, scan the grid, and when I find the nth eligible tile, I select it with probability one in n. This produces one random eligible tile without saving a second list or repeatedly guessing random positions. `RandomBelow` uses the C library's `rand()` and rejects the uneven tail of its range. The obstacle generator also uses it to sample x and y. It protects the launch bay, avoids the snake and cargo, and applies an extra reachability check.”

## 3:15–4:35 · Movement and collision

“The snake is a circular array sized to the map area. `first` is the head index. To read the nth part, add n and wrap by the capacity. A move writes a new head one slot before the current head. When length stays the same, the old tail falls outside the logical array. When I eat, length increases by one and the old tail stays.

“Input is queued two turns deep. Each proposed turn is checked against the previous accepted heading, and one turn is applied per grid step. In `GameStep` I compute the target first, check bounds before accessing the tile, then check debris and the body. A normal step can enter the old tail's position because the tail vacates during that movement. A food step checks the whole snake because the tail stays. The four delivery targets are two, three, four, and five. Meeting a target opens that stage’s exit.”

## 4:35–5:55 · Boosters and lives

“On a booster pickup's spawn, `PlaceFood` uses `rand()` through `RandomBelow` to choose one of three charged tile values. `GameTileBooster` reads that value for both the renderer and the movement code. The amber turbine, emerald compressor, or ruby heart on the map tells me which effect I will get. A normal pickup and a charged pickup both add one segment before effect handling.

“Speed Booster sets a five-second timer. The campaign multiplies the current movement interval by 0.80, so steps happen more often. Size Reducer removes up to three tail segments and clamps the length at three. It leaves the delivery total intact. Extra Life increments the shield count. On a crash with a shield, the code spends one, places the coil in its protected bay at the starting length, and gives a short countdown. Cargo and stage progress remain. The crash handler reports a loss when there is no shield. R restarts the current stage from that result.”

## 5:55–7:15 · Advanced play and feedback

“Every stage samples a starting position and heading with two free tiles ahead. The first stage has a clear map, and later stages shorten the step interval and add debris. I undo a rock if it disconnects the board or leaves a floor tile with fewer than two exits. After the last pickup, `OpenStageExit` finds a nearby exit. Entering it reuses the five buffers. The chase rebuilds the row pointers for the larger arena and places its finish across from the launch side.

“The violet gates in Stages 3 and 4 are paired shortcuts. `GameGatePreview` uses up to two queued turns to predict the entry and exit. The renderer joins the gates and displays a large direction arrow. In `GamePulse`, the chosen pilot determines the duration, and the movement and collision functions apply the corresponding effect. Jade Lock recharges on a warp. Solar Flash recharges on the first wall it crosses as light. Onyx Ram can destroy an interior basalt or ice wall. Stonebreaker consumes the armed window and lengthens the step interval for a short recoil. The pilot recharges on three consecutive tiles of the same pace type.

“In Stage 5, Magma Tyrant projects a magma stream and Glacier Wraith raises ice walls. `PlanUltimates` warns the player before Ice Age slows the whole arena or Meteor Volcano forms lava pools at separated landing zones. `GameInterval` applies the slowdown and `GameMeteorTile` identifies hazardous floor. `ChaseRouteLongEnough` rejects portal pairs that put the hatch under twenty-two moves from spawn. `ChaseStep` checks the snake’s actual length after applying the booster. When length reaches six, the door switches from locked to open and projects gold light. `GameRematch` reuses the buffers for a fresh arena.”

## 7:15–7:50 · Tests and packaging

“The tests compile the model alone. They try 320 seeded layouts, exercise all three boosters, and cover gate travel, eighty campaign layouts, attack timing, minimum finish distance, and rematches. The repository history separates the rules, interface and documentation. The Web target uses Emscripten to package the same sources with an `index.html` entry point for itch.io.”

## 7:50–9:35 · Live edit, rebuild and confirm

1. Have a running baseline build. Choose **Jade Lock**, set **16 × 12**, and start. After the countdown, let the coil travel the first two clear cells to the right. Say, “The Stage 1 baseline advances once every 0.36 seconds.” Close the window.
2. Open `src/game.c` at `GameInterval`. Edit and save the single line:

   ```c
   const float starting_interval = game->stage > 0 ? 0.48f : 0.30f;
   ```

   Say, “I am increasing the time between grid steps in the cargo stages. The stage offsets and booster multipliers still apply. The chase sets its own base interval.”
3. In a PowerShell window at the repository root, run these commands on camera:

   ```powershell
   & ./scripts/build.ps1 Windows
   & ./dist/windows/HissAndRun.exe
   ```

4. Launch **Jade Lock** on **16 × 12** again. Watch the first two cells after the countdown, then turn. Say, “The interval rose from 0.36 to 0.48 seconds. The coil takes about a third longer to advance one cell.” Do the before-and-after at the start of the run with no speed or brake active.
5. After recording, restore the campaign value to `0.36f`. Rebuild Windows and Web so the upload uses the tested baseline. Run the test target and check the Git diff before committing anything.

## 9:35–10:00 · Close

“On the result screen, I can pick a new size, retry the current stage after a loss, or end the session. I win by steering through the gold door, and the rematch button generates a new Stage 5 without replaying the cargo stages. The repository README has the build commands, controls, playable game and showcase link.”
