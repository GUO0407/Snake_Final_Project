# itch.io deployment

## Build and upload

1. Build the Web target with Emscripten, then serve `dist/web` over localhost as described in the README. Start a 5 × 7 run, pause it, resume it, and confirm that the result screen gives both choices.
2. Sign in to itch.io and open the [new project form](https://itch.io/game/new). Use **Hiss & Run** as the title and **HTML** as the kind of project.
3. Upload `dist/HissAndRun-HTML5.zip` as the browser-playable build. The ZIP root contains `index.html`, `index.js`, `index.wasm`, `index.data`, and a copy of the Raylib license. Use the ZIP directly. [Official HTML5 upload guide](https://itch.io/docs/creators/html5)
4. Use an embed size of **1120 × 768** to accommodate the game's display controls and enable fullscreen. Preview the game through itch.io. Click the canvas, edit both dimensions, launch, and verify movement, sound and pause. Check the in-game **Full screen (F)** button and the separate-tab fallback if the embed blocks full screen.
5. After the hosted build works, publish the page with visibility suitable for TA review. Join the class jam through the link announced on Moodle and select the uploaded game. Update the playable-game link in the root README.

## English itch.io page copy

**Short description**

Collect cargo, steer through four exits, and escape the Twin Vipers in a five-stage Snake campaign.

**Description**

Choose Jade Lock, Solar Flash, or Onyx Ram and grow to unlock each stage's gold door. Boosters may speed you up, trim your tail, or grant a shield. Chain three quick deliveries to refill your ability. Face Glacier Wraith in Stage 3, Magma Tyrant in Stage 4, and both in the 30 × 20 finale. Reach seven segments and escape through the glowing hatch. Select **Rematch the Vipers** to play a fresh arena.

Two to four pickups give you a choice of routes in each stage. Rare boosters emit distinct colored light.

The Windows game can load two personal voice overrides named `ice-age-call.wav` and `meteor-call.wav` from a `local-voices` folder beside the executable. Both release ZIPs use the same pair of custom callouts copied into the bundled assets. The local override folder stays outside the release archives.

Type your starting grid width and length. The solo arenas need at least 14 × 10 cells. Use WASD or the arrow keys to steer, Space for your pilot ability, P to pause, M to toggle sound, and F for full screen. Press L to switch between English and Traditional Chinese.

Jade Lock brakes and delays the Vipers. Solar Flash turns into light and phases through interior walls. Onyx Ram smashes one wall and slows down briefly from recoil.

The game launches in Classic mode with self-collisions enabled. Select Body overlap to cross your own trail. When approaching a violet gate, follow the dashed connection and the gold arrow to see which way the snake will face on exit.

## Before submission

- Confirm **Classic** is selected when demonstrating the course's self-collision rule.
- Record and upload both videos using the scripts. Verify the links in a private browser session or with an account that has the same permissions as the TAs.
- Replace all three pending link entries in the README and complete its **Use of Generative AI** section. Use the development record and your own review when preparing the disclosure.
- Confirm the TAs can access the private GitHub repository using the course's announced procedure. Submit the GitHub URL on Moodle by January 7, 2027 at 11:59 p.m.
