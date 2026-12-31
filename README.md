# MochiGuard Sentry

The memory card version of [MochiGuard](https://github.com/R3V3RB-DS/MochiGuard): a cat that lives in an ESP32 CYD board, guards against WiFi and Bluetooth attacks,
and needs looking after. Private while V1 is being tried out.

**V1 (build 26)**

- Every detector and alert of MochiGuard 17, always in sentry mode.
- One cat per board: 24 cats, 73 outfits, 52 places, about 200 names. Kitten, young cat, grown cat, legendary cat.
- Care: food, wash, play, sleep, medicine. A kitten gets hungry after about four hours, and every stage needs less. Now and then something it plays with breaks, and it sulks until you play with it. Caring, missions, games, scans and hunts make it grow. A cat that is left alone for well over a week stops guarding until it has been looked after. **Always guard** under Settings switches that off.
- Hunt lists only what gives off a signal now. Trackers have a screen of their own, and a pop-up the moment one is found. Hunt, Trackers and Nearby start a fresh scan each time. The hunt suits tags that only send every few seconds. When one goes quiet, it leads you back to about where it was last heard, by comparing the WiFi networks around. Radar, full sweep, nearby, log, lessons.
- A cat with a character of its own: poke or stroke its ears, nose, tummy, tail and paws, answer when it asks for something, find its favourite toy and food, and get a present from it once a day. Talk has feelings, calm breathing, jokes and safety tips. It calls you by the name you give in the portal, which stays on the board.
- Learn: 28 lessons, and a quiz of 50 questions in five levels, from Explorer to Master.
- Games: bug hunt, battle, copy me, pounce, lucky box. Training makes the scans quicker.
- Play dates: up to four Sentries near each other share a den, with ready-made messages, battles, bug hunts, signal races, and hide and seek.
- Sounds with a speaker on the board: all, alerts only, or silent. No music.

## Install

1. Copy every `sentry*.pak` file to a FAT32 memory card, straight on the card and not in a folder.
2. Update from the portal or the update page with the program file, as with MochiGuard. Settings and lists stay.

Without the card the board guards just the same and shows a still picture.

The card also gets two logs: `mochiguard-log.csv` with the alerts, and `mochiguard-found.csv` with everything found. Both can be downloaded in the portal, under Log.

**Driving mode.** It notices a ride in a car from how quickly networks come and go, and asks. Nobody has to tap: without an answer it starts by itself, the cat gets in the car, and it ends once networks stay around again. Tags in passing cars stay quiet, and Flock Safety cameras and Axon police gear are told at once. Every other alert carries on. It only finds what gives off a WiFi or Bluetooth signal, which many road cameras do not, so silence never means a road has no cameras.

**New card files** can be put on the memory card through the portal, under Settings. The card stays in.

## Build

- The program: `firmware/tools/build.py OUT` or PlatformIO. Tests: `firmware/tools/test.sh`.
- The whole program on a computer, with a script of taps and attacks: `firmware/tools/host.sh`.
- The card files: `art/yoru/v1/run.sh CLIPS 3`, then `node art/yoru/v1/pack.js CLIPS OUT`.

Never confirmed on a real board: see the end of `CLAUDE.md`.
