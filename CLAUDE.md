# MochiGuard Sentry

Built from MochiGuard 17 (public repo `MochiGuard`), whose CLAUDE.md rules for the code still apply: detectors only in the main loop, no Arduino BLE library, never
change the size of saved data, `due()` for long times, `cleanText` for names, about 1 KB of IRAM left. MochiGuard 17 itself stays as it is.

- V1 is everything in one: pet, outfits, places, games, play dates, on top of all detection of 17. No background music, ever. No typed chat.
- A missing, damaged or pulled card must never stop detection or delay an alert.
- A cat neglected for over a week keeps alerts from the screen and speaker, but everything is still logged. "Always guard" turns that off. Never let anything else hold back an alert.
- The dog version is made from the same source, in this same repository, which ends with two releases: MochiGuard Sentry CAT and MochiGuard Sentry DOG. It stands apart from the MochiGuard repository.

## The picture

- Six layers from the card are put together on the board: place, back, cat, front, sign, over (`player::Slot`). So any cat, outfit and place go together. A cat's colours are a palette in the clip.
- `src/core/art.h` is made by `art/yoru/v1/pack.js`: the numbers of all clips (`cast::cat`, `place`, `set`, `fx`), names, and theme colours. Its `kArt` must match the card files, so new art means new card files.
- `src/core/stage`: reads clips and mixes them a row at a time. `src/player`: plays them on the home screen, at most about 12 ms at a time. `src/card.cpp`: finds the sectors of `sentry.pak`, `sentry2.pak` and so on.
  `player::test()` tries 8, 16, 20 and 25 MHz and uses the fastest that reads without a fault.
- A clip is 240 by 252. Sideways screens leave out the top and bottom six rows.
- `player::hole`: words on top of the picture. Setting the same part again costs nothing, but changing it twice a round loads it every round.
- `art/yoru/v1`: `rig.js` and `rig2.js` are the cat, `acts.js` its moves, `fits.js` the outfits, `fx.js` the props and attackers, `scenes.js` and `../themes*.js` the places, `build.js` makes the clips (a few hours for all, `PAD=1` when one fails), `recode` packs them tighter (needed: the board only reads what it writes), `pack.js` makes the card files.

## The dog version

- The same source with `-DSENTRY_DOG=1` (`tools/build.py OUT -DSENTRY_DOG=1`, `SENTRY_FLAGS=-DSENTRY_DOG=1 tools/host.sh`). Lines in the program stand side by side as `CAT_DOG("cat", "dog")` or `PET` (`src/core/animal.h`). `test.sh` tests both.
- Generated twice, never edit: `art.h` and `art_dog.h` (`DOG=1 node pack.js names`), `words_data*.h` (`make_words.py OUT --dog`), `web_page*.h` (`embed_web.py`), `sound_data*.h` (`DOG=1 make_sounds.py`), `art_data*.h` (`DOG=1 node make_art.js`).
- `words/dog.txt` swaps lines of `lines.txt` and `talk.txt`. Everything else is shared, the safety talks too.
- A dog is two clips: `pup_BREED_STAGE_ACT` without clothes, and `wear_OUTFIT_STAGE_CUT_ACT` on top, with everything cut out that the dog has in front (`dress.js`). So every outfit fits every breed. `player::mine` picks both, `Part::wear` keeps them in step.
  Two cuts, slim and normal (`kCut`), moved down by `kDrop`. Small sizes of grown outfits are only there for the moves of the den.
- To make its card: `DOG=1 node dogclips.js OUT PART PARTS`, `DOG=1 node build.js OUT 0 1 NAMES` for what `dogworld.js` changes, `recode`, then `DOG=1 node pack.js CLIPS OUT`. Its guests: `DOG=1 GUESTS=2 node pack.js`.
- Names go by number on the air. `petName(n, dog)` gives dogs their own word for the most catlike ones, in both versions. Only add to `kDogNames` what no board has used yet.
- With less than 14 KB free a dog leaves its clothes off (`player::load`), because each layer takes memory.

## The cat

- `src/core/pet`: needs, growing, missions, neglect. Tested. Its saved block has spare bytes: use those, never change its size.
- `src/yoru`: the director. Screens (`Scr`), scenes made of `Beat`s, what it says, games. `src/core/fun`: battle, copy me, seasons.
- `src/core/playdate`: play dates over Bluetooth broadcasts of 27 bytes, company number 0xFFFF. Nobody connects. Tested with five pretend boards. `src/friends` shows it. `bt::shout` sends.
  Byte 8 has the kind of animal (cat, dog) in bits 4 and 5, and bit 6 when a friend code takes the place of seed and target.
- Nobody may be able to follow a Sentry: with the den closed it sends no name or look, and its number and Bluetooth address change every 15 minutes and after each play date (`newVisit`).
  The friend code (`src/core/pals`, saved as `pals`) only goes to those it is together with. So the list can't say that a friend is nearby, only that it is here. Never send the owner's name, age group or diary.
