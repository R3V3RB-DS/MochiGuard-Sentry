# MochiGuard Sentry

The memory card version of [MochiGuard](https://github.com/R3V3RB-DS/MochiGuard): a cat that lives in an ESP32 CYD board, guards against WiFi and Bluetooth attacks,
and needs looking after. Private while V1 is being tried out.

There are two versions, made from the same source: the **cat** and the **dog**. What follows is about the cat. The dog does all of it too, with 24 breeds, 14 collars, toys, food, sounds, jokes and names of its own.
They meet on play dates. Each has its own program file and its own card files, so don't mix them.

**V1 (build 31)**

- Every detector and alert of MochiGuard 17, always in sentry mode.
- One cat per board: 24 cats, 100 outfits, 52 places, about 200 names, 63 moves. It is born a baby kitten and becomes a young cat, a grown cat and a legend. Each looks different and moves in its own way. A kitten and a young cat have outfits of their own, a grown cat wears nearly everything, and a legend has golden gear on top.
- Care: food, wash, play, sleep, medicine. A kitten gets hungry after about four hours, and every stage needs less. Now and then something it plays with breaks, and it sulks until you play with it. Then the broken thing lies there. Caring, missions, games, hunts, scans and everything new it finds make it grow. A cat that is left alone for well over a week stops guarding until it has been looked after. **Always guard** under Settings switches that off.
- Hunt lists only what gives off a signal now. Trackers have a screen of their own, and a pop-up the moment one is found. Hunt, Trackers and Nearby start a fresh scan each time. The hunt suits tags that only send every few seconds. When one goes quiet, it leads you back to about where it was last heard, by comparing the WiFi networks around. Radar, full sweep, nearby, log, lessons.
- A cat with a character of its own: poke or stroke its ears, nose, tummy, tail and paws, answer when it asks for something, find its favourite toy and food, and get a present from it once a day. It calls you by the name you give in the portal, which stays on the board.
- Talk: choose how you feel and why, and the cat answers with its own reaction, a question back and small advice, for a child, a teenager or an adult. Also calm breathing, jokes and safety tips. See **Talking and the diary** below.
- Learn: 28 lessons, and a quiz of 75 questions in five levels, from Explorer to Master.
- Games: bug hunt, battle, copy me, pounce, lucky box. Training makes the scans quicker.
- Play dates: up to four Sentries near each other share a den, with ready-made messages, battles, bug hunts, signal races, and hide and seek. Whoever it met is in a list, and can be added as a friend. Outside a play date a Sentry only says that another cat is near: no name, no look, and a new number every quarter of an hour.
- Sounds with a speaker on the board: all, alerts only, or silent. No music.

## Install

1. Copy every `sentry*.pak` file, `guests.pak` and `words.pak` to a FAT32 memory card, straight on the card and not in a folder. Coming from an older build, delete all its `.pak` files first. A 2 GB card is enough, 4 GB is recommended.
2. Update from the portal or the update page with the program file, as with MochiGuard. Settings and lists stay.

Without the card the board guards just the same, shows a still picture and has a small set of words.

The card also gets two logs: `mochiguard-log.csv` with the alerts, and `mochiguard-found.csv` with everything found. Both can be downloaded in the portal, under Log.

**WiFi check.** Under Tools, it looks at the devices on your own WiFi for 14 ports that are often left open, such as Telnet, remote desktop, file sharing and cameras, and says in plain words what to do. It starts only when you press Start, takes about 5 minutes for a normal home, and guarding carries on. It connects and leaves, nothing more, and it can't see other ports or what is open to the internet.

**A new device on your WiFi.** Press Details on the alert for its name, maker, most likely kind, IP and MAC address, when it was first heard and its open ports. The full report also goes in the card's list of everything found.

**Talking and the diary.** Setup asks for an age group and whether to keep a diary, and both can be changed later on the board under Settings, About you, or on the Cat page of the portal. The diary is a file on the memory card, `mochiguard-feelings.csv`, with the date, the time, the feeling and what was chosen, so a parent can read it on a computer. It is never sent anywhere. The cat tells a child or a teenager that a grown-up can read it before it starts. Whoever chooses that they are not safe is never written down, and gets the numbers of people who can help (in the UK). The cat is a toy: it can't understand speech, can't call anyone, and says so.

**New card files** can be put on the memory card through the portal, under Settings. The card stays in.

## Build

- The program: `firmware/tools/build.py OUT` or PlatformIO. Tests: `firmware/tools/test.sh`.
- The whole program on a computer, with a script of taps and attacks: `firmware/tools/host.sh`.
- The card files: `art/yoru/v1/run.sh CLIPS 3`, then `recode PACKED CLIPS/*.clip` (see `recode.cpp`) and `node art/yoru/v1/pack.js PACKED OUT`. The dogs: `GUESTS=1 node art/yoru/v1/pack.js PACKED OUT/guests.pak '^dog_'`. The dog version: see `CLAUDE.md`.

Never confirmed on a real board: see the end of `CLAUDE.md`.
