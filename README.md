# PNC Robot Battle

A browser game based on the Robot Battle Challenge (Karnival STEM Peringkat Kebangsaan 2026).

- `index.html` is the whole game (keyboard, touch, gamepad / RC, GAGOH or MDDRC5 board over Web Serial, online play with a room code).
- `music/boss-battle.mp3` is the home screen song: Boss Battle Theme by Cleyton Kauffman, CC0 (opengameart.org/content/boss-battle-theme).
- `boards/` has the MDDRC5 code that sends the RC sticks to the game, as Arduino source and a ready-made `.uf2`.
- `api/visit.js` and `lib/cell.js` are the visitor counter, stored in Vercel Blob.
