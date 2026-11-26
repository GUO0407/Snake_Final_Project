# Development record

## 自行撰寫 (Self-authored)

I designed and wrote the initial C11 scaffold and completed the development work listed below. I used Codex to review my code.

| Area | Work performed | Relevant files and checks |
| --- | --- | --- |
| Game model | Represented the board as a grid and tracked the snake's position, body, and direction. | `src/game.h`, `src/game.c` |
| Basic gameplay | Defined the grid-step movement, turning, growth, and boundary and self-collision rules. | `src/game.c` |
| Board and body storage | Defined the initial structure for the game to own the board and snake body and size both from the board dimensions. | `src/game.h`, `src/game.c` |
| Game lifecycle | Defined the basic interfaces to start a game, advance one grid step, and release the game state. | `src/game.h`, `src/game.c` |
| Cargo placement and pickup | Defined where cargo can appear on the board and how collecting it grows the snake. | `src/game.c` |
| Booster effects | Helped implement the speed, shrink, and extra-life boosters. | `src/game.c`, model tests, and first development commit. |
| Playable interface | Generated the Raylib app, procedural interface and audio, controls, persistence, sector progression, and brake mechanic. | `src/app.c`, `src/view.c`, `src/audio.c`, and interface commit. |
| Builds | Installed the pinned Raylib and Emscripten tools, created reproducible builds, and prepared upload archives. | `scripts/build.ps1`, `web/shell.html`, and distribution commit. |
| Submission prep | Drafted the English README, timed scripts, live editing steps, and rubric checks. | README and `docs/`. |
| Input method compatibility | Kept Windows text composition out of the game window and passed browser physical key codes to the existing game controls. | `src/desktop_input.c`, `web/shell.html`, `src/app.c`, and the keyboard checks. |
| Five-stage campaign | Added progressive cargo stages, walk-in exits, stage retry, and an original boss duel with armor, pursuit, and a tail weak point. Updated the English and Traditional Chinese interface, audio, font subset, and recording scripts. | `src/game.c`, `src/view.c`, `src/art.c`, `src/audio.c`, and the campaign and duel checks. |
| Iron Viper chase | Changed the finale to an escape through a gold door. Added a fixed 16 × 11 arena with barriers, speed strips, and a warp shortcut. Updated the pursuer to vary between following and interception, show its next tile, and respond to braking. | `src/game.c`, `src/art.c`, `src/view.c`, and the campaign and chase checks. |
| Twin Vipers and randomized starts | Expanded the arena to 24 × 16, added Frost Viper and two-color movement cues, and randomized player starts and terrain while reserving launch lanes. Updated the exit and gate placement to keep an ordinary walking route. | `src/game.c`, `src/view.c`, and the randomized campaign and twin-pursuer tests. |
| Pilot abilities and warp preview | Redesigned Ember and Aegis, gave the three pilots different Space abilities and recharge traits, and added a two-step route preview with paired highlights and a direction label. | `src/game.c`, `src/app.c`, `src/art.c`, `src/view.c`, `src/audio.c`, and the pilot and gate tests. |

## AI 使用 (Use of AI)

Codex helped generate and revise C11 code for the game model and collisions, heap allocation and cleanup, and the randomized item-placement algorithm. Codex also helped implement the boosters, generated code for the Raylib app, helped prepare builds, and drafted submission materials. The table below records additional AI-assisted work.

