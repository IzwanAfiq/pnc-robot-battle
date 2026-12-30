# PNC Robot Battle

A browser game based on the Robot Battle Challenge (Karnival STEM Peringkat Kebangsaan 2026).

- `index.html` is the whole game (keyboard, touch, joystick, GAGOH or MDDRC5 board over Web Serial, one board per player, online play with a room code).
- `music/boss-battle.mp3` is the home screen song: Boss Battle Theme by Cleyton Kauffman, CC0 (opengameart.org/content/boss-battle-theme).
- An MDDRC5 works with its original firmware (tested against v1.0.6 output). `boards/` has optional MDDRC5 code that updates faster and turns the motors off during play, as Arduino source and a ready-made `.uf2`.
- `api/visit.js` and `lib/cell.js` are the visitor counter, stored in Vercel Blob.
