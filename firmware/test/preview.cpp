// Draws the real screens into PNG files. See tools/preview.sh
#include "../src/core/words.h"
#include "../src/core/name.h"
#include <LovyanGFX.hpp>
#include <cstdlib>
#include <string>

#include "../src/core/firmware_file.h"
#include "../src/ui.h"
#include "../src/core/art.h"
#include "../src/core/stage.h"
#include <memory>
#include <vector>

using namespace mc;

static void save(LGFX_Sprite& s, const std::string& path) {
  size_t len = 0;
  void* png = s.createPng(&len, 0, 0, s.width(), s.height());
  FILE* f = fopen(path.c_str(), "wb");
  if (!png || !f) { printf("could not write %s\n", path.c_str()); exit(1); }
  fwrite(png, 1, len, f);
  fclose(f);
  free(png);
}

static Alert make(Threat t, Source s, const char* detail, int8_t rssi, uint8_t ch) {
  const uint8_t m[6] = {0x02, 0x4F, 0x1A, 0x9C, 0x33, 0x7E};
  Alert a;
  a.ev.threat = t; a.ev.source = s; a.ev.mac = Mac(m); a.ev.rssi = rssi; a.ev.channel = ch;
  snprintf(a.ev.detail, sizeof(a.ev.detail), "%s", detail);
  return a;
}

// The cat, from a real card file, as the board puts it on the screen.
struct File : Pack::Source { FILE* f = nullptr; bool read(uint32_t at, void* to, int n) override { return !fseek(f, long(at) * 512, SEEK_SET) && fread(to, 1, size_t(n) * 512, f) > 0; } };
static File file;
static Pack pack;
struct Bit { uint32_t id; int coat, picture, dx, dy; bool flip; };
struct Screen : Stage::Canvas { LGFX_Sprite* s; int x, y, crop; void line(int a, int b, int n, const uint16_t* p) override { s->pushImage(x + a, y + b - crop, n, 1, reinterpret_cast<const lgfx::rgb565_t*>(p)); } };
static void picture(LGFX_Sprite& s, std::vector<Bit> bits, std::vector<ui::Box> holes = {}) {
  if (!file.f) return;
  Stage st; Screen c; int rows; bool small; c.s = &s;
  ui::homePicture(s, c.x, c.y, c.crop, rows, small);
  st.small = small;
  std::vector<std::unique_ptr<Layer>> l; std::vector<std::unique_ptr<uint8_t[]>> mem;
  for (auto& b : bits) {
    uint32_t at = pack.find(b.id); if (!at) { printf("missing %x\n", b.id); continue; }
    mem.emplace_back(new uint8_t[1024]); l.emplace_back(new Layer(mem.back().get(), 2));
    if (!l.back()->open(file, at, b.coat, Tint(), b.picture)) continue;
    l.back()->put(b.dx, b.dy, b.flip); st.layer[l.size() - 1] = l.back().get();
  }
  for (size_t i = 0; i < holes.size() && i < 2; i++) st.hole[i] = {holes[i].x, holes[i].y, holes[i].w, holes[i].h, holes[i].r};
  st.from = c.crop; st.to = c.crop + rows; st.all(); st.begin();
  while (st.step(c) == Stage::Step::More) {}
}

static art::Look look(int stage, int hero, int power, int mood) { art::Look l; l.stage = stage; l.hero = Hero(hero ? hero : 1); l.power = Power(power); l.mood = Mood(mood); return l; }

