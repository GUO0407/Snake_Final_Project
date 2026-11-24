# Wiggle Express

Weave a cargo snake through speed zones, take a warp shortcut, and deliver the full manifest.

## Team

| Student ID | Contribution (parts worked on) |
| --- | --- |
| F64134035 | Solo project scope covering map and boosters, sector and brake systems, interface and sound, testing, builds, and submission materials. |

## Links

- **Playable game (itch.io)**: Pending upload. The HTML5 build produces `dist/SignalCoil-HTML5.zip`.
- **10-minute code walkthrough video**: Pending recording and upload. [Walkthrough script and live-change demo](docs/Walkthrough.md)
- **1-minute showcase video**: Pending recording and upload. [Showcase script and shot list](docs/Showcase.md)

## About the Game

Wiggle Express sets Snake inside a cargo relay. Pick a pilot, steer through cluttered lanes, and open three sectors of increasing difficulty. Blue slow zones give you more time to turn. Pink fast zones shorten each step. Link quick pickups to earn a brake charge, then use the violet gates to cross the board. Amber cargo grants a random booster. An extra-life shield sends you back to the launch bay with your delivery progress intact.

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
& ./dist/windows/SignalCoil.exe
```

Keep the executable beside its `assets` folder. To distribute the native build, use `dist/SignalCoil-Windows.zip`.

**HTML5**

```powershell
# Use emsdk install 4.0.20 and emsdk activate 4.0.20 in the SDK directory first.
# Load the SDK in the same PowerShell session used to build.
. C:/path/to/emsdk/emsdk_env.ps1
& ./scripts/build.ps1 Web
python -m http.server 8000 --bind 127.0.0.1 --directory dist/web
```

The build also discovers an activated SDK in `.tools/emsdk`. Open `http://127.0.0.1:8000` for a local browser test, then upload `dist/SignalCoil-HTML5.zip` as an HTML game. [itch.io packaging and submission steps](docs/Deployment.md)

## Controls

| Action | Input |
| --- | --- |
| Change grid width and length | Type digits, use Backspace or Delete, and switch fields with Tab or a click |
| Choose a pilot | Click a character card or press Left / Right on the setup screen |
| Choose the body rule | Click **Body overlap** or **Classic**, or press B on the setup screen |
| Launch | Enter or **Launch run** |
| Steer | W / A / S / D or arrow keys |
| Brake pulse | Space |
| Pause or resume | P or Esc. The pause strip offers **Resume** and **Setup** below the board |
| Full screen | F or **Full screen** in either build. F11 also works on Windows |
| Toggle sound | M |
| Switch UI language | L or the language button in the header |
| After a run | Enter for setup, R to retry the same dimensions, Q to end |

On Windows, drag the window edge or use the maximize button. In the HTML5 player, **Full screen (F)** sits above the game. Use **Open game in a new tab** if the embed disallows full screen. In browser full screen, use P to pause and Esc to leave full screen.

Click the game once to focus it if browser keyboard input is inactive. Ending a run with Q closes the Windows application. In a browser, it ends the session and offers a return to setup.

Shortcuts use the same physical keys with English or Chinese input selected. The Windows game window disables text composition for its own controls, and the browser player reads the physical key even when an input method reports a composition event. The dimension fields accept digits from the top row and numeric keypad.

English is the first-launch default. Choose Traditional Chinese in the header to translate the setup, HUD, pause, and result screens. The preference is saved locally.

## Features

### Basic Part

- **Map system.** The player chooses independent widths and lengths from 5 to 36. A heap-allocated 2D grid stores debris and cargo. `rand()` determines their placement. The snake grows by one on every pickup before any booster takes effect. In Classic, a wall, body, or debris collision ends an unshielded run. Deliver 6 to 24 cargo, depending on area, to win. Both outcomes offer a new game or an end to the session.
- **Booster system.** Every third cargo is amber and calls `rand()` to select one of three effects. **Speed Booster** speeds up the coil for five active seconds. **Size Reducer** trims up to three segments with a minimum length of three. **Extra Life** stores a shield that absorbs a collision and restarts the coil in the bay, keeping cargo progress.
- **Functions and pointers.** A short `main` delegates initialization, frames, and cleanup. `GameStart` creates the map rows, contiguous tiles, circular snake body, and search buffers with `malloc`. Functions receive pointers to their context. Project code declares no file-scope data variables.

