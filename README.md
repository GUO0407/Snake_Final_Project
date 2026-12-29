# Hiss & Run

Weave a cargo snake through speed zones, take a warp shortcut, and deliver the full manifest.

## Team

| Student ID | Contribution (parts worked on) |
| --- | --- |
| F64134035 | Solo project scope covering maps and boosters, stages and pilot abilities, interface and sound, testing, builds, and submission materials. |

## Links

- **Playable game (itch.io)**: [Play Hiss & Run in your browser](https://guo0407.itch.io/hiss-and-run)
- **10-minute code walkthrough video**: [Watch on YouTube](https://youtu.be/QR350mCppOw)
- **1-minute showcase video**: [Watch on YouTube](https://youtu.be/MKG13QeVTwA)

## About the Game

Hiss & Run is a five-stage Snake campaign. Pick a pilot and grow to 6, 7, 8, 9, and 7 segments across the five stages. Each target opens an exit that casts gold light across the floor. Glacier Wraith hunts alone in Stage 3, Magma Tyrant hunts alone in Stage 4, and both pursue you in the 30 × 20 finale. The hunt continues after the exit opens. The final hatch is at least 22 moves from the starting position, including warp shortcuts.

## How to Build and Run

- **Language:** C11.
- **Compiler / tools:** GCC and MinGW Make (MSYS2 UCRT64), Raylib 5.5, Emscripten SDK 4.0.20, and PowerShell.
- **Platform tested on:** Windows 11. See [rubric and verification](docs/Verification.md) for the browser test results.

**Build**

```powershell
# Run from the repository root. Expose the MSYS2 UCRT64 bin directory first.
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
& ./scripts/build.ps1 Windows
& ./scripts/build.ps1 Test
```

On a fresh MSYS2 installation, install `mingw-w64-ucrt-x86_64-gcc` and `mingw-w64-ucrt-x86_64-make` with `pacman -S --needed` in the UCRT64 shell. The build script downloads the pinned Raylib source on first use. Font files and their licenses are included.

**Run**

```powershell
& ./dist/windows/HissAndRun.exe
```

Keep the executable beside its `assets` folder. To distribute the native build, use `dist/HissAndRun-Windows.zip`.

**HTML5**

```powershell
# Use emsdk install 4.0.20 and emsdk activate 4.0.20 in the SDK directory first.
# Load the SDK in the same PowerShell session used to build.
. C:/path/to/emsdk/emsdk_env.ps1
& ./scripts/build.ps1 Web
python -m http.server 8000 --bind 127.0.0.1 --directory dist/web
```

The build also discovers an activated SDK in `.tools/emsdk`. Open `http://127.0.0.1:8000` for a local browser test, then upload `dist/HissAndRun-HTML5.zip` as an HTML game.

## Controls

| Action | Input |
| --- | --- |
| Change starting grid dimensions | Type digits, use Backspace or Delete, and switch fields with Tab or a click |
| Choose a pilot | Click a character card or press Left / Right on the setup screen |
| Choose the body rule | **Classic** is selected on launch. Click **Body overlap** or press B on the setup screen to switch |
| Launch | Enter or **Launch run** |
| Steer | W / A / S / D or arrow keys |
| Use the selected pilot's ability | Space |
| Pause or resume | P or Esc. The pause strip offers **Resume** and **Setup** below the board |
| Full screen | F or **Full screen** in either build. F11 also works on Windows |
| Toggle sound | M |
| Switch UI language | L or the language button in the header |
| After a run | Enter for setup, R to retry after a loss or rematch Stage 5 after victory, Q to end |

On Windows, drag the window edge or use the maximize button. In the HTML5 player, **Full screen (F)** sits above the game. Use **Open game in a new tab** if the embed disallows full screen. In browser full screen, use P to pause and Esc to leave full screen.

Click the game once to focus it if browser keyboard input is inactive. Ending a run with Q closes the Windows application. In a browser, it ends the session and offers a return to setup.

Shortcuts use the same physical keys with English or Chinese input selected. The Windows game window disables text composition for its own controls, and the browser player reads the physical key even when an input method reports a composition event. The dimension fields accept digits from the top row and numeric keypad.

English is the first-launch default. Choose Traditional Chinese in the header to translate the setup, HUD, pause, and result screens. The preference is saved locally.

## Features

### Basic Part

- **Map system.** The player chooses independent widths and lengths from 5 to 36. A heap-allocated 2D grid stores debris and cargo. `rand()` determines their placement. The snake grows by one on every pickup before any booster takes effect. In Classic, a wall, body, or debris collision ends the stage when the snake has no shield. Both outcomes offer a new game or an end to the session.
- **Booster system.** Each campaign stage keeps two to four pickups on the field, depending on its size. A newly spawned pickup has a 20% chance to be a booster when none is already on the field. A `rand()` draw also chooses the booster type, which is visible before pickup. **Amber Turbine** (Speed Booster) speeds up the coil for five active seconds. **Emerald Compressor** (Size Reducer) trims up to three segments with a minimum length of three. **Ruby Heart** (Extra Life) stores a shield that absorbs a collision and restarts the coil in the bay, keeping cargo progress. Each emits its own colored light onto the floor and has a distinct pickup effect and sound.
- **Functions and pointers.** A short `main` delegates initialization, frames, and cleanup. `GameStartCampaign` uses `StartGame` to allocate the map rows, contiguous tiles, circular snake body, and search buffers with `malloc`. Functions receive pointers to their context. Project code declares no file-scope data variables.

### Extra Part

- **Length goals and solo pursuits.** The HUD shows the current length and target. An opened exit stays open after shield recovery. In Stages 3 and 4, boards smaller than 14 × 10 grow only along the short edges to leave room for the boss. Solo bosses start farther from the launch bay, hold more often and wait longer between attacks. The solo Ice Age lasts six moves. The solo Meteor Volcano drops up to two magma pools for five moves. The map generator reserves safe spawn lanes, and the exit search avoids the current boss positions, warnings and active attacks when possible. **Implementation techniques:** C structures, stage-state transitions, reserved spawn lanes, grid-based exit search, and Raylib HUD rendering.
- **Twin Vipers.** One of the four starting pickups is near the player. The other pickups and later replacements favor different quadrants and at least 17 steps of separation from the player and each other, allowing both warp directions. If the board has fewer suitable cells, the game maximizes the shortest gap. The reserved exit unlocks at seven segments. A shield rescue before unlocking resets length and relocates the remaining items using the same spacing rule, preserving their types and the visited quadrants. Each Viper occupies six cells including its head. Contact with any segment or the marked next step ends the attempt even with shields or body overlap enabled. Magma Tyrant's orange eyes and Glacier Wraith's blue eyes mark their heads. Magma Tyrant fires a magma stream up to five tiles. Glacier Wraith marks and raises ice walls that last eight moves. Ice Age freezes the whole arena and multiplies the movement interval by 1.5 for eleven moves. Meteor Volcano marks up to three separated landing zones, then leaves magma pools for six moves. The windups start at least six moves apart. Each ultimate has a Japanese callout and a layered impact sound. A rematch randomizes the finish, terrain and warps for a new attempt. **Implementation techniques:** Rule-based pursuit using Manhattan distance, movement lookahead, randomized grid placement, route-distance checks that account for teleportation, step-based attack timers, and Raylib graphics and audio.
- **Speed zones.** Blue floor strips lengthen the step interval by 32%. Pink strips shorten it by 24% and make both Vipers hold while the player's head is on pink. The pace effects compose with brake pulses and speed boosters. Each strip has an entry cue and a shorter cue on every following step within the strip. **Implementation techniques:** Tile-based terrain classification, dynamic movement-interval multipliers, timed effects, and Raylib audio cues.
- **Body rules.** Classic is the default and treats contact with the snake's own body as a collision. Select Body overlap to cross your own body, including at a gate exit. The outer boundary remains solid. Pilot abilities can cross interior barriers. **Implementation techniques:** A selectable C rule enum, ring-buffer body occupancy checks, and shared collision handling.
- **Pilot abilities.** Space uses one energy charge. Jade Lock slows movement for 2.5 seconds and delays both Vipers for two steps. Solar Flash accelerates and turns into a streak of light for 1.8 seconds, crossing interior basalt and ice walls. Onyx Ram arms Stonebreaker for up to four seconds. It smashes one wall, continues moving and has a 55% longer step interval for 1.6 seconds. Each ability has its own animation and sound. **Implementation techniques:** Per-pilot C state, elapsed-time and step-based timers, conditional collision handling, and Raylib animation and audio.
- **Cargo chains.** Collect three cargo with at most 12 moves between consecutive pickups to earn an ability charge. Every four deliveries also restore a charge, up to three. The HUD counts down the moves until the chain expires. A rescue resets the chain. **Implementation techniques:** Delivery counters, a grid-step expiry counter, capped charge inventory, and Raylib HUD feedback.
- **Relay gates.** Stages 3 and 4 can place two linked violet gates. The chase has a randomly placed pair that the player can use while the Vipers go around. When the next one or two moves lead into a gate, a dashed line connects the highlighted entrance to the exit. A large gold arrow and a direction label show the heading. The cue stays briefly after the warp. In Classic, a coral cross marks a body-blocked route. **Implementation techniques:** Paired grid coordinates, one- and two-step movement previews, occupancy checks, and Raylib drawing.
- **Pilot recharge traits.** Jade Lock can recover energy on its first warp each stage. Solar Flash starts with two charges and can recover one the first time it phases through a wall in a stage. Onyx Ram starts with an extra regular shield and charges by moving through three consecutive tiles of the same pace type. Each of the blue and pink types can grant one charge per stage. **Implementation techniques:** Per-pilot state, per-stage recharge flags, consecutive terrain-step counters, and capped energy inventory.
- **Animated board art.** Procedurally drawn barricades have alternating warning stripes and blinking lights. Stripes along the rim mark the boundary, and the relay gates animate as rotating vortices. **Implementation techniques:** Raylib procedural drawing, textured assets, time-based animation, and rotating visual effects.
- **Scalable display.** The play screen gives most of the view to the board, with a compact status panel and square cells on wide or tall maps. Windows supports resizable and borderless full-screen play. The Web player supports full screen and increases its drawing resolution on larger and high-DPI displays. **Implementation techniques:** Raylib viewport and grid layout calculations, native full-screen controls, Emscripten, WebGL, and browser canvas resizing.
- **Continuous movement and audio.** The snake moves throughout each grid interval, with timing accounting for changes in terrain and timed effects. Buttons, digits, and accepted turns have distinct mechanical clicks. Wall impacts use metal or basalt, the exit latch and stage clear have separate cues, and each booster has its own sound. Fast tiles add an air rush and slow tiles add an icy scrape. Stonebreaker combines a fracture, falling rubble, and a decelerating skid. **Implementation techniques:** Elapsed-time grid stepping, position interpolation, Raylib audio playback, synthesized waveforms, and layered sound assets.
- **Visible pause.** The board, HUD, countdown, and timers hold their current state. A footer strip provides resume and setup controls. **Implementation techniques:** Application state transitions, paused simulation timers, and Raylib interface drawing and input.
- **Input and record.** A two-turn queue supports rapid corners while rejecting direct reversals. Window focus loss pauses the run. The campaign has its own best cargo record in a local file on Windows or browser local storage when available. **Implementation techniques:** A two-turn input queue, direction validation, focus detection, C file I/O, and browser local storage.

## Tools and Libraries Used

- Raylib 5.5 for windowing, keyboard and mouse input, drawing, font rendering, and audio playback.
- C standard library for heap allocation, random draws, file I/O, and waveform calculations.
- GCC and MinGW Make for native Windows builds. Emscripten and WebGL for the browser build.
- Chakra Petch and Share Tech Mono are bundled under the SIL Open Font License. [Font files and licenses](assets/)
- Hiss Run Text TC and Hiss Run Display TC are renamed subsets of Noto Sans TC and Noto Serif TC. The original SIL Open Font Licenses are included. [Noto CJK source](https://github.com/notofonts/noto-cjk)
- The pilots and Vipers use textured body curves, with custom hardware for the gates and five pickups. The Windows and browser builds use the same custom Japanese boss callouts. [Art prompts and development record](docs/Development.md) · [Audio attribution](assets/audio/NOTICE.txt)

- Gameplay music: [Juggernaut by Scott Buckley](https://www.scottbuckley.com.au/library/juggernaut/), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and excerpted, faded, and leveled for this game.

## Use of Generative AI  (required)

### Self-authored

I designed and wrote the initial C11 scaffold for Hiss & Run and used OpenAI Codex to review the code I wrote.

- **Game structure and rules.** I defined the grid, the snake's position, body and direction, and the basic rules for stepping, turning, growing, and checking boundary and self-collisions. I set up the board and body data structures, the interfaces for starting, advancing and ending a game, and the rules for placing and collecting cargo.
- **Playable game and input.** I worked on the speed, shrink, and extra-life boosters and on the Raylib app's interface, audio, controls, persistence, sector progression, and braking. I also worked on keeping Windows text composition out of the game window and using physical key codes for browser controls.
- **Campaign and pilots.** I added the five-stage campaign with cargo goals, walk-in exits, retries, and an early boss duel with armor and a tail weak point. I then worked on the 16 × 11 Iron Viper chase and the 24 × 16 Twin Vipers arena with randomized starts and reserved launch lanes. I also worked on distinct Space abilities and recharge traits for the three pilots, the two-step warp preview, and updates to the bilingual interface, audio, font subset, and recording scripts.
- **Multiple-pickup design.** I chose to show several pickups in every stage so players can decide which route to take. I made special pickups rarer to keep those choices meaningful.
- **Builds and submission.** I set up the pinned Raylib and Emscripten tools, prepared reproducible builds and upload archives, and worked on the English README, timed recording scripts, live-edit steps, and rubric checks.

### Codex-assisted implementation

Codex generated and revised portions of the C11 game model, collision handling, heap allocation and cleanup, and randomized item placement. It helped implement the boosters and generated Raylib code. It also helped prepare builds and draft submission materials.

- **Movement and rules.** Codex assisted with smoothing movement between grid steps, adding fast and slow strips, choosing between Classic self-collision and body overlap, adding paired gates and heading cues, and implementing cargo chains and pilot recharge effects.
- **Campaign and boss logic.** Codex assisted with the 30 × 20 finale, timed fire and ice attacks, Ice Age and Meteor Volcano, and the victory rematch. It helped preserve a minimum 22-move finish route, place later pickups across quadrants while accounting for warp shortcuts, and add solo pursuits for Glacier Wraith and Magma Tyrant. It also helped refine boss collision, attack spacing, and escape behavior when a boss is cornered.
- **Multiple-pickup implementation.** Codex assisted with board storage, replenishing collected pickups, the booster spawn roll and cap, chase spacing, and verification.
- **Interface and localization.** Codex helped improve text size and contrast, add resize and full-screen behavior, move pause controls to the footer, and make more room for the board by compacting the HUD. It also assisted with booster previews, Traditional Chinese text, bilingual fonts, pilot and Viper names, and the native Windows frame.
- **Audio and effects.** Codex assisted with separate control clicks, terrain entry and step sounds, material impacts, door and victory cues, booster sounds, and Stonebreaker recoil. It also helped integrate the Japanese boss callouts and their elemental sound effects. The elemental effects were generated with `scripts/make_element_audio.py`. The current release uses the custom Japanese boss callouts from the Windows build.
- **Assignment and documentation.** Codex helped review the assignment and README template, identify the discrepancy in walkthrough duration, and draft the walkthrough and submission materials.

### AI-generated game art

I used a generative image tool to create PNG assets for the pilot heads, Vipers, serpent scales, arena tiles, glacial ice, interface surfaces, cargo pods, portal, and booster props. The tool also generated the metal Viper badge used in the header and window icon and the elemental atlas containing ice crystals, a lava pool, and a meteor. The game uses the scale textures on curved body segments and renders animated light, ice, dust, and booster effects over the artwork.

The development record lists the relevant source files, verification checks, and original art prompts. [Development record and art prompts](docs/Development.md)

### Verification and understanding of AI-assisted work

The AI-assisted code is reviewed against the intended game rules and source structure, then checked through strict GCC compilation (`-std=c11 -Wall -Wextra -Wpedantic -Werror`) and the automated core test suite. The current suite passes all 23 test groups, including 320 seeded rectangular layouts, collision and growth rules, all three boosters, memory allocation and cleanup, stage progression, and boss behavior. The development and verification records also document native Windows and local HTML5 browser tests of controls, abilities, visual feedback, and gameplay transitions.

The recorded code walkthrough explains the architecture, dynamic memory, map and booster systems, and advanced game logic. It also demonstrates changing the starting movement interval from `0.36f` to `0.60f`, rebuilding, and running the game again to compare the behavior. See [rubric check and verification](docs/Verification.md) for the test details and [development record](docs/Development.md) for the implementation history.

## Notes

- The assignment PDF specifies a 10-minute walkthrough with a live edit, rebuild, and rerun. The README template lists five minutes. The walkthrough follows the PDF. The template uses “Extra Part” where the PDF uses “Advanced Part.”
- [Rubric check and verification](docs/Verification.md)
- [Development record](docs/Development.md)
- To update the bundled font after editing Chinese text in C, run `python scripts/subset_chinese.py path/to/NotoSansTC.ttf` with FontTools installed. The normal game builds use the bundled subset.