int main(int argc, char** argv) {
  std::string out = argc > 1 ? argv[1] : ".";
  if (getenv("PACK") && (file.f = fopen(getenv("PACK"), "rb")) && !pack.open(file)) file.f = nullptr;
  struct Text : mc::Pack::Source { FILE* f = nullptr; bool read(uint32_t s, void* to, int n) override { memset(to, 0, size_t(n) * 512); return f && !fseek(f, long(s) * 512, SEEK_SET) && fread(to, 1, size_t(n) * 512, f) > 0; } };
  static Text text;
  if (getenv("WORDS") && (text.f = fopen(getenv("WORDS"), "rb"))) { fseek(text.f, 0, SEEK_END); mc::words::open(text, uint32_t(ftell(text.f) / 512)); }
  const int sizes[][2] = {{320, 240}, {240, 320}, {480, 320}};
  for (auto& z : sizes) {
    LGFX_Sprite s;
    s.setColorDepth(16);
    if (!s.createSprite(z[0], z[1])) return 1;
    std::string p = out + "/" + std::to_string(z[0]) + "x" + std::to_string(z[1]) + "-";
    using namespace mc::cast;
    auto k = [](int coat, int fit, int stage, Act a, int pic = 3, int dx = 0, int dy = 0, bool flip = false) { return Bit{mc::cast::cat(bare(a) ? 0 : fit, stage, a), coat, pic, dx, dy, flip}; };
    auto w = [](uint32_t id, int pic = 3, int dx = 0, int dy = 0) { return Bit{id, 0, pic, dx, dy, false}; };
    ui::paint(kTheme[0].colour);
    ui::Box b1 = ui::bubbleBox(s, "Skimmer? Not on my watch.", false);
    ui::home(s, {"HomeNetwork", "On channel 6", true, AlertCenter::Level::Calm, 24, 48, 26, 2, 1, 0, look(3, 1, 0, 0), true, "Marshmallow"}, true);
    picture(s, {w(place(0)), k(0, 1, 2, Act::Look)}, {b1}); ui::bubble(s, b1, "Skimmer? Not on my watch.");
    save(s, p + "home.png");
    ui::paint(kTheme[12].colour);
    ui::home(s, {"No-WiFi mode", "On every channel", true, AlertCenter::Level::Raised, -1, 11, 6, 0, 1, 2, look(1, 0, 0, 1), true, "Yoru"}, true);
    picture(s, {w(place(1)), k(0, 1, 3, Act::Happy), w(fx(Fx::Hearts, 2)), w(fx(Fx::SignFood, 0))});
    save(s, p + "nowifi.png");
    ui::homeNoCard(s, look(0, 1, 0, 0), "No memory card", "Put the card in, then tap here. I'm guarding without it."); save(s, p + "nocard.png");
      static const char* const t[4] = {"14.9 pics/s", "1012 KB/s", "Free 41K", "Low 32K"};
    { using type::Icon;
      ui::Knob care[] = {{Icon::Food, "Food", true}, {Icon::Shower, "Wash"}, {Icon::Paw, "Play"}, {Icon::Moon, "Sleep"}, {Icon::Syringe, "Heal", false, true}, {Icon::Shirt, "Style"}, {Icon::Back, "Back"}};
      ui::knobs(s, "Care", Icon::Heart, care, 7, true); const int of[4] = {3, 8, 6, 10}; auto nb = ui::needsBox(); auto bb = ui::bubbleBox(s, "Is it dinner time yet? I could eat a whole router.", true);
      picture(s, {w(set(Set::Bathroom)), k(0, 0, 2, Act::Bath, 9)}, {nb, bb}); ui::needs(s, nb, of); ui::bubble(s, bb, "Is it dinner time yet? I could eat a whole router."); save(s, p + "care.png");
      ui::Knob pick[] = {{Icon::Check, "Use it", true}, {Icon::Back, "Before"}, {Icon::Next, "Next"}, {Icon::Dice, "Random"}, {Icon::Back, "Back"}};
      ui::knobs(s, "Outfits", Icon::Shirt, pick, 5, true); auto cb = ui::captionBox(true, false); picture(s, {w(place(0)), k(0, 44, 2, Act::Idle, 2)}, {cb}); ui::caption(s, cb, "Street runner", "44 of 74", 0, -1); save(s, p + "outfit.png");
      ui::Knob fight[] = {{Icon::Wall, "Wall"}, {Icon::Bug, "Bug"}, {Icon::Trick, "Trick"}, {Icon::Close, "Stop"}};
      ui::knobs(s, "Battle", Icon::Swords, fight, 4, true); picture(s, {w(set(Set::Arena)), k(0, 1, 2, Act::Fight, 5, -50), w(fx(foe(0), 0), 4)}, {cb}); ui::score(s, cb, "Yoru", "Glitch bug", 3, 2, 3, "It looks angry"); save(s, p + "battle.png");
      picture(s, {w(set(Set::BurstGold)), k(0, 1, 2, Act::Cheer), w(fx(Fx::Confetti, 2))}, {cb}); ui::caption(s, cb, "Level up!", "WiFi scans are faster now", 0xF2AE45u, 60); save(s, p + "splashup.png");
      ui::knobs(s, "Friends", Icon::Friends, fight, 4, true); picture(s, {w(set(Set::Den)), k(3, 1, 0, Act::Idle, 5, -60, 20), k(5, 1, 1, Act::Look, 5), k(7, 1, 2, Act::Idle, 3, 60, 20)}); save(s, p + "den.png"); }
    ui::splash(s, look(3, 1, 0, 1), firmwareVersion()); save(s, p + "splash.png");
    { static const char* const go[] = {"Launch portal", "Close"}; ui::menu(s, "Open the portal?", "Use it on your phone to change anything.", go, 2); save(s, p + "launch.png"); }
    ui::connect(s, PRODUCT_NAME "-4F1A", PRODUCT_SETUP_PASSWORD, true, "Picture wrong? Press BOOT");
    save(s, p + "setup.png");
    ui::message(s, "I restarted", "Stopped at its hotspot: power dropped, try another cable or USB port. Code 400941dc loopTask", 0xE8A33Du);
    save(s, p + "restarted.png");
    ui::alert(s, make(Threat::Flipper, Source::Ble, "Bobbin", -52, 0), "", look(2, 0, 0, 0));
    save(s, p + "flipper.png");
    { static const char* const m[] = {"Hunt", "Trackers", "Nearby", "Radar", "Full sweep", "Log", "Tools", "Play", "Settings"};
      ui::menu(s, "Guard", "", m, 9); save(s, p + "menu.png");
      static const char* const m2[] = {"Talk", "Games", "Friends", "Style", "Training", "Missions", "Hackerdex", "Learn", "My cat", "Guard", "Settings"};
      ui::menu(s, "Play", "", m2, 11); save(s, p + "play.png");
      static const char* const m3[] = {"Portal", "Saved", "Sound", "Rotate", "Update", "Guarding", "Brightness", "Board", "Power off", "Back"};
      ui::menu(s, "Settings", "", m3, 10); save(s, p + "more.png");
      static const char* const m4[] = {"Bug hunt", "Battle", "Copy me", "Pounce", "Lucky box", "Friends", "Back"};
      ui::menu(s, "Games", "", m4, 7); save(s, p + "games.png");
      static const char* const off[] = {"Yes, power off", "No, stay on guard"};
      ui::menu(s, "Power off?", PRODUCT_NAME " cannot protect you while it is off.", off, 2); save(s, p + "power.png");
      ui::message(s, "Safe to unplug", "Everything is saved. You can unplug me or switch off the power now. If you leave me plugged in, I go to sleep. Press BOOT or RST to wake me.", 0x2FBF71u); save(s, p + "off.png");
      ui::MenuRow r[8]; for (auto& x : r) { snprintf(x.left, sizeof(x.left), "Bobbin"); x.icon = type::Icon::Saved; snprintf(x.right, sizeof(x.right), "Saved"); snprintf(x.under, sizeof(x.under), "5 min ago, visits: 3"); }
      ui::list(s, "Saved devices", r, ui::listRows(s), "", "More", 1, 4); save(s, p + "list.png"); }
    { static const char* const d[] = {"Hunt it", "Allow", "Learn", "Back"};
      ui::menu(s, "Flipper Pixelongname", "Flipper Zero nearby, 5 min ago. 80:E1:26:00:12:34", d, 4); save(s, p + "detail.png");
      ui::MenuRow r[8]; const char* n[] = {"Trackers", "Cameras", "Flipper Zeros", "Skimmer parts", "Suspicious gadgets", "Other Bluetooth", "WiFi networks"};
      const char* u[] = {"Near 4 min, alert at 10", "Nearest: GoPro camera", "Nearest: Flipper Bobbin", "None heard", "None heard", "Close by, plus 23 far", "Close by, plus 17 far"};
      for (int i = 0; i < 7; i++) { snprintf(r[i].left, 40, "%s", n[i]); snprintf(r[i].under, 48, "%s", u[i]); snprintf(r[i].right, 24, "%d", i == 3 || i == 4 ? 0 : i + 1); static const type::Icon ic[] = {type::Icon::Pin, type::Icon::Camera, type::Icon::Chip, type::Icon::CreditCard, type::Icon::Wrench, type::Icon::Bluetooth, type::Icon::Wifi}; r[i].icon = ic[i]; r[i].tone = i < 3 ? ui::Tone::Look : ui::Tone::Plain; }
      ui::list(s, "Nearby", r, std::min(7, ui::listRows(s)), "", ui::listRows(s) < 7 ? "More" : nullptr, 1, 2); save(s, p + "around.png");
      { ui::MenuRow q[8]; const char* n2[] = {"AirTag", "iPhone, iPad or Mac", "Kitchen speaker", "Android phone", "Bose headphones", "iPhone, iPad or Mac", "AirPods Pro", "Windows PC"}; const char* u2[] = {"Close, here 4 min", "Very close, here 31 min", "Close, here 60 min, Sonos speaker", "Close, tap to see all", "Close, heard 30 s ago", "Far, tap to see all", "Far, here 8 min", "Far, just arrived"};
        for (int i = 0; i < 8; i++) { snprintf(q[i].left, 40, "%s", n2[i]); snprintf(q[i].under, 48, "%s", u2[i]); q[i].right[0] = 0; q[i].icon = i ? type::Icon::Bluetooth : type::Icon::Pin; if (i == 1) { snprintf(q[i].right, 24, "Safe"); q[i].tone = ui::Tone::Good; } if (i == 3 || i == 5) snprintf(q[i].right, 24, i == 3 ? "4" : "9"); }
        ui::list(s, "Bluetooth", q, ui::listRows(s), "", "More", 1, 4); save(s, p + "bluetooth.png");
        const char* n3[] = {"Your router (TP-Link)", "Kitchen-iPad", "Sonos device", "Phone or laptop, private", "Hikvision camera", "Pixel-8", "LG device", "HP device"}; const char* u3[] = {"192.168.1.1", "192.168.1.12", "192.168.1.15", "192.168.1.20", "192.168.1.33", "192.168.1.40, quiet for 12 min", "192.168.1.41", "192.168.1.52"};
        for (int i = 0; i < 8; i++) { snprintf(q[i].left, 40, "%s", n3[i]); snprintf(q[i].under, 48, "%s", u3[i]); q[i].right[0] = 0; q[i].tone = ui::Tone::Plain; q[i].icon = type::Icon::Router; }
        ui::list(s, "On your WiFi", q, ui::listRows(s), "", "More", 1, 4); save(s, p + "onwifi.png"); }
      { ui::MenuRow q[4]; const char* n4[] = {"WiFi attack nearby", "Payload", "Flipper Bobbin", "Porkchop"}; const char* u4[] = {"Attack, 3 min ago", "Very close, acts as a keyboard", "Close, here 12 min, Flipper Zero", "Close, channel 6"}; const type::Icon i4[] = {type::Icon::ShieldAlert, type::Icon::Wrench, type::Icon::Chip, type::Icon::Wrench};
        for (int i = 0; i < 4; i++) { snprintf(q[i].left, 40, "%s", n4[i]); snprintf(q[i].under, 48, "%s", u4[i]); q[i].right[0] = 0; q[i].icon = i4[i]; if (!i) q[i].tone = ui::Tone::Bad; } ui::list(s, "Hackers", q, 4, "", nullptr, 1, 1); save(s, p + "hackers.png"); }
static const char* const st[] = {"Baby Taro", "Toddler Boba", "Fox Scout", "Sky Squire", "Moon Ninja", "Solar Mage", "Eternal Storm Knight", "Eclipse, level 3"};
      const art::Look ls[] = {look(0, 1, 0, 0), look(1, 3, 0, 1), look(2, 2, 0, 4), look(3, 1, 0, 0), look(4, 2, 0, 1), look(5, 3, 1, 0), look(6, 1, 2, 0), look(6, 4, 0, 1)};
      { static const char* const n[] = {"Every WiFi channel", "Bluetooth, trackers, skimmers", "Your home network", "Adding it all up"}; ui::sweeping(s, n, 4, 1, 45, ls[2], true); save(s, p + "sweep.png");
        ui::MenuRow q[8]; const char* a[] = {"Cameras", "Your WiFi's locks", "Trackers", "Flipper Zeros", "Skimmer parts", "Suspicious gadgets", "Attacks"}; const char* b[] = {"1 found", "Tip", "OK", "OK", "OK", "OK", "OK"};
        for (int i = 0; i < 7; i++) { snprintf(q[i].left, 40, "%s", a[i]); snprintf(q[i].right, 24, "%s", b[i]); snprintf(q[i].under, 48, "%s", i == 0 ? "Tap to hunt" : i == 1 ? "One thing to fix, tap" : i == 6 ? "None during the sweep" : i == 2 ? "1 near, nothing odd" : "Nothing unusual"); static const type::Icon ic[] = {type::Icon::Camera, type::Icon::Router, type::Icon::Pin, type::Icon::Chip, type::Icon::CreditCard, type::Icon::Wrench, type::Icon::ShieldAlert}; q[i].icon = ic[i]; q[i].tone = i < 2 ? ui::Tone::Look : ui::Tone::Good; }
        { ui::MenuRow l[8]; const char* w[] = {"Flipper Zero nearby", "WiFi knock-off attack", "Tracker staying near you", "New device on your WiFi", "Possible camera", "Bluetooth pop-up flood", "Port scan", "Fake copy of your WiFi"};
          for (int i = 0; i < 8; i++) { snprintf(l[i].left, 40, "%s", w[i]); snprintf(l[i].under, 48, "%d min ago", i * 7 + 2); l[i].right[0] = 0; if (!i || i == 3) snprintf(l[i].right, 24, i ? "x2" : "x12"); bool red = i == 1 || i == 2 || i == 5 || i == 6 || i == 7; l[i].icon = red ? type::Icon::ShieldAlert : type::Icon::Info; l[i].tone = red ? ui::Tone::Bad : ui::Tone::Look; }
          ui::list(s, "Log", l, ui::listRows(s), "", "More", 1, 6, "Clear"); save(s, p + "log.png");
          static const char* const c[] = {"Log and devices", "Log only", "Keep all"}; ui::menu(s, "What to clear?", "Found devices count again from zero. Saved devices and points stay.", c, 3); save(s, p + "clearlog.png"); ui::list(s, "Log", l, 0, "Nothing has happened yet.", nullptr, 1, 0, "Clear"); save(s, p + "logempty.png"); }
        ui::list(s, "Worth a look", q, std::min(7, ui::listRows(s)), "", ui::listRows(s) < 7 ? "More" : nullptr, 1, 2); save(s, p + "results.png");
        ui::message(s, "Not yet", "Radar screen opens in 23 more points. Find new things or answer a question under Learn. ", 0xE8A33Du); save(s, p + "locked.png"); }
      {
        Game q; q.start(1000, 7); uint32_t t = 1000; int done = 0;
        for (; t < 14000; t += 50) { q.tick(t); if (t % 700 == 0) for (int i = 0; i < 9; i++) if (q.at(i) && q.at(i)->threat && done < 5) { q.tap(i, t); done++; break; } }
        ui::game(s, q, t, 4, true, true); save(s, p + "game.png");
        Game z; z.start(1000, 9); for (t = 1000; t < 30000 && z.running(); t += 50) { z.tick(t); int up = 0; for (int i = 0; i < 9; i++) up += z.at(i) != nullptr; if (up > 3) for (int i = 0; i < 9; i++) if (z.at(i) && z.at(i)->threat) { z.tap(i, t); break; } }
        ui::game(s, z, t, -1, true, true); save(s, p + "game2.png"); }
      ui::updating(s, "http://192.168.100.123", "48201937"); save(s, p + "update.png");
      { static const char* const m[] = {"Radar", "Channel map", "Bluetooth mix", "Badges", "Back"}; ui::menu(s, "Hero tools", "", m, 5); save(s, p + "tools.png");
        static const char* const n[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13"}; const int v[] = {5, 0, 1, 0, 0, 8, 1, 0, 2, 0, 3, 0, 1}; ui::Bar b[13]; for (int i = 0; i < 13; i++) b[i] = {n[i], v[i], i == 5 ? 0xFFC93Cu : i % 5 == 0 ? 0x4FD3C4u : 0x3E7C86u};
        ui::bars(s, "Channel map", type::Icon::Wifi, b, 13, true, "You are on channel 6. Channel 11 is quieter: you can change it in your router.", true); save(s, p + "channels.png");
        ui::Bar q[5] = {{"Right beside you", 2, 0xFF6B5Eu}, {"In the room", 9, 0xFFC93Cu}, {"Further away", 14, 0x4FD3C4u}, {"Here over 30 minutes", 6, 0x7DB4FFu}, {"Won't say what it is", 11, 0xE06BFFu}};
        ui::bars(s, "Bluetooth mix", type::Icon::Bluetooth, q, 5, false, "Most gadgets hide their name for privacy. Look for one that stays close for hours.", true); save(s, p + "mix.png"); }
      { const Lesson& n = lesson(Topic::EvilTwin); static LessonText l; l.load(Topic::EvilTwin); ui::lesson(s, n.title, kPartNames[0], l.part[0], 1, 4, "Next"); save(s, p + "lesson.png"); ui::quiz(s, "Quiz time!", l.question, l.answer); save(s, p + "quiz.png"); }
      { const Lesson& n = lesson(Topic::Trackers); static LessonText l; l.load(Topic::Trackers); ui::lesson(s, n.title, kPartNames[3], l.part[3], 4, 4, "Quiz"); save(s, p + "lesson4.png"); }
      { ui::Blip b[40]; for (int i = 0; i < 40; i++) b[i] = {float(i) * 1.7f, int8_t(-45 - (i * 13) % 50), uint8_t(i < 6 ? i : 5 + (i & 1)), uint8_t(i == 0), 0};
        static const uint32_t c[] = {0xFF5A4Au, 0xFFC93Cu, 0xFF8A1Eu, 0xFF6FCFu, 0xE06BFFu, 0x4FC3FFu, 0x6F958Eu}; static const char* const n[] = {"Trackers", "Cameras", "Flippers", "Skimmers", "Suspicious", "Bluetooth", "WiFi"};
        ui::radar(s, b, 40, n, c, 7, 5.6f, true); ui::radarDone(); save(s, p + "radar.png"); } }
    ui::connect(s, PRODUCT_NAME "-4F1A", "kx7mpt4hqz", false, "Tap to close");
    save(s, p + "controls.png");
    ui::alert(s, make(Threat::Deauth, Source::Wifi, "28 forged disconnects in 5 seconds", -52, 6), "", look(2, 0, 0, 0));
    save(s, p + "deauth.png");
    ui::alert(s, make(Threat::PortScan, Source::Lan, "192.168.1.57 tried 8 ports in a minute", 0, 0), "", look(2, 0, 0, 0));
    save(s, p + "portscan.png");
    ui::alert(s, make(Threat::FakeKeyboard, Source::Ble, "Flipper posing as keyboard \"Control Bobbin\"", -52, 0), "", look(2, 0, 0, 0)); save(s, p + "keyboard.png");
    ui::alert(s, make(Threat::PairingMode, Source::Classic, "Pixel 8 is open for pairing", -61, 0), "", look(2, 0, 0, 0)); save(s, p + "pairing.png");
    ui::alert(s, make(Threat::FakeHotspot, Source::Wifi, "Copies \"TheSmiths\" without its password", -61, 1), "", look(2, 0, 0, 0)); save(s, p + "hotspot.png");
    ui::alert(s, make(Threat::Tracker, Source::Ble, "AirTag, near for 10 minutes", -61, 0), "", look(2, 0, 0, 0));
    save(s, p + "tracker.png");
    ui::alert(s, make(Threat::EvilTwin, Source::Wifi, "Uses your WiFi name with no password", -48, 1), "HomeNetwork", look(2, 0, 0, 0));
    save(s, p + "eviltwin.png");
    static const int8_t none[60] = {0};
    ui::hunt(s, {"AirTag", -54, 4, 72, ui::Sign::None, 1, 0, 0, none, 60, false, false, false, 9}, true);
    save(s, p + "hunt.png");
    { int8_t t[60]; for (int i = 0; i < 60; i++) t[i] = int8_t(i < 6 ? 0 : 5 + i + (i * 7) % 15); ui::hunt(s, {"AirTag", -54, 4, 72, ui::Sign::None, 1, 0, 0, t, 60, false, true, false, 9}, true); save(s, p + "trail.png"); }
    ui::message(s, "Blocked", PRODUCT_NAME " now ignores everything this device sends. To take it off your WiFi, block it in your router too.", 0x2FBF71u);
    save(s, p + "message.png");
  }
  return 0;
}
