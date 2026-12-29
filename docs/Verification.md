# Rubric and verification

This check maps the course rubric to source files, local test results, and submission items. The course assigns the final score after reviewing the hosted build, repository, and recordings.

| Rubric item | Weight | Evidence | Status |
| --- | ---: | --- | --- |
| Map system | 25% | `GameStartCampaign`, `PickFoodCell`, `RefillFood`, `AddRocks`, and `GameStep` in `src/game.c`. The setup takes two independent dimensions for the cargo stages. Classic implements wall, body, and debris collisions. The first four stages use length goals and entering the final chase door wins. | Implemented and locally tested; covered in the recorded walkthrough. |
| Booster system | 20% | `ApplyBooster`, `Crash`, and `GameInterval`. Tests activate all three random outcomes, check speed expiry and size reduction, and exercise shield recovery. | Implemented and locally tested; covered in the recorded walkthrough. |
| Functions | 10% | `src/main.c` delegates initialization, frame dispatch and cleanup. The rules, app, view and audio live in separate files. | Source checked; covered in the recorded walkthrough. |
| Pointers | 10% | `Game` owns five explicit `malloc` allocations. Map rows alias contiguous tile storage. State passes by pointer. Project C files declare no file-scope data. | Source and core symbols checked; memory ownership explained in the recorded walkthrough. |
| Advanced Part | 15% | Five-stage campaign, randomized launch positions and terrain, minimum-distance finish placement, two pursuers with timed fire and ice, rematches, full-step interpolation, three pilot abilities, bilingual UI, warp previews, and scalable display. | Implemented; algorithms and tools covered in the recorded walkthrough. |
| Architecture and comments | 5% | Comments explain ownership, random sampling, the tail exception, fractional tick timing, and audio generation. | Source reviewed and compiled with strict warnings. |
| GitHub repository | 5% | Public repository with a staged commit history, English README, solo contribution table, build commands and supporting docs. | Public access verified; all three required links are in the README. |
| Gameplay through itch.io | 5% | The generated `dist/HissAndRun-HTML5.zip` has a root `index.html` and self-contained release files. | Local browser build checked; [published on itch.io](https://guo0407.itch.io/hiss-and-run). The public game page and deployed HTML5 files were checked; successful playback in the grading environment has not been independently verified. |
| 1-minute showcase quality | 5% | [Gameplay trailer on YouTube](https://youtu.be/MKG13QeVTwA) (1:07). | Recorded, edited and uploaded; also embedded on the itch.io page. |

## Submission materials

- [Code walkthrough on YouTube](https://youtu.be/QR350mCppOw) (13:01): recorded and uploaded, including the live-change explanation.
- [Gameplay showcase on YouTube](https://youtu.be/MKG13QeVTwA) (1:07): recorded and uploaded, with the trailer also available on the itch.io page.
- [Published HTML5 game on itch.io](https://guo0407.itch.io/hiss-and-run).

The public README contains all three required links. The repository can be accessed without requesting collaborator access. Course jam entry and Moodle URL submission are separate course-platform steps; their completion is not recorded in this repository.

The `dist/` paths mentioned below refer to locally generated build and verification artifacts. They are excluded from Git by `.gitignore`; the published game is available through the itch.io link above. Earlier verification milestones are retained as historical development evidence.

## Core rules

The initial fifteen core suites passed with GCC and with WebAssembly under Node. A later independent GCC build of the current core test source passed all 23 suites. The model checks 320 seeded layouts, both collision modes, boosters, recovery, winning, gate placement and heading, pace timing, and the pilot abilities. Targeted cases verify Aegis's two speed-strip rewards, Ice Age's arena-wide slowdown, separated meteor zones, and shield consumption on a magma impact.

The campaign suite verifies 80 seeded layout and rule combinations. It checks starting headings, safe launch cells, varied exits and warp positions, and allocation reuse on the 30 × 20 chase board. Its shortest-path check includes teleports and allows debris crossing to verify a conservative 22-move minimum. The chase suite covers victory, retry, and a fresh rematch. The attack suite checks two-step windups, brake delay, fire and ice collisions, and ice expiration. An earlier native routing check completed the first four stages in 200 generated campaigns without replacing cargo.

```powershell
& ./scripts/build.ps1 Test
```

## Windows

The Win64 build used GCC 14.2.0 and Raylib 5.5 on Windows 11. An earlier development build opened a native window titled **Wiggle Express** and closed with exit code 0. The final game is branded **Hiss & Run**. The Windows ZIP contains the executable, all fonts, and the relevant licenses.

The updated desktop build exposes resize and maximize controls. A native test resized the client area, used F11 to enter borderless full screen, and used F11 again to restore the previous size.

The bilingual Windows build opened with the English title, switched to the Traditional Chinese title on L, and restored the language on restart. The test used a separate copy of the package.

A Win32 probe assigned IME contexts to two windows and verified that the game's input helper removed only the target window's context. The rebuilt executable launched from a separate copy, switched language on L, and closed normally.

## HTML5

The Web build used Emscripten SDK 4.0.20. The Windows and Web builds use the same C files. The browser package includes its HTML shell, JS loader, WebAssembly and local assets. The archive entry paths and the Wasm header were verified.

The local Chrome test exercised scaled clicks at 840 × 540, fast width and length edits, rejection of 4 × 7, and launch of 5 × 7. It exercised S steering, Space braking, a pause that kept the frame stable, resume, collision loss, retry, session end, and return to setup. The game is now published on itch.io; hosted playability on the grading environment remains to be confirmed.

The display update was tested in Chrome with a 1.5 device pixel ratio. The drawing buffer increased when the viewport expanded from 840 × 580 to 1480 × 970. The player entered full screen using the button, returned using F, and accepted scaled clicks into both dimension fields and the launch control. A restricted cross-origin embed offered a link that opened the game in a separate tab.

Chrome also checked mouse and keyboard pilot selection, starting inventories for all three characters, language changes during setup and pause, translated browser controls, and language persistence across reload. The English and Chinese screens were visually reviewed. Both vortex tiles were checked in a played Sector 2 run.

In the movement update, the snake's visible head kept moving across the last third of a regular step. A Chrome test verified PCM output for field editing, all three pilot buttons, language, sound, full screen, both launch outcomes, entry to each speed zone, a gate crossing, and an outer wall impact. A settings action remained silent after mute confirmation.

The rule update was tested in Chrome with the English and Chinese setup. The same replay crossed the snake's body in overlap mode and crashed in Classic. The exit arrow pointed west before a queued gate entry and remained visible on arrival. Audio output was captured on entry and the next tile in both speed zones.

Chrome captures confirmed that the board and HUD stay pixel-identical when pausing during countdown and during an active brake pulse. Both footer buttons worked. PCM samples for 1, 9, Backspace, Tab, W, and A had distinct measured pitches. A played gate crossing recharged Coil's second brake slot.

Chrome checks simulated composition key events with `key` set to `Process`, legacy key code 229, and a physical `code`. They verified language, pilot, body rule and sound changes, digit and keypad editing, launch at 5 × 7, pause, resume and return to setup. WASD, Space and R reached the C input queue. Chrome also verified full screen through F with `key` set to `Process` and checked that ordinary key presses still worked.

An earlier release was played locally in Chrome on an 8 × 7 cargo board and a 24 × 16 chase board (before the final 30 × 20 chase arena update). The run crossed all four cargo exits and verified different starts, both Traditional Chinese pursuer portraits, separate warnings, and a shared brake delay. R after a loss generated a new chase layout and retained the four completed stages. The run then escaped through the randomized gold door using physical shortcuts with simulated composition events. `dist/evidence/twin-vipers-01-arena.png` and `dist/evidence/twin-vipers-02-escape.png` show the two warnings and victory. Both release archives matched their built files, and a separate Windows copy launched and closed normally.

For the pilot update, Chrome activated all three abilities with Space and checked their 2.5, 1.8, and 4.0 second durations before the countdown completed. Aegis then collided and returned to its launch lane with the same shield count. A separate playthrough reached Stage 3, showed a left-facing warp preview, and emerged at the paired exit facing left. `dist/evidence/pilot-abilities-01-roster.png` and `dist/evidence/pilot-abilities-02-portal.png` show the Traditional Chinese roster and portal preview. The rebuilt archives matched their files, and the packaged Windows executable launched and closed normally.

The rematch release was played from Stage 1 to victory in Chrome. Both bosses displayed warnings before their attacks activated, and the game was paused to capture the fire line and ice wall. Clicking the Traditional Chinese rematch button opened a 30 × 20 arena with different terrain and start positions while retaining all four cargo stages. The new finish was at least 22 moves away. Both archives matched the rebuilt files, and the packaged Windows executable launched and closed normally.

The elemental release was played from Stage 1 to victory in Chrome. Both ultimates progressed from warning to active effects. The runtime loaded the bundled atlas, both Japanese voice files and both ultimate effects, and the Web Audio check observed non-silent buffers. The captured Traditional Chinese screens are `dist/evidence/elements-01-ice-age.png` and `dist/evidence/elements-02-meteor-volcano.png`. Both archives matched the rebuilt files, and the packaged Windows executable launched and closed normally.

## Hiss & Run art and abilities

At this development milestone, all 16 core suites passed in the Windows build and in WebAssembly under Node. The targeted tests check ordinary basalt barriers and Frost Viper's ice walls. Glint keeps the barrier intact, while Stonebreaker destroys one cell and applies recoil for 1.6 seconds. The outer boundary and magma still use the normal collision rules.

A Windows rendering fixture loaded the bundled art and bilingual typefaces and exercised the arena styles and Ice Age. The runtime created distinct Light Phase and crossing cues. Screenshots are in `dist/evidence/hiss-and-run-01-setup.png`, `dist/evidence/hiss-and-run-02-arena.png`, and `dist/evidence/hiss-and-run-03-ice-age.png`.

## Layered action audio

The native audio fixture exercised the game's existing cue dispatch for control clicks, an outer-wall collision, all three booster reveals, both terrain entries and steps, Stonebreaker with recoil, the exit hatch, stage clear, and final victory. All 15 action WAVs contain distinct non-silent PCM and leave headroom below full scale. The release sounds can be regenerated with `python scripts/make_action_audio.py`.

## Serpent bodies and local boss voices

The Windows fixture rendered the curved and tapered player and Viper bodies, a visible portal under the exit-direction arrow, the new cargo pods, and the metal setup panels. Windows accepted the caption color. The audio loader resolved both optional local boss voice files and Raylib entered playback for each. Screenshots are in `dist/evidence/realism-setup.png`, `dist/evidence/realism-arena.png`, and `dist/evidence/realism-vipers.png`.

## Bilingual title, emblem and names

The Windows rendering fixture loaded all five typefaces and the steel serpent emblem. The font generator checked both Traditional Chinese subsets against all 391 required code points. Screenshots cover the title and all three pilots in each language, plus both Stage 5 boss names. See `dist/evidence/brand-en.png`, `dist/evidence/brand-zh.png`, `dist/evidence/brand-vipers-en.png` and `dist/evidence/brand-vipers-zh.png`.

## Larger boards and booster previews

The compact HUD increases the default 16 × 12 tile side from about 40.7 to 45.5 logical pixels and the 30 × 20 chase tile side from 23.1 to 27.3. The Windows fixture rendered the larger chase board in play and paused, and captured each booster before and after pickup. See `dist/evidence/board-large-vipers.png` and the `booster-*-preview.png` and `booster-*-picked.png` captures.

The core suite spawns boosters from 100 seeds, records the visible tile type, changes the random seed, then verifies that pickup applies the originally displayed effect. It covers all three types, the five-second speed timer, tail interpolation after shortening, shield storage and recovery, and a final-cargo booster.

## Finale length goal and ability effects

The chase test enters the locked hatch without winning, then collects a trimming booster on the third pickup. At this earlier development milestone, the hatch opened only when the actual body reached six segments; the current finale target is seven. A shield rescue after that point keeps it open, crossing it wins, and rematching restores a locked hatch and three-segment snake on a freshly generated map.

The native rendering fixture captured the locked and glowing arena hatch, the first-stage gold exit, and each pilot's active ability. It also broke a wall with Onyx Ram and captured the debris and recoil. See `dist/evidence/finale-locked.png`, `dist/evidence/finale-gold-exit.png`, `dist/evidence/gold-exit-stage-one.png` and `dist/evidence/ability-*.png`.

## Viper length, collision, and eye lighting

The model test checks all six segments of each Viper and the marked next step in both body modes. Each contact immediately ends the attempt even with an active Light Phase and available shields. Existing wall, ice, and magma tests still exercise shield recovery. The campaign test verifies that the longer spawn lanes fit and that all body segments follow when the bosses move.

The native fixture captured the orange and blue eye glows at the arena's normal scale and used the HUD portraits to confirm their alignment. It also drove the player into the ice Viper's tail and captured the loss screen while shields were available. See `dist/evidence/viper-eyes-and-bodies.png` and `dist/evidence/viper-tail-collision.png`.

## Chase pickup spacing and light

The core suite checks 48 seeded chase arenas. In each, the first three pickups occupy three distinct quadrants. Each follow-up is 17–25 grid cells from the collected tile and at least 17 moves away in a route search that allows portal shortcuts and ignores debris. The same cases cover all three third-pickup types and verify that shield recovery preserves the pending item's type and its minimum travel distance from the launch bay.

The native fixture rendered the three boosters at gameplay scale before pickup and sampled the colored reflections beyond their silhouettes. See `dist/evidence/booster-light-amber.png`, `dist/evidence/booster-light-emerald.png`, `dist/evidence/booster-light-ruby.png` and the detail comparison `dist/evidence/booster-light-comparison.png`.

## Length goals and solo bosses

The campaign checks the targets of 6, 7, 8, 9 and 7 segments, including actual length after a trimming booster. The 80 seeded layouts check both solo spawn lanes and buffer reuse for boards starting at 5 × 5 and up to 36 × 36. The solo tests exercise each boss alone, the normal attacks, both reduced ultimates, and lethal contact.

The native fixture captured the current length and goal in all five stages. The Traditional Chinese solo screens show the correct boss portrait and arena sprite. The English Stage 4 screen confirms the localized target and boss name. See the `dist/evidence/campaign-stage-*.png` captures.

## Boss escape routes

The core suite reproduces the Stage 3 portal trap and the Stage 4 and 5 rock traps. It checks the warned escape cell, the tail handoff during a retreat, the full six-cell body after movement and a separate dead-end avoidance case. Existing tests preserve lethal contact and distinct boss destinations.

An additional native simulation sampled 400 seeds per pursuit stage with up to 280 movement steps per run. None reproduced a continuous 24-step lock caused by the boss's own body and fixed obstacles.

## Multiple pickups

The campaign suite checks two to four pickups per board across all five stages, verifies that all three boosters can spawn and checks that only one booster can be present at a time. Additional chase cases verify spacing with four visible pickups, replenishment after collecting one and type preservation after a shield rescue.

## Live-change rehearsal

A fresh native link succeeded with the campaign `starting_interval` changed from `0.36f` to `0.48f` in a temporary copy of the model. A diagnostic build printed both expected intervals. The release uses `0.36f` for Stage 1. The final [code walkthrough video](https://youtu.be/QR350mCppOw) (13:01) covers the live change beginning at approximately 10:56, including changing the interval from `0.36f` to `0.60f`, recompiling and running the modified game again.
