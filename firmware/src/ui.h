// Draws every MochiGuard screen. Works on any LovyanGFX surface, so the same code
// makes the preview pictures in docs/ (see tools/preview.sh).
#pragma once
#include <LovyanGFX.hpp>

#include "core/alerts.h"
#include "core/game.h"
#include "core/team.h"
#include "hero_art.h"
#include "type.h"

namespace ui {

using Gfx = lgfx::LGFXBase;

struct Button { mc::Action action; const char* label; int x, y, w, h; };
// Lays out the buttons for an alert. Returns how many.
int alertButtons(int w, int h, const mc::Event& e, Button out[4]);
void pressAlert(Gfx& g, const Button& b);  // lights up for a moment. The other buttons do that by themselves when hit

void connect(Gfx& g, const char* apName, const char* apKey, bool firstRun, const char* note);

// How to install an update over the home WiFi. A phone that scans the picture gets the code filled in.
void updating(Gfx& g, const char* address, const char* code);

struct Home {
  const char* wifiName;
  const char* status;   // one line under the title
  bool wifiOk;
  mc::AlertCenter::Level level;
  int devices;          // -1 in no-WiFi mode
  int bluetooth;
  int networks;
  int trackers, cameras, hackers;
  art::Look look;
  const char* remark;   // what the hero says, or empty to show the last alert
  const char* last;     // last alert, or empty
};
// full draws everything. Without it the numbers are refreshed in place, which doesn't flicker.
void home(Gfx& g, const Home& v, bool full);
// The counter at a point: 0 hackers, 1 trackers, 2 cameras, 3 devices on your WiFi, 4 Bluetooth, 5 networks, or -1. joined: not in no-WiFi mode.
int homeTile(Gfx& g, bool joined, int x, int y);
void splash(Gfx& g, const art::Look& l, int version);
// Where Yoru's picture goes, and which of its rows are shown.
void homePicture(Gfx& g, int& x, int& y, int& crop, int& rows);
void homeTest(Gfx& g, const char* const text[4], const char* clip);
void homeNoCard(Gfx& g, const art::Look& l, const char* what, const char* todo);

void alert(Gfx& g, const mc::Alert& a, const char* name, art::Look look);
void message(Gfx& g, const char* title, const char* body, uint32_t colour);

struct Hunt {
  const char* name;
  int rssi;           // smoothed, 0 = not heard yet
  int trend;          // -1 colder, 0 steady, 1 warmer
  uint32_t silentSec;
  const int8_t* trail;  // signal once a second, oldest first, 0 = not heard. nullptr without the tracking tool
  int trailLen;
  bool onWifi;        // follows a device on your WiFi
};
void hunt(Gfx& g, const Hunt& v, bool full);

// The menu a double tap opens.
enum class Tone : uint8_t { Plain, Good, Look, Bad };  // the colour of what is on the right
struct MenuRow { char left[40]; char right[24]; char under[48]; type::Icon icon = type::Icon::None; Tone tone = Tone::Plain; };
// Up to ten buttons under a heading. The icons come from the labels. Returns the button at a point, or -1.
void menu(Gfx& g, const char* head, const char* note, const char* const* labels, int count);
int menuHit(Gfx& g, int count, int x, int y);
// A page of rows with Back and More at the bottom.
int listRows(Gfx& g);  // rows that fit
void list(Gfx& g, const char* head, const MenuRow* rows, int count, const char* empty, const char* right, int page = 1, int pages = 1, const char* action = nullptr);
enum class ListHit { None, Back, More, Row, Action };
ListHit listHit(Gfx& g, int x, int y, int& row, const char* action = nullptr);  // action: the small button at the top, if there is one

struct HeroCard {
  const char* head; const char* remark; art::Look look;
  int percent; uint32_t points, next;
  const char* unlock;   // the next thing to unlock, or empty
  int skill[int(mc::Skill::Count)], best;  // best: the hero's own skill, -1 for none
  const char* foot;     // the button on the right
  bool star;            // something is waiting there
};
void heroCard(Gfx& g, const HeroCard& c);
// One moment of an evolution, 0 to kGrowSteps - 1.
static constexpr int kGrowSteps = 9;
void growing(Gfx& g, const art::Look& from, const art::Look& to, int step);
// Three or four heroes or powers to pick from. back adds a Back button.
struct PickCard { art::Look look; char name[24]; char tag[24]; bool on; };
void pick(Gfx& g, const char* head, const PickCard* cards, int count, bool back);
int pickHit(Gfx& g, int count, bool back, int x, int y);  // the card at a point, -1 for none, -2 for Back

// Time with the hero. beat counts the moments of a reaction, -1 when nothing is going on.
struct Room { art::Look look; const char* says; int beat; type::Icon with; };
static constexpr int kBeats = 10;
void room(Gfx& g, const Room& v, bool full);
enum class RoomHit { None, Hero, Treat, HighFive, Play, Back };
RoomHit roomHit(Gfx& g, int x, int y);
bool homeHeroHit(Gfx& g, int x, int y);
// The mini game. Only what changed is drawn. flash: the box just tapped or -1, and whether that was right.
void game(Gfx& g, const mc::Game& v, uint32_t now, int flash, bool good, bool full);
int gameHit(Gfx& g, int x, int y);  // a box, -1 for none, -2 for Stop

// Bars with a line of advice under them. upright: standing side by side, otherwise lying one under the other.
struct Bar { const char* label; int value; uint32_t colour; };
void bars(Gfx& g, const char* head, type::Icon icon, const Bar* b, int count, bool upright, const char* note, bool full);

// One page of a lesson, with Back and Next at the bottom.
void lesson(Gfx& g, const char* title, const char* part, const char* text, int page, int pages, const char* next);
void quiz(Gfx& g, const char* question, const char* const answers[3]);
int quizHit(Gfx& g, int x, int y);

// A full sweep under way. full draws everything, otherwise only the bar.
void sweeping(Gfx& g, const char* const* steps, int count, int at, int percent, const art::Look& look, bool full);

struct Blip { float angle; int8_t rssi; uint8_t group; uint8_t calm; uint8_t pad; };  // calm: a tracker with its owner
// beam turns the sweeping line. full draws the page, otherwise only the dial, so it doesn't flicker.
void radar(Gfx& g, const Blip* b, int count, const char* const* names, const uint32_t* colours, int groups, float beam, bool full);
// The device drawn near a point, or -1. Trackers and the like come before ordinary devices.
int radarHit(Gfx& g, const Blip* b, int count, int x, int y);
void radarDone();  // gives back the memory

}  // namespace ui