### Extra Part

- **Three rising sectors.** Each sector increases the baseline speed and adds randomly positioned debris. A breadth-first search verifies each candidate preserves floor connectivity and leaves at least two exits per floor tile.
- **Speed zones.** Blue floor strips lengthen the step interval by 32%. Pink strips shorten it by 24%. The effect applies while the head is on a strip and composes with brake pulses and speed boosters. Each strip has an entry cue and a shorter cue on every following step within the strip.
- **Body overlap.** The default rule lets the head cross its own body, including at a gate exit. Walls and debris count as collisions in both modes. Choose Classic to play with the assignment's self-collision rule.
- **Brake pulse.** Slow movement for 2.5 active seconds. Begin with one charge and restore one every four deliveries, up to three. Brake and speed modifiers can overlap and pause together.
- **Cargo chains.** Collect three cargo with at most 12 moves between consecutive pickups to earn an additional brake charge. The HUD counts down the moves until the chain expires. A shield rescue resets the chain.
- **Relay gates.** Sector 2 opens two linked violet gates. Before entry, a gold arrow on the paired gate shows the projected exit heading. The arrow stays briefly after the snake emerges. In Classic, a red cross marks a body-blocked path. Gates are placed away from the launch bay, snake, and cargo.
- **Three pilot passives.** Coil can recover one brake charge from a successful warp per sector. Kite starts faster with two brakes and has 16 moves between pickups to preserve a chain. Shell starts with a shield and can restore one on every fifth delivery when its shield count is empty.
- **Animated board art.** Procedurally drawn barricades have alternating warning stripes and blinking lights. Stripes along the rim mark the boundary, and the relay gates animate as rotating vortices.
- **Scalable display.** Windows supports resizable and borderless full-screen play. The Web player supports full screen and increases its drawing resolution on larger and high-DPI displays. The layout keeps the board and larger HUD text in proportion.
- **Continuous movement and audio.** The snake moves throughout each grid interval, with timing accounting for changes in terrain and timed effects. Digits, accepted turns, selection, editing, pause, and resume have distinct synthesized cues. Collisions, gates, zones, and deliveries have their own event sounds.
- **Visible pause.** The board, HUD, countdown, and timers hold their current state. A footer strip provides resume and setup controls.
- **Input and record.** A two-turn queue supports rapid corners while rejecting direct reversals. Window focus loss pauses the run. Best deliveries persist in a local file on Windows or browser local storage when available.

## Tools and Libraries Used

- Raylib 5.5 for windowing, keyboard and mouse input, drawing, font rendering, and audio playback.
- C standard library for heap allocation, random draws, file I/O, and waveform calculations.
- GCC and MinGW Make for native Windows builds. Emscripten and WebGL for the browser build.
- Space Grotesk and Space Mono distributed under the SIL Open Font License. [Font files and licenses](assets/)
- Signal Coil TC is a bundled glyph subset derived from Noto Sans TC under the SIL Open Font License. [Upstream font and license](https://github.com/google/fonts/tree/main/ofl/notosanstc)

## Use of Generative AI  (required)

## Notes

- The assignment PDF specifies a 10-minute walkthrough with a live edit, rebuild, and rerun. The README template lists five minutes. The walkthrough follows the PDF. The template uses “Extra Part” where the PDF uses “Advanced Part.”
- [Rubric check and verification](docs/Verification.md)
- [Deployment and submission steps](docs/Deployment.md)
- [Development record](docs/Development.md)
- To update the bundled font after editing Chinese text in C, run `python scripts/subset_chinese.py path/to/NotoSansTC.ttf` with FontTools installed. The normal game builds use the bundled subset.
