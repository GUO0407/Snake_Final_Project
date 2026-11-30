# Development record

## Self-authored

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

## Use of AI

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
| Title, arena and pilot refresh | Renamed the game Hiss & Run. Added realistic portraits, animated booster reveals, arena and interface materials, a spreading Ice Age effect, Stonebreaker and Light Phase. | `assets/`, `src/game.c`, `src/view.c`, `src/art.c`, `src/audio.c` and the wall ability tests. |
| Action and control audio | Built separate material impacts, door and victory cues, three booster signatures, separate terrain entries and steps, and a layered Stonebreaker recoil. Control clicks use mechanical contact and release transients. | `scripts/make_action_audio.py`, `assets/audio/action/`, `src/audio.c` and `src/app.c`. |
| Serpent, portal and window finish | Added textured curved bodies for all three pilots and both Vipers. Replaced the portal, two cargo pods and all three booster props. Styled the Win32 window frame and added local voice loading for the two boss callouts. | `src/art.c`, `src/view.c`, `src/desktop_input.c`, `src/audio.c` and the new sprite atlases. |
| Board visibility and booster previews | Enlarged the board by compacting the HUD. Moved random booster assignment to cargo placement and used the resulting tile to draw the preview and apply the pickup effect. | `src/game.c`, `src/view.c`, bilingual typefaces and the seeded booster tests. |
| Finale length goal and lighting | Added a six-segment goal to the two-Viper arena. Preserved its randomized hatch location and added a persistent gold signal after unlock. Updated the pilots with vapor, light trails and basalt impact effects. | `src/game.c`, `src/view.c`, `src/art.c` and the chase length test. |
| Viper bodies and eyes | Doubled each Viper to six occupied cells. Made contact end the attempt in both body modes and aligned orange and blue emission with the existing head textures. | `src/game.c`, `src/art.c`, `src/view.c` and collision tests for both bosses. |
| Finale pickup spacing and light | Spread follow-up pickups while accounting for warp shortcuts. Added amber rotor streaks, green compressor light and red heart pulses over the existing metallic and crystal props. | `src/game.c`, `src/art.c`, `src/view.c` and the seeded cargo tests. |
| Finale quadrant spacing | Increased the spacing and favored quadrants with no previous pickup. Shield rescues keep the placement rule after the first collection. | `src/game.c`, `src/game.h` and the seeded cargo tests. |
| Solo pursuits and length goals | Added Glacier Wraith to Stage 3 and Magma Tyrant to Stage 4 with gentler attack schedules. Increased the five length goals and used a shared boss model across the three pursuits. | `src/game.c`, `src/app.c`, `src/view.c` and the solo boss tests. |
| Boss escape routes | Simulated body movement before choosing a turn. Allowed an unoccupied path through the vacating tail and added a marked retreat from the tail end when the head is cornered. | `src/game.c`, `src/view.c` and the three reproduced trap fixtures. |
| Viper timing and silhouettes | Set a shared minimum gap between ultimate windups. Refined the Vipers' silhouettes using narrower necks, brighter eye highlights, and slightly darker body scales. | `src/game.c`, `src/art.c`, `src/view.c` and the ultimate timing test. |
| Game identity and names | Replaced the header symbol and window icon with one metal viper badge. Set the English wordmark on one line, installed bilingual display and interface fonts, and gave the pilots and Vipers new names. | `assets/window-icon.png`, `src/view.c`, `src/app.c` and `scripts/subset_chinese.py`. |

## Hiss & Run art prompts

The built-in image tool produced the following original textures. The game uses packed PNG atlases and renders animated light, ice, dust and booster effects over them.

| Asset | Prompt summary |
| --- | --- |
| `assets/pilots-and-boosters.png` | Top-down mint viper, gold-veined light snake and armoured violet basalt snake heads. An amber turbine, an emerald compression clamp and a caged ruby heart. Transparent 3 × 2 atlas. |
| `assets/arena-tiles.png` | Broken basalt wall, violet tungsten portal rim, slate floor, pink fast lanes, blue frosted slow lanes and burgundy volcanic floor. Photoreal materials in a 3 × 2 atlas. |
| `assets/glacial-ice.png` | Straight-down Arctic lake ice with branching white fractures, deep blue facets and clear, translucent areas. |
| `assets/interior-surfaces.png` | Dark service concourse, brushed titanium panel, amber-reflected gunmetal button finish and a glowing gold escape hatch. Four texture quadrants. |
| `assets/vipers.png` | Overhead black basalt and translucent glacier vipers with molten veins and sharp ice crests. Transparent two-column atlas. |

## Serpent and reactor art prompts

The built-in image tool generated the three atlases below. The game uses the scale textures on curved body sections. The window icon combines the new gate frame and the Coil portrait.

### serpent-scales.png

