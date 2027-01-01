# MochiGuard Sentry: WiFi and Bluetooth security monitor for the ESP32 Cheap Yellow Display, with a virtual pet cat or dog

**MochiGuard Sentry turns an ESP32 Cheap Yellow Display (CYD) into a pocket security guard.** It watches WiFi and Bluetooth around the clock and warns you about deauth attacks, evil twin hotspots, port scans,
AirTags and other trackers, hidden WiFi cameras, Flipper Zero gadgets and Bluetooth spam. The guard is an animated virtual pet, a **cat** or a **dog**, that lives on the screen, grows up with you and fights off what it finds.

It is free, open source, and only defends. It never attacks, jams or tracks anyone.

![MochiGuard Sentry: WiFi and Bluetooth security for the ESP32 Cheap Yellow Display, guarded by a virtual pet cat or dog](docs/banner.png)

**[Download the CAT version](https://github.com/R3V3RB-DS/MochiGuard-Sentry/releases/tag/cat-v1)** · **[Download the DOG version](https://github.com/R3V3RB-DS/MochiGuard-Sentry/releases/tag/dog-v1)** · [Install it](#install-it-on-your-cyd-board) · [Set up the SD card](#set-up-the-sd-card) · [What it detects](#what-it-detects) · [Which boards](#which-esp32-boards-it-runs-on) · [Questions](#questions-and-answers)

| A cat and a dog, each on its own board | It spots an attack and fights it off |
|:---:|:---:|
| ![Animated virtual pet cat and dog on the home screen of an ESP32 Cheap Yellow Display](docs/home.gif) | ![The cat and the dog fight off a Bluetooth pop-up spam attack on the CYD screen](docs/fight.gif) |
| **100 outfits, 52 places** | **Play dates over Bluetooth** |
| ![Virtual pet cats and dogs change outfits and backgrounds on the ESP32 display](docs/dress-up.gif) | ![Four virtual pets from four ESP32 boards dance together over Bluetooth](docs/play-date.gif) |

Every screen on this page comes from the real program, run on a computer with made-up devices.

## Why you might want one

- **See what is around you.** Who is on your WiFi, which trackers, cameras and Bluetooth gadgets are near, and how strong their signal is.
- **Know when something is wrong.** A red or amber alert in plain words, with what it means and what to do.
- **Find it.** A signal hunt leads you to an AirTag or any other device, hotter and colder, with cat's eyes or a sniffing nose.
- **Learn security while you play.** 28 short lessons and a 75 question quiz, written so that children can follow them too.
- **A pet that is never needy.** Feed it, wash it, dress it up, play games. It can be left alone for a weekend without getting ill.
- **Private.** No account, no app, no cloud. What it finds stays on the board and its memory card.

## Cat or dog?

Both have every detector, alert, game and lesson. They meet each other on play dates.

| | CAT | DOG |
|---|---|---|
| Characters | 24 cats, from tuxedo and calico to robot and ghost | 24 breeds, from bulldog, Shiba and husky to a robot dog and a cyber wolf |
| Clothes | 100 outfits | The same 100 outfits on every breed, and 14 collars |
| Toys and food | Yarn, toy mouse, squeaky fish, sushi, milk | Tennis ball, rope, frisbee, stick, squeaky bird, bones, biscuits |
| Hunting | Cat's eyes | Sniffing nose |
| Voice | Meows and purrs | Barks and pants |
| Download | [MochiGuard Sentry CAT](https://github.com/R3V3RB-DS/MochiGuard-Sentry/releases/tag/cat-v1) | [MochiGuard Sentry DOG](https://github.com/R3V3RB-DS/MochiGuard-Sentry/releases/tag/dog-v1) |

![24 virtual pet cats to choose from in MochiGuard Sentry](docs/cats.png)

![24 virtual pet dog breeds to choose from: bulldog, French bulldog, greyhound, Doberman, Shiba, husky, corgi, Labrador, poodle, Dalmatian, pug, dachshund and more](docs/dogs.png)

## What it detects

![Security alerts on the ESP32 Cheap Yellow Display: port scan, Bluetooth spam, WiFi deauth attack, AirTag tracker and Flipper Zero](docs/alerts.png)

**WiFi attacks**
- Deauth and disassociation attacks, also against your neighbours' networks
- Evil twins, copies of your WiFi and cloned routers
- Evil portals and fake free WiFi, fake network floods, forged channel changes
- Attempts to steal a WiFi password by knocking devices off the real network

**Attacks inside your home network**
- Port scans aimed at the board, and network sweeps
- ARP spoofing (somebody posing as your router), rogue DHCP and DHCP starvation
- Name poisoning, as done by Responder
- Every new device that joins your WiFi, with its name, maker, IP address, MAC address and open ports

**Bluetooth and BLE**
- Pop-up spam and name floods, such as the ones sent with a Flipper Zero
- Unknown Bluetooth keyboards (BadUSB over Bluetooth), and devices left in pairing mode
- Flipper Zero with its Bluetooth on, and the signs of Pwnagotchi, ESP32 Marauder, Bruce, GhostESP, Evil-Cardputer and WiFi Pineapple

**Trackers, cameras and skimmers**
- AirTag and other Find My tags, Samsung SmartTag, Tile, Chipolo, Pebblebee and Google tags: a pop-up when one is found, and an alert when it stays with you
- Many WiFi cameras, camera glasses, action cameras, and Flock Safety cameras
- Bluetooth modules that are often used in card skimmers

An alert is a clue, not proof. See [what it can't do](#what-it-cant-do).

## Tools on the screen

![Tools on the CYD: guard menu, signal hunt, fox hunt, radar, full sweep, WiFi port check and device details](docs/tools.png)

- **Hunt** lists what sends a signal right now. Pick one and walk towards it. When a tag goes quiet, the hunt leads you back to about where it was last heard.
- **Radar** shows everything near as dots. The middle is the strongest signal. It knows the distance, not the direction.
- **Full sweep** checks everything in about a minute and says whether anything is unusual.
- **WiFi check** looks at the devices on your own WiFi for 14 ports that are often left open, such as Telnet, remote desktop, file sharing and cameras, and says what to do. It starts only when you press Start, and it connects and leaves, nothing more.
- **Nearby, Trackers, Log, Channel map, Bluetooth mix.** The memory card gets two lists you can open in a spreadsheet: all alerts, and everything that was found.
- **The portal** is a page on your phone for setup, lists, downloads of the logs, settings and updates.

It also works with **no WiFi at all**: choose "No WiFi, just listen" in setup.

## A virtual pet that grows up with you

![Virtual pet care on the ESP32: home screen, care menu, food, bath, outfits, feelings, battle game and growing up](docs/care.png)

![The four stages of the cat: kitten, young cat, grown cat and legend](docs/cat-stages.png)

![The four stages of the dog: puppy, young dog, grown dog and legend](docs/dog-stages.png)

- **Care:** food, wash, play, sleep and medicine. It has a character, a favourite toy and a food it can't stand. Poke or stroke its ears, nose, tummy and paws.
- **Games:** bug hunt, battle, copy me, pounce and lucky box, plus missions and training.
- **Talk:** tell it how you feel, and it answers with a question back and small advice, in words for a child, a teenager or an adult. Also calm breathing, jokes and safety tips.
- **Guarding comes first.** An alert always covers the game. Only when a pet has been left alone for well over a week does it stop showing alerts until it is looked after. Everything is still logged, and **Always guard** in the settings switches that off.
- **Sound** with a small speaker: all sounds, alerts only, or silent. No background music.

### 100 outfits and 52 places

![100 outfits for the virtual pet cat, from ninja, pirate and astronaut to frog onesie and phoenix wings](docs/cat-outfits.png)

![52 animated places: cyberpunk city, Caribbean beach, underwater, graveyard, boba cafe, retro arcade, London rooftop and more](docs/cat-places.png)

<details>
<summary><b>The same for the dogs</b></summary>

![100 outfits on 24 dog breeds](docs/dog-outfits.png)

![52 animated places with dogs](docs/dog-places.png)

</details>

## Play dates: up to four boards together

![Play dates between ESP32 boards over Bluetooth: cats and dogs share a den](docs/play-dates.png)

When two Sentries are near each other, both ask whether you want a play date. Up to four share a den, with ready-made messages, dances, battles, bug hunts, signal races, and hide and seek with the real boards.

There is no typed chat. Outside a play date a Sentry only says that another one is near: no name, no look, and a new number every quarter of an hour, so nobody can follow you by it.

## Which ESP32 boards it runs on

One program file fits all of these. It guesses the board, and setup lets you correct it.

| Screen | Boards | |
|---|---|---|
| 2.8" | **ESP32-2432S028R** with one micro USB port, and the version with USB-C and micro USB | Tried on real boards |
| 2.8" | Guition JC2432W328C | Not tried yet |
| 2.4" | ESP32-2432S024R, C | Not tried yet |
| 3.2" | ESP32-2432S032R, C | Not tried yet |
| 3.5" | ESP32-3248S035R, C | Not tried yet |

Boards without touch can guard, but you can't play on them. The 2.2" boards have no memory card, so they show a still picture. ESP32-S3 and ESP32-C5 boards are not supported.

**You also need** a microSD card: 2 GB is enough, **4 GB or more is recommended**. A small 8 ohm speaker for the SPEAK socket is optional.

## Install it on your CYD board

You need a computer with a card reader, a USB **data** cable, and Chrome or Edge. Choose the cat or the dog and get **all files of that release**. The two have different files with the same names, so don't mix them.

**1. The memory card**

Format it as FAT32, copy the six `.pak` files straight onto it, and put it in the board while that is unplugged. Never done this? Follow [Set up the SD card](#set-up-the-sd-card), step by step.

**2. The program**

1. Plug the board into the computer and open <https://espressif.github.io/esptool-js/>.
2. Set the baud rate to 460800, press **Connect** and pick the board. If it won't connect, hold BOOT while you press **Connect**.
3. Set the flash address to `0x0`, choose `mochiguard-sentry-cat.bin` or `mochiguard-sentry-dog.bin`, and press **Program**. This replaces whatever was on the board.
4. Press RST.

**3. Setup**

1. On your phone, join the WiFi called `MochiGuard-` plus four characters. The password is `mochiguard`.
2. A page opens by itself. If it doesn't, go to `http://4.3.2.1` with mobile data off.
3. Choose your board, a password and the WiFi to protect, or "No WiFi, just listen".

> **White screen after the first flash?** Some CYD boards do this, and nothing is broken. Go through setup on your phone and choose your board there. You can also press BOOT to try the next screen type.

Then tap your pet to look after it, and double tap the screen for the guard menu.

### Coming from MochiGuard 17, or changing between cat and dog

No computer is needed for the program. Double tap the screen, press **Settings, Portal**, join its WiFi, and choose the new `.bin` file under **Settings, Update**. Your settings and lists stay. Then put in the card with the files of that version.

## Set up the SD card

The microSD card holds all animations, outfits, places and words. It takes a few minutes, plus the time to copy about 1.8 GB. **Formatting erases everything on the card**, so save your photos or files from it first, and check that you picked the right drive.

**Which card?** Any microSD card of 2 GB or more. 4 GB or larger is recommended, and a 64 GB card works too. It has to be **FAT32**. Cards over 32 GB come as exFAT, which the board can't read, so those always need formatting.

### 1. Format the card as FAT32

<details open>
<summary><b>Windows, card up to 32 GB</b></summary>

1. Put the card in the computer, with an adapter or a USB card reader.
2. Open **File Explorer**, **This PC**. Right click the card and choose **Format**.
3. Under **File system** choose **FAT32**. Leave **Quick Format** ticked.
4. Press **Start**, then **OK**.

</details>

<details open>
<summary><b>Windows, card over 32 GB (64 GB, 128 GB and so on)</b></summary>

The usual Format window doesn't offer FAT32 for these. Use the free program [Rufus](https://rufus.ie):

1. Unplug other USB sticks and drives, so that you can't pick the wrong one. Start Rufus.
2. **Device:** your card. If it isn't in the list, open the advanced drive properties and tick **List USB Hard Drives**.
3. **Boot selection:** **Non bootable**.
4. **Partition scheme:** **MBR**.
5. **File system:** **Large FAT32**. **Cluster size:** **32 kilobytes**.
6. Press **Start**, then **OK**. When the bar says Ready, close Rufus.

</details>

<details>
<summary><b>Mac</b></summary>

1. Open **Disk Utility**. Choose **View, Show All Devices**, and click the card itself, not the name below it.
2. Press **Erase**. **Format:** **MS-DOS (FAT)**. **Scheme:** **Master Boot Record**.
3. Press **Erase**, then **Done**.

</details>

<details>
<summary><b>Linux</b></summary>

Use your disk program: one partition, MBR, type FAT. Or, with the card's partition in place of `sdX1`, and only after checking the name with `lsblk`: `sudo mkfs.vfat -F 32 /dev/sdX1`

</details>

### 2. Copy the six files

1. Download these from **one** release, the [CAT](https://github.com/R3V3RB-DS/MochiGuard-Sentry/releases/tag/cat-v1) or the [DOG](https://github.com/R3V3RB-DS/MochiGuard-Sentry/releases/tag/dog-v1). Never mix the two.
2. Copy them straight onto the card, **not into a folder**. It should look like this:

```
SD card
├── sentry.pak
├── sentry2.pak
├── sentry3.pak
├── sentry4.pak
├── guests.pak
└── words.pak
```

3. Check the names. If you downloaded a file twice, your browser may have called it `sentry (1).pak`: rename it to `sentry.pak`.
4. Wait until copying has finished, then **eject** the card before you pull it out.

The `.bin` file is the program. It goes onto the board, not on the card.

### 3. Put it in the board

Unplug the board, push the card into its slot until it stays in, and plug the board in again. The cat or dog starts to move after a few seconds.

### If the card isn't found

The board tells you what is wrong, and keeps guarding meanwhile. Tap the picture to let it look again.

| It says | What to do |
|---|---|
| **No memory card** | Take the card out and push it in again. If that doesn't help, it is most likely not FAT32: format it again as above. Then try another card. |
| **No sentry.pak** | The files are in a folder, or have another name. Move them out and check the names. |
| **Card trouble** | A file arrived damaged. Copy the files again and eject the card before pulling it out. |
| **Card too full** | The files lie in too many pieces. Format the card and copy them again. |
| **Old card files** | They belong to the other animal or an older build. Delete all `.pak` files and copy those of your version. |

**Changing between cat and dog later?** Delete all `.pak` files from the card before you copy the new ones. The logs and the diary can stay.

## What it can't do

- **Stop a deauth attack** or throw someone off your WiFi. Only your router can. WPA3 or Protected Management Frames is the real defence.
- **Hear 5 or 6 GHz WiFi.** The ESP32 only has 2.4 GHz and Bluetooth.
- **Find every hidden camera or bug.** Wired cameras, cameras that record to a card, GPS trackers that use the phone network and skimmers without Bluetooth make no signal it can hear.
- **See everything.** It has one radio, so a very short attack can be missed. Port scans are only seen when they are aimed at the board.
- **Understand speech or call for help.** The pet is a toy.

**Not proven on a real board yet:** attacks on your own WiFi, skimmer alerts, updating over home WiFi, and every board not marked above. These were only tested on a computer, with over 75,000 automatic checks for each version.

## Children and privacy

- Nothing is sent to anyone. No account, no ads, no chat with strangers.
- The **diary of feelings** is off until you switch it on in setup. It is a file on the memory card that a parent can read, and the pet says so before it starts. It is never sent anywhere.
- A child who chooses that they are **not safe** is never written down, and gets the numbers of people who can help (in the UK).
- Your WiFi password is stored on the board without encryption, so erase it before giving it away: hold BOOT for 8 seconds.

## Questions and answers

**Can an ESP32 detect a WiFi deauth attack?**
Yes. Deauth messages can be heard by any 2.4 GHz radio near by. MochiGuard Sentry tells a burst of forged ones from the normal ones a router sends.

**Can it find a hidden AirTag?**
It hears AirTags and other Bluetooth tags near you, says when one stays with you away from its owner, and helps you walk to it by signal strength. A tag only speaks every few seconds, so go slowly.

**Can it detect a Flipper Zero?**
Yes, while its Bluetooth is on, when it spams pop-ups, or when it poses as a keyboard. Not on a USB cable or when it only listens.

**Is this an ESP32 Marauder or a hacking tool?**
No. It is the other side: blue team, defence only. It can recognise some of those tools, and it has no attacks in it.

**Do I need WiFi or the internet?**
No. Without WiFi it still finds trackers, cameras, Bluetooth attacks and attacks on networks around you.

**Does it work without the memory card?**
It guards just the same and shows a still picture. The animations, most words and the card log need the card. Pulling the card out never stops an alert.

**How do I tell it a device is mine?**
Press Allow on the alert. It stays quiet about that device from then on.

**Is there a version without a memory card?**
Yes: [MochiGuard](https://github.com/R3V3RB-DS/MochiGuard), with anime heroes instead of a pet.

## Build it yourself

- The program: [PlatformIO](https://platformio.org), or `firmware/tools/build.py OUT`. Add `-DSENTRY_DOG=1` for the dog.
- Tests: `firmware/tools/test.sh`. The whole program on a computer, with a script of taps and attacks: `firmware/tools/host.sh`.
- The card files: `art/yoru/v1/run.sh CLIPS 3`, then `recode PACKED CLIPS/*.clip` and `node art/yoru/v1/pack.js PACKED OUT`. The dog version: see [CLAUDE.md](CLAUDE.md).
- The pictures on this page: `art/yoru/v1/posters.js` and `firmware/tools/screens.py`.

What changed in each build is in the [change log](CHANGELOG.md). All cats, dogs, outfits, places and sounds are original work, made for this project.

## Licence

MochiGuard Sentry is free to use, change and share under the [MIT License](LICENSE). Fonts, icons, libraries and lists by others keep their own licences: see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

AirTag, SmartTag, Tile, Flipper Zero and other names belong to their owners. This project is not connected with any of them.

Only use it on networks that are yours or that you may check.