- Another animal is drawn from `guests.pak` on the card: numbers `cast::guest(kind, breed, fit, size, act)`, art number `kGuests` whatever the version, made with `GUESTS=1 node pack.js CLIPS guests.pak '^dog_'`. It needs the moves of
  `friends.cpp` in sizes 0 and 1 (`MOVES` in `dogs.js`). Without the file it hides in a box. A dog's coat number is its breed. Each breed has a shape of its own, so an outfit costs about 57 MB for all 24. That is why the card has only those of `WEAR` in `dogs.js`,
  and two collars whose colours are palettes (`COLLARS`, outfit numbers from `cast::kCollarAt` = 112 on, which the dog version has to send). Other outfits show as the nearest one (`likeIt` in `friends.cpp`) or the bandana. The moves (`Act`) must be the same for both animals.
- `art/yoru/v1/dogs.js`: the 24 dogs, on the bones of the cat, so every outfit and move fits. Approved by the owner on 2026-12-31. Only add breeds at the end. `DOG=1` makes the scripts draw dogs instead of cats, `dogsheet.js` shows them all.
- `ui::Frame::Den`: words along the top, cats at full size without the ceiling, up to six buttons below. Its front page is Talk, Play, Add friend and Bye.
- `src/sound`: tones for alerts, short recordings made by `tools/make_sounds.py` for the cat, through the DAC on pin 26. An alert always wins.

## Talking

- `firmware/words/*.txt` holds everything there is to read. `tools/make_words.py` checks it and makes `words.pak` and `words_data.h` (what is in the program for a missing card). `src/core/words` reads it a line at a time, `src/library` finds the file.
- `talk.txt` is a tree of steps, run by `src/core/talk`. Wording for a child, a teenager and an adult. `test_words` walks every way through it.
- Whoever says they aren't safe reaches a step marked `secret`: nothing of that talk may ever be written down, and it always ends with who can help. Never weaken that. Only say something is in the diary when it is.
- The cat says before it starts that a grown-up can read the diary. The file never leaves the card: no download, no portal page that shows it, nothing on the air. It can be deleted on the board and in the portal.
- Check phone numbers before changing them. Childline, Shout, Samaritans and the domestic abuse helpline were checked on 2026-12-31.
- The order of quiz questions and of the groups in `words_data.h` is saved or counted on: only add to the ends.

## Stages

- `cast::kFitStage`: which stages wear an outfit. Kittens, young cats and legends have their own (1, 2, 8), and normal ones are drawn on the grown cat only (12), which a legend shows as well. `fitForStage` picks what is worn. `Pet::fit()` keeps the wish.
- The den needs small cats, so the card also has the normal outfits in the older small sizes, for the moves used there.
- `kIdle` has a bit for each stage that does it.

## Testing

- `firmware/tools/host.sh` runs the real main loop, screens and card files on a computer with a script (`test/host/host.cpp` lists the commands), with address and undefined-behaviour checks. Use it after every change to a screen.
- `-DSENTRY_EMULATOR=1` builds for Espressif's QEMU, without radio, and tours all screens. Put a small pack (under 2 MB) at 0x1F0000 of the flash file. With `-icount shift=3` it shows the speed of a board at half pace. QEMU can't start WiFi.

## Other

- Memory is the tight spot: with WiFi and Bluetooth on, test 1 had 23 KB free and 4 KB at the lowest. `__wrap_esp_wifi_init` in `src/radio.cpp` holds WiFi to 14 buffers. Put big things on the heap for a moment, not in static memory.
- `kFirmwareStamp` keeps its old name, so MochiGuard 17 accepts Sentry as an update and the other way round. Test 1 is 18, V1 is 19, its first fixes 20, driving mode and card files through the portal 21, large care buttons, one Play menu and a steadier hunt 22, the tracker hunt and leading back to where something was heard 23, the care screen with buttons all around, 51 idle moments, hunger by stage, breaking things and no grown-ups mode 24, touching, requests, presents, characters, Talk, the quiz levels and the person's name 25, Angry and advice for each feeling 26, looks and outfits for each stage, talks, the diary and words on the card 27, larger friends screens, the list of friends and dogs on play dates 28, without driving mode 29, the WiFi check and device reports 30, the dog version 31 (the cat's 31 has the dogs' names and the last outfit in the chooser).
- A tap or `enter()` can be newer than the `now` of the round. Compare as `int32_t(now - then)`, never as a plain unsigned difference: that closed every cat screen at once in build 19. The simulator's clock runs during a round to catch it.
- `TrackerFound` shows a tag at its first message, one alert for all, gone after 40 seconds. `successor()` keeps a hunt on a tag that changed address. `freshScan()` empties the lists, never the detectors.
- `src/core/netcheck`: the WiFi check. It only connects and hangs up, never sends anything through an open port, and only looks at the network it has joined, started by hand. It goes slowly on purpose: an ESP32 is asked for one port every 16 seconds and
  addresses come 900 ms apart, so that another Sentry on the same WiFi doesn't report a port scan or a sweep. It waits when less than 14 KB is free. The order of `kList` is the worst first, and `lan::Knocker` does the real work. `lanType` says "likely" unless something proves it. Never tried on a real board.