> Use case: stylized-concept. ONE landscape sprite atlas, genuine transparent alpha. EXACTLY five well-separated, photoreal overhead snake BODY MIDSECTION sprites in a 3 equal column by 2 equal row grid with empty lower right cell. Each sprite is a cropped lateral, horizontal, straight cylindrical snake trunk section, roughly 1.9:1 length to thickness, showing hard broad overlapping scale relief and a rounded silhouette. Ends horizontally continue the body and are cropped cleanly without any face, eyes, head, tongue, tail, coils, or pointing tip. Large pad between all cells. Top-left emerald green viper scales with wet darker jade flanks and minted highlights; top-middle ivory-gold viper with luminous white-gold veins and dark honey flanks; top-right dark basalt violet armored reptile body with jagged seams and purple crystal face; bottom-left dark obsidian lava viper trunk with deep orange glowing fissures and charcoal edges; bottom-middle arctic viper trunk of icy transparent cyan and silver overlapping fracture scales, sapphire blue shaded edges. Crisply readable micro detail at 18-40 pixels, top-down physical realism, rich material contrast, no background, floor, text, labels, decorative noise outside any sprite.

### reactor-props.png

> Use case: stylized-concept. One 3-column x 2-row photoreal top-down GAME ASSET atlas with true transparent alpha in the background, exactly one discrete compact object centered in every equal square region with generous transparency between objects. Top left plain mint-white cargo pod: a real industrial storage canister made of metal and luminous mint glass; top center charged booster mystery pod: a gold hazard-striped plasma core in a steel locking mechanism with an amber white glowing bulb and six guard ribs; top right circular intricate dark titanium sci-fi teleportation ring with violet neon rim and small cool-white lights, large dark hollow central opening for a portal vortex composited at runtime. Lower left amber turbine speed booster with explicit blades and bright electric-blue core; lower center emerald compression device with four inward steel jaws and square silhouette; lower right ruby red crystal heart with rounded heart silhouette, thin gold safety cage and bright pink core. Top down orthographic, bright dazzling glow confined inside each cell, polished convincing metals, no text, terrain or ground plane, no grey backdrop or cast shadows on the background.

### interior-surfaces.png

> Use case: ui-mockup. Realistic dark industrial game interface material atlas. Landscape, strictly equal quadrants. Upper-left is a real cinematic armored engineering station interior with asymmetric cool cyan and amber practical lights, thick pipes, dark wet steel, low contrast and dark center for legible text. Upper-right is dark low-contrast layered steel-alloy cabinet fascia with horizontal brushed grain and machined inset cuts. Lower-left is close-up dark warm gunmetal push-button surface with horizontal bevel, refined reflection and warmer upper edge. Lower-right is a dark transparent-center, golden-metal ESCAPE HATCH device on a pure black isolated backdrop, thick rectangular housing, open luminous green-white slit. Four clean quadrants from edge to edge, no gaps, letters, symbols, watermarks, visible UI, controls, or labels.

## Metal viper badge

The built-in image tool generated the original badge. The game uses a transparent 192 × 192 version for its header and native window icon in `assets/window-icon.png`.

> Use case: logo-brand. Generate a single beautifully photoreal miniature 3D EMBLEM for the header of a dark industrial retro-futurist snake game. True transparent alpha. A chunky circular old tungsten-and-brushed-nickel medallion, with a jade-green metallic viper curling into a near-circle with the head visibly raised, two fine amber lamps on the rim like a reactor inspection badge. Bold serpentine silhouette whose shape is easy to recognize at 36 pixels, small realistic scale finish, metal edge highlights and bevels, black inner core visible around the emerald shape. Straight front view, compact crisp silhouette, centered with breathing room on all sides, coherent with a deep blue-black engine room. No text, lettering, number, logos, frame outside the coin, tile, checkerboard, web controls or solid background.

## Elemental atlas

Generated with the built-in image tool and resized to 768 × 256 with alpha preserved for `assets/elemental-atlas.png`. The game samples one column per material.

> Generate one landscape 3-column VFX sprite atlas with a genuinely transparent alpha background. Exactly three equally spaced, isolated subjects, each centered at x=1/6, 1/2, 5/6, all centers at half image height. Keep each silhouette comfortably within its own equal-width column, with large transparent separation and surrounding alpha. Left: realistic jagged translucent cyan glacial ice crystal cluster with deep blue crystalline shadow and bright white facet highlights; looks like sharp frozen water. Middle: realistic circular pool of vivid molten lava with an orange incandescent interior, black fractured basalt rim, a few upward molten droplets, camera angled mostly top-down. Right: a single recognizable rugged dark volcanic meteor rock, superheated gold-orange cracks, restrained bright molten edges and tiny embers, mostly dark outer silhouette so it reads as a moving projectile. Three isolated high-contrast small game VFX sprites, no ground plane, no text, no character, no logos, no gradients in the background, no panels. Physically detailed material, strong coherent silhouettes that remain readable at 24-48 pixels.

Both builds ship the same six elemental effects and two custom boss callouts. `scripts/make_element_audio.py` reproduces the effects and the original synthetic callouts using NumPy, `pyopenjtalk-plus`, and the NIT ATR503 M001 HTS voice. [Voice attribution](../assets/audio/NOTICE.txt)
