# Rubric and verification

This check maps the course rubric to source files, local test results, and submission items. The course assigns the final score after reviewing the hosted build, repository, and recordings.

| Rubric item | Weight | Evidence | Status |
| --- | ---: | --- | --- |
| Map system | 25% | `GameStartCampaign`, `PlaceFood`, `AddRocks`, and `GameStep` in `src/game.c`. The setup takes two independent dimensions for the cargo stages. Classic implements wall, body, and debris collisions. Four cargo targets clear their stages and entering the final chase door wins. | Implemented and locally tested. Select Classic for the walkthrough. |
| Booster system | 20% | `ApplyBooster`, `Crash`, and `GameInterval`. Tests activate all three random outcomes, check speed expiry and size reduction, and exercise shield recovery. | Implemented and locally tested. |
| Functions | 10% | `src/main.c` delegates initialization, frame dispatch and cleanup. The rules, app, view and audio live in separate files. | Source checked. Explain the structure in the walkthrough. |
| Pointers | 10% | `Game` owns five explicit `malloc` allocations. Map rows alias contiguous tile storage. State passes by pointer. Project C files declare no file-scope data. | Source and core symbols checked. Show ownership in the walkthrough. |
| Advanced Part | 15% | Five-stage campaign, path-aware exits, varied boss pursuit with a visible next move, checkpoint retry, full-step interpolation, three pilot passives, speed strips, bilingual UI, portals, brake pulses, cargo chains, and scalable display. | Implemented. Explain the algorithms and tools during the walkthrough. |
| Architecture and comments | 5% | Comments explain ownership, random sampling, the tail exception, fractional tick timing, and audio generation. | Source reviewed and compiled with strict warnings. |
| GitHub repository | 5% | Private repository with staged commits, English README, solo contribution table, build commands and supporting docs. | Pushed. Hosted links and TA access remain submission steps. |
| Gameplay through itch.io | 5% | `dist/SignalCoil-HTML5.zip` has a root `index.html` and self-contained release files. | Local browser build checked. Hosted preview and class jam entry pending. |
| 1-minute showcase quality | 5% | [Timed shot list and script](Showcase.md). | Script ready. Recording, editing and upload pending. |

## Core rules

All thirteen core suites passed with GCC and with WebAssembly under Node. The original eleven cover 320 seeded layouts, both collision modes, boosters, recovery, winning, gate placement and heading, pace timing, and the three pilot passives.

The campaign suite verifies 80 seeded layout and rule combinations. It follows each exit, checks that the first four intervals decrease, and verifies that the buffers are reused when the board changes to 16 × 11. A targeted case verifies that an adjacent vortex can become the exit in a cargo stage when it is the only way forward. The chase suite checks different boss turns from the same positions, direct pursuit and interception, the warning tile, collision, brake delay, terrain effects, warping, victory, and retry. An additional seeded native check completed the outer route on the first attempt in 100 runs using a simple steering routine with one brake available.

```powershell
& ./scripts/build.ps1 Test
```

## Windows

The Win64 build used GCC 14.2.0 and Raylib 5.5 on Windows 11. The executable opened a native window titled **Wiggle Express** and closed with exit code 0. The Windows ZIP contains the executable, all fonts, and the relevant licenses.

The updated desktop build exposes resize and maximize controls. A native test resized the client area, used F11 to enter borderless full screen, and used F11 again to restore the previous size.

The bilingual Windows build opened with the English title, switched to the Traditional Chinese title on L, and restored the language on restart. The test used a separate copy of the package.

A Win32 probe assigned IME contexts to two windows and verified that the game's input helper removed only the target window's context. The rebuilt executable launched from a separate copy, switched language on L, and closed normally.

## HTML5

The Web build used Emscripten SDK 4.0.20. The Windows and Web builds use the same C files. The browser package includes its HTML shell, JS loader, WebAssembly and local assets. The archive entry paths and the Wasm header were verified.

The local Chrome test exercised scaled clicks at 840 × 540, fast width and length edits, rejection of 4 × 7, and launch of 5 × 7. It exercised S steering, Space braking, a pause that kept the frame stable, resume, collision loss, retry, session end, and return to setup. Use the hosted preview procedure in [deployment](Deployment.md) before handing the link to a TA.

The display update was tested in Chrome with a 1.5 device pixel ratio. The drawing buffer increased when the viewport expanded from 840 × 580 to 1480 × 970. The player entered full screen using the button, returned using F, and accepted scaled clicks into both dimension fields and the launch control. A restricted cross-origin embed offered a link that opened the game in a separate tab.

Chrome also checked mouse and keyboard pilot selection, starting inventories for all three characters, language changes during setup and pause, translated browser controls, and language persistence across reload. The English and Chinese screens were visually reviewed. Both vortex tiles were checked in a played Sector 2 run.

In the movement update, the snake's visible head kept moving across the last third of a regular step. A Chrome test verified PCM output for field editing, all three pilot buttons, language, sound, full screen, both launch outcomes, entry to each speed zone, a gate crossing, and an outer wall impact. A settings action remained silent after mute confirmation.

The rule update was tested in Chrome with the English and Chinese setup. The same replay crossed the snake's body in overlap mode and crashed in Classic. The exit arrow pointed west before a queued gate entry and remained visible on arrival. Audio output was captured on entry and the next tile in both speed zones.

Chrome captures confirmed that the board and HUD stay pixel-identical when pausing during countdown and during an active brake pulse. Both footer buttons worked. PCM samples for 1, 9, Backspace, Tab, W, and A had distinct measured pitches. A played gate crossing recharged Coil's second brake slot.

Chrome checks simulated composition key events with `key` set to `Process`, legacy key code 229, and a physical `code`. They verified language, pilot, body rule and sound changes, digit and keypad editing, launch at 5 × 7, pause, resume and return to setup. WASD, Space and R reached the C input queue. Chrome also verified full screen through F with `key` set to `Process` and checked that ordinary key presses still worked.

The release was played locally in Chrome on an 8 × 7 cargo board and a 16 × 11 chase board. The run collected all 14 cargo and crossed the four cargo exits. It switched to Traditional Chinese, used a brake and the warp shortcut, and tested a loss and R retry in the chase. It then reached the gold finish door without using a warp. The run used physical shortcuts with simulated composition events. `dist/evidence/chase-01-arena.png` and `dist/evidence/chase-02-escaped.png` show the warning tile and victory. Both release archives were checked against their built files.

## Live-change rehearsal

A fresh native link succeeded with the campaign `starting_interval` changed from `0.36f` to `0.48f` in a temporary copy of the model. A diagnostic build printed both expected intervals. The release uses `0.36f` for Stage 1. See the live-change section in the [walkthrough script](Walkthrough.md).