- There was a driving mode in builds 21 to 28 (`git log -- firmware/src/core/motion.cpp`). The owner had it removed on 2026-12-31. `noCar` stays in the saved settings unused.
- Normal updates are one firmware file. Build 27 replaced all card files. Anything new after that goes in one extra file with the next number, and the person is told clearly when the card needs something.
- `src/packin`: card files (up to 24, guests.pak as number 98 and words.pak as 99) from the portal, in pieces of 128 KB with the main loop in between. Tested against the real FatFs with `test/fat/packin_test.cpp` (needs `ff.c` of ESP-IDF 5.5).
- A new card file has its own `kArt`. `player::test` skips files whose number differs, and `player::load` looks for places and props only in the first file. Both need a change when an extra file is made, so that the ones before it stay valid. Only ever add to the ends of the lists in `art.h`.
- `src/core/warmth`: the steps of a hunt, set from a film of a real board (Flipper Zero: -70 to -74 dBm at 2 feet, -46 to -52 beside it). Everything else gets a guessed offset for sending louder, in `App::startHunt`.
- Tags speak every 2 seconds (AirTag, Samsung, Google), Tile about every 4, some up to 5. So `Warmth` keeps the last three messages for them and works by time, not by message. `loudness()` holds the guesses for each
  kind: better too low than too high, because `kTouch` lifts a louder one by itself once it is close. On a real board a tag behind a wall was hunted down to about 2 feet (build 23). Other tags not checked yet.
- Addresses: Samsung tags change every 15 minutes, also when lost. After a day lost they keep the same number inside (`BleInfo::mark`). Google and Apple tags change once a day away from their owner. `follow()` also
  looks at a new tag again after some seconds, because the old one is only missed then, and `perhapsMoved()` holds back the pop-up for such a tag for up to 8 seconds.
- `src/core/places`: which WiFi networks were around when a tag was heard, for ten tags, saved. `lead()` in `main.cpp` compares it with now, once a hunt has gone quiet and the person pressed Take me there. It gives an area, never a
  direction, needs two networks or more, and a new blip moves the place along.
- A full card: `card::measure` sets `low` with 8 MB left and at least 1 MB of logs (or a write that didn't fit), and `Page::CardFull` asks once a day. Nothing is deleted without a Yes. Half lines are cut off again.
- Card size: the finished card files, with the other animal's play date set, at most 1,800 million bytes, because a 2 GB card has to do. The release pages recommend 4 GB.
- `src/fat.h`: FatFs with cut down buffers. Writing the card log took 9 KB for a moment before, very likely the 4 to 5 KB low points of test 1 and build 21. Never go back to `SD.h` or `esp_vfs_fat`. `test/fat/card_test.cpp` runs `card.cpp` against the real FatFs. `watchMemory` in `main.cpp` tells on the Board page what caused the lowest point.
- `ui::Frame`: the cat's own screens. The picture shrinks to two thirds (`Stage::small`, three rows and pixels become two) and stands in the middle, with large buttons around it. `Around` is Care and Style, `Pick` the choosers. Words stand beside it, only what the cat says is on it. In the bath and at the doctor's the whole picture shows, without buttons.
- The cat should be fun to pick up, never needy: `kPace` in `pet.cpp` holds hunger for each stage. It must keep guarding for well over a week alone, and a weekend must not make it ill.
- `Feeling::Upset`: something broke (`kBreaks` in `yoru.cpp`, by number in the save, so add at the end). It still guards. `Fx::BrokeGuitar` and on are drawn in the same order.
- `Fights`: one fight scene for each kind of attack, until that has been quiet for 30 minutes. By kind, not by address, because floods make up a new address each time.
- No grown-ups' code: nothing is locked here. Always guard is a plain choice under Settings, Guarding, and in the portal. `unlockAll` stays in the saved settings unused.
- Children may treat the cat as a friend. It is kind, never makes anyone feel guilty for being away or ignoring a request (`kWish`), and points to people they trust when they feel sad or worried. See Talking.
- `Settings::v25.owner`: the person's name, for the cat's words only. Never in play dates, logs or on the air.
- Touch: `poke` takes the spot from `within`, measured up from the feet because hats change the height. `Screen::Tap::rub` is a finger that keeps moving. Secrets at 7, 12, 18 and 25 pokes.
- `src/core/quiz`: questions are saved by number, so never reorder them. The right answer is always first in the list. Check facts before adding one.
- `Pet::trait`, `cantStand` and `favouriteToy` come from the cat's number, so they need no saved space.
- Idle moments (`kIdle` in `yoru.cpp`): each one comes by once before any comes back. New ones may use any act with any prop on the card.
- Double tap always opens the guard menu. The Play menu is the same one from the cat's Play button (`yoru::wantsPlay`). Only a tap on the cat itself (`yoru::onCat`) opens Care.
- Keep the board simple: cat, name, outfit and theme all in Style. The portal is for fine tuning.
- Known fault in 17, fixed here: the stuck check in `bootguard::watch` could, very rarely, restart a healthy board.
- Play dates, a race and the talks work between two real boards (build 27). Never tried on one: cat sounds, a week of neglect, and all that MochiGuard 17's notes list.
