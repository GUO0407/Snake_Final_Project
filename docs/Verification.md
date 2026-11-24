# Rubric and verification

This check maps the course rubric to source files, local test results, and submission items. The course assigns the final score after reviewing the hosted build, repository, and recordings.

| Rubric item | Weight | Evidence | Status |
| --- | ---: | --- | --- |
| Map system | 25% | `GameStart`, `PlaceFood`, `AddRocks`, and `GameStep` in `src/game.c`. The setup takes two independent dimensions. Tests cover random placement, growth, turn validation, wall/body/debris collision and victory. | Implemented and locally tested. |
| Booster system | 20% | `ApplyBooster`, `Crash`, and `GameInterval`. Tests activate all three random outcomes, check speed expiry and size reduction, and exercise shield recovery. | Implemented and locally tested. |
| Functions | 10% | `src/main.c` delegates initialization, frame dispatch and cleanup. The rules, app, view and audio live in separate files. | Source checked. Explain the structure in the walkthrough. |
| Pointers | 10% | `Game` owns five explicit `malloc` allocations. Map rows alias contiguous tile storage. State passes by pointer. Project C files declare no file-scope data. | Source and core symbols checked. Show ownership in the walkthrough. |
| Advanced Part | 15% | Three pilot loadouts, bilingual UI, procedural barricade and portal animation, three sectors, connectivity checks, brake pulses, cargo chains, scalable display, and audio. | Implemented. Explain the algorithms and tools during the walkthrough. |
| Architecture and comments | 5% | Comments explain ownership, random sampling, the tail exception, fractional tick timing, and audio generation. | Source reviewed and compiled with strict warnings. |
| GitHub repository | 5% | Private repository with staged commits, English README, solo contribution table, build commands and supporting docs. | Pushed. Hosted links and TA access remain submission steps. |
| Gameplay through itch.io | 5% | `dist/SignalCoil-HTML5.zip` has a root `index.html` and self-contained release files. | Local browser build checked. Hosted preview and class jam entry pending. |
| 1-minute showcase quality | 5% | [Timed shot list and script](Showcase.md). | Script ready. Recording, editing and upload pending. |

## Core rules

All eight core suites passed with GCC and with WebAssembly under Node. Baseline coverage includes 320 seeded layouts, movement and collisions, three boosters, shield recovery and the win condition. Tests check 192 seeded gate placements, traversal, occupied exits, cargo chains, and each pilot's starting charges, speed, and shield behavior.

```powershell
& ./scripts/build.ps1 Test
```

## Windows

The Win64 build used GCC 14.2.0 and Raylib 5.5 on Windows 11. The executable opened a native window titled **Signal Coil** and closed with exit code 0. The Windows ZIP contains the executable, both font files and the relevant licenses.

The updated desktop build exposes resize and maximize controls. A native test resized the client area, used F11 to enter borderless full screen, and used F11 again to restore the previous size.

The bilingual Windows build opened with the English title, switched to the Traditional Chinese title on L, and restored the language on restart. The test used a separate copy of the package.

## HTML5

The Web build used Emscripten SDK 4.0.20. The Windows and Web builds use the same C files. The browser package includes its HTML shell, JS loader, WebAssembly and local assets. The archive entry paths and the Wasm header were verified.

The local Chrome test exercised scaled clicks at 840 × 540, fast width and length edits, rejection of 4 × 7, and launch of 5 × 7. It exercised S steering, Space braking, a pause that kept the frame stable, resume, collision loss, retry, session end, and return to setup. Use the hosted preview procedure in [deployment](Deployment.md) before handing the link to a TA.

The display update was tested in Chrome with a 1.5 device pixel ratio. The drawing buffer increased when the viewport expanded from 840 × 580 to 1480 × 970. The player entered full screen using the button, returned using F, and accepted scaled clicks into both dimension fields and the launch control. A restricted cross-origin embed offered a link that opened the game in a separate tab.

Chrome also checked mouse and keyboard pilot selection, starting inventories for all three characters, language changes during setup and pause, translated browser controls, and language persistence across reload. The English and Chinese screens were visually reviewed. Both vortex tiles were checked in a played Sector 2 run.

## Live-change rehearsal

A fresh native link succeeded with `starting_interval` changed from `0.30f` to `0.48f` in a temporary copy of the model. A diagnostic build printed both expected intervals. The release source uses `0.30f`. See the live-change section in the [walkthrough script](Walkthrough.md).
