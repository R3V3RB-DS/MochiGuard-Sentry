# MochiGuard Sentry

Built from MochiGuard 17 (public repo `MochiGuard`), whose CLAUDE.md rules for the code still apply: detectors only in the main loop, no Arduino BLE library, never
change the size of saved data, `due()` for long times, `cleanText` for names, about 1 KB of IRAM left. MochiGuard 17 itself stays as it is.

- V1: all detection of 17, Yoru on the main screen, care, growing up, speech bubbles, a new Hunt that lists only what is heard now, a Trackers screen, silent mode, first themes.
  V2: playing together and games. V3: extras. No background music, ever.
- A missing, damaged or pulled card must never stop detection or delay an alert.
- `src/core/pak`: the card file, with its layout in the header. `src/player`: plays it on the home screen, at most about 12 ms at a time. `src/card.cpp`: the log, and holding the card at a set speed.
  `player::test()` tries 8, 16, 20 and 26 MHz and uses the fastest that reads without a fault.
- `art/yoru`: the drawings. `cats3.js` is the cat, `anim2.js` its poses, `themes*.js` the backgrounds, `demo.js` the scenes, `pack.js` renders the clips. `tools/make_art.js` makes the still pictures in the program.
- A clip is 240 by 252. Sideways screens leave out the top and bottom six rows.
- `kFirmwareStamp` keeps its old name, so MochiGuard 17 accepts Sentry as an update and the other way round. Sentry test 1 is number 18.
- `-DSENTRY_EMULATOR=1` builds for Espressif's QEMU, without radio. Put a small pack at 0x1F0000 of the flash file. QEMU can't start WiFi.
- Known fault in 17, fixed here: the stuck check in `bootguard::watch` could, very rarely, restart a healthy board.