| Stage | AI-assisted work | Evidence |
| --- | --- | --- |
| Requirements | Read the assignment and README template, checked the five PDF pages, and identified the walkthrough-duration conflict. | README notes and walkthrough. |
| Player feedback | Increased text size and contrast, added full-screen and resize behavior, then implemented paired gates and cargo chains. | `src/view.c`, `web/shell.html`, `src/game.c`, and the extended core tests. |
| Pilot and language update | Added three pilot loadouts, procedural character and obstacle art, Traditional Chinese translations, and an offline font subset. | `src/art.c`, `src/view.c`, `src/app.c`, `web/shell.html`, `assets/`, and the pilot tests. |
| Movement and sound update | Renamed the game Wiggle Express, extended interpolation across each tick, added fast and slow strips, and expanded the synthesized audio cues. | `src/game.c`, `src/audio.c`, `src/app.c`, `src/view.c`, and the pace tests. |
| Rules and gate feedback | Added selectable body overlap, a heading preview at the paired gate, and dedicated in-zone step sounds. | `src/game.c`, `src/app.c`, `src/view.c`, `src/art.c`, and the collision and gate tests. |
| Pause and pilot feedback | Moved pause controls to the footer, separated input tones, and added warp recharge, extended chains, and shield restoration. | `src/view.c`, `src/audio.c`, `src/game.c`, and the pilot passive tests. |
| Fire and ice rematch | Expanded the final arena to 30 × 20, added timed fire and ice attacks with sound and previews, and added a victory rematch. Portal placement now preserves a minimum 22-move finish route. | `src/game.c`, `src/app.c`, `src/art.c`, `src/view.c`, and the attack and rematch tests. |
| Default body rule | Made Classic the launch default and kept Body overlap available on the setup screen. | `AppInit` in `src/app.c` and browser launch checks. |
| Elemental ultimates | Reworked Aegis to charge on pace strips. Added Ice Age, Meteor Volcano, extended ice walls, and original offline Japanese spell calls and elemental sounds. | `src/game.c`, `src/view.c`, `assets/elemental-atlas.png`, `assets/audio/`, and `scripts/make_element_audio.py`. |
| Title, arena and pilot refresh | Renamed the game Hiss & Run / 溜之大吉. Added realistic portraits, animated booster reveals, arena and interface materials, a spreading Ice Age effect, Stonebreaker and Light Phase. | `assets/`, `src/game.c`, `src/view.c`, `src/art.c`, `src/audio.c` and the wall ability tests. |
| Action and control audio | Built separate material impacts, door and victory cues, three booster signatures, separate terrain entries and steps, and a layered Stonebreaker recoil. Control clicks use mechanical contact and release transients. | `scripts/make_action_audio.py`, `assets/audio/action/`, `src/audio.c` and `src/app.c`. |

## Hiss & Run art prompts

The built-in image tool produced the following original textures. The game uses packed PNG atlases and renders animated light, ice, dust and booster effects over them.

| Asset | Prompt summary |
| --- | --- |
| `assets/pilots-and-boosters.png` | Top-down mint viper, gold-veined light snake and armoured violet basalt snake heads. An amber turbine, an emerald compression clamp and a caged ruby heart. Transparent 3 × 2 atlas. |
| `assets/arena-tiles.png` | Broken basalt wall, violet tungsten portal rim, slate floor, pink fast lanes, blue frosted slow lanes and burgundy volcanic floor. Photoreal materials in a 3 × 2 atlas. |
| `assets/glacial-ice.png` | Straight-down Arctic lake ice with branching white fractures, deep blue facets and clear, translucent areas. |
| `assets/interior-surfaces.png` | Dark service concourse, brushed titanium panel, amber-reflected gunmetal button finish and a glowing gold escape hatch. Four texture quadrants. |
| `assets/vipers.png` | Overhead black basalt and translucent glacier vipers with molten veins and sharp ice crests. Transparent two-column atlas. |

## Elemental atlas

Generated with the built-in image tool and resized to 768 × 256 with alpha preserved for `assets/elemental-atlas.png`. The game samples one column per material.

> Generate one landscape 3-column VFX sprite atlas with a genuinely transparent alpha background. Exactly three equally spaced, isolated subjects, each centered at x=1/6, 1/2, 5/6, all centers at half image height. Keep each silhouette comfortably within its own equal-width column, with large transparent separation and surrounding alpha. Left: realistic jagged translucent cyan glacial ice crystal cluster with deep blue crystalline shadow and bright white facet highlights; looks like sharp frozen water. Middle: realistic circular pool of vivid molten lava with an orange incandescent interior, black fractured basalt rim, a few upward molten droplets, camera angled mostly top-down. Right: a single recognizable rugged dark volcanic meteor rock, superheated gold-orange cracks, restrained bright molten edges and tiny embers, mostly dark outer silhouette so it reads as a moving projectile. Three isolated high-contrast small game VFX sprites, no ground plane, no text, no character, no logos, no gradients in the background, no panels. Physically detailed material, strong coherent silhouettes that remain readable at 24-48 pixels.

The eight WAV files ship with both builds. Regenerate them with `scripts/make_element_audio.py` using NumPy, `pyopenjtalk-plus`, and the NIT ATR503 M001 HTS voice. [Voice attribution](../assets/audio/NOTICE.txt)
