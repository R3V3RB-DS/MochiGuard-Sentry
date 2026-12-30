# MochiGuard Sentry

The memory card version of MochiGuard: a cat called Yoru that guards against WiFi and Bluetooth attacks. For ESP32 CYD boards. Private while V1 is being built.

**Test 1** is MochiGuard 17 with Yoru's animations from the card on the home screen, and a Test page in the menu with the speeds and free memory.
It keeps every detector and alert. It installs from MochiGuard's own update page and goes back to version 17 the same way.

- The program: `firmware/`. Build it with `firmware/tools/build.py` or PlatformIO.
- The card file `sentry.pak`: `PACK=1 node art/yoru/pack.js FRAMES`, then `firmware/tools/make_pack.py FRAMES sentry.pak`. It goes on a FAT32 card, not in a folder.
