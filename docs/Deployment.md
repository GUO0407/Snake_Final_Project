# itch.io deployment

## Build and upload

1. Build the Web target with Emscripten, then serve `dist/web` over localhost as described in the README. Start a 5 × 7 run, pause it, resume it, and confirm that the result screen gives both choices.
2. Sign in to itch.io and open the [new project form](https://itch.io/game/new). Use **Wiggle Express** as the title and **HTML** as the kind of project.
3. Upload `dist/SignalCoil-HTML5.zip` as the browser-playable build. The ZIP root contains `index.html`, `index.js`, `index.wasm`, `index.data`, and a copy of the Raylib license. Use the ZIP directly. [Official HTML5 upload guide](https://itch.io/docs/creators/html5)
4. Use an embed size of **1120 × 768** to accommodate the game's display controls and enable fullscreen. Preview the game through itch.io. Click the canvas, edit both dimensions, launch, and verify movement, sound and pause. Check the in-game **Full screen (F)** button and the separate-tab fallback if the embed blocks full screen.
5. After the hosted build works, publish the page with visibility suitable for TA review. Join the class jam through the link announced on Moodle and select the uploaded game. Update the playable-game link in the root README.

## English itch.io page copy

**Short description**

Steer a cargo snake through a debris field and use limited brake pulses to survive three rising sectors.

**Description**

Choose Coil, Kite, or Shell to pilot a flexible carrier through the relay field. Take the blue slow lanes for a tight turn or race through the pink speed strips. Amber cargo may speed you up, trim your tail, or grant a shield. Chain three quick deliveries to refill the brake, then route through the violet vortices when Sector 2 opens. Deliver the full manifest to bring the relay online.

Type your grid width and length to begin. Use WASD or the arrow keys to steer, Space to brake, P to pause, M to toggle sound, and F for full screen. Press L to switch between English and Traditional Chinese. A 5 × 7 field makes for a short first run.

Coil recharges a brake through a gate once per sector. Kite has a longer cargo-chain window. Shell can rebuild a spent shield after every five deliveries.

Body overlap lets you cross your own trail. Choose Classic to include self-collisions. When a move is aimed into a violet gate, the arrow at the paired gate shows the exit heading.

## Before submission

- Select **Classic** when demonstrating the course's self-collision rule.
- Record and upload both videos using the scripts. Verify the links in a private browser session or with an account that has the same permissions as the TAs.
- Replace all three pending link entries in the README and complete its **Use of Generative AI** section. Use the development record and your own review when preparing the disclosure.
- Confirm the TAs can access the private GitHub repository using the course's announced procedure. Submit the GitHub URL on Moodle by January 7, 2027 at 11:59 p.m.
