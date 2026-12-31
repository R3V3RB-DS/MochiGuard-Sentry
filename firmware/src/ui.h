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

// The colours of the theme for every screen: background, card, raised card, main colour, second colour.
void paint(const uint16_t colours[5]);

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
  bool guarding;        // false while a neglected cat refuses
  const char* name;     // the cat's
};
// full draws everything. Without it the numbers are refreshed in place, which doesn't flicker.
void home(Gfx& g, const Home& v, bool full);
// The counter at a point: 0 hackers, 1 trackers, 2 cameras, 3 devices on your WiFi, 4 Bluetooth, 5 networks, or -1. joined: not in no-WiFi mode.
int homeTile(Gfx& g, bool joined, int x, int y);
void splash(Gfx& g, const art::Look& l, int version);
// Where Yoru's picture goes, and which of its rows are shown.
void homePicture(Gfx& g, int& x, int& y, int& crop, int& rows, bool& small);
// A rounded box on top of the picture, in its own 240 by 252. The animation leaves it alone, see player::hole.
struct Box { int16_t x = 0, y = 0, w = 0, h = 0, r = 0; };
Box bubbleBox(Gfx& g, const char* text, bool low);    // what the cat says
void bubble(Gfx& g, const Box& b, const char* text);
Box captionBox(bool line, bool low);                  // a heading, with or without a line under it, and a bar when percent is not -1
void caption(Gfx& g, const Box& b, const char* head, const char* line, uint32_t colour, int percent);
Box needsBox();
void needs(Gfx& g, const Box& b, const int of10[4]);
void score(Gfx& g, const Box& b, const char* left, const char* right, int hearts, int otherHearts, int most, const char* line);
// The buttons where the home screen has its counters.
struct Knob { type::Icon icon; const char* label; bool hot = false, off = false, tall = false; };
void knobs(Gfx& g, const char* head, type::Icon icon, const Knob* k, int count, bool full);
int knobHit(Gfx& g, int count, int x, int y);
// The cat's own screens: the picture shrinks to 160 by 168 in the middle, with large buttons all around it. Draw everything again
// after a change. Around: the last button is a small one in the corner, the others are shared between two sides. Pick: the buttons
// are use, next, previous, perhaps random, and back.
// Talk: words along the top, the picture under them, and up to six answers. The last button closes it.
// Den: words along the top, cats at their full size below them, and up to six large buttons. On small screens held sideways the picture is small.
enum class Frame : uint8_t { None, Around, Pick, Talk, Den };
void frame(Frame f);
void frameNeeds(Gfx& g, const int of10[4], int growth);  // for Around: growth is percent, or -1 for fully grown
void frameCaption(Gfx& g, const char* head, const char* line, uint32_t colour);  // for Pick

void frameTalk(Gfx& g, const char* text, bool picture);  // for Talk and Den. picture: there is one, or else a sign of a cat goes there
void frameNote(Gfx& g, const char* head, const char* line, uint32_t colour, int percent, bool onlyBar, bool picture);  // for Den, when nobody says anything

void homeNoCard(Gfx& g, const art::Look& l, const char* what, const char* todo);

void alert(Gfx& g, const mc::Alert& a, const char* name, art::Look look);
void message(Gfx& g, const char* title, const char* body, uint32_t colour);

enum class Sign : uint8_t { None, OnIt, There, Quiet, NoPlace };  // covers the picture. Quiet asks if it should lead back
struct Hunt {
  const char* name;
  int rssi;           // smoothed, 0 = not heard yet
  int step, percent;  // how close, see core/warmth.h
  Sign sign;
  int trend;          // -1 colder, 0 steady, 1 warmer
  int silentSec;      // -1: nothing heard since the hunt began
  int before;         // seconds between the last time it was heard and the start of the hunt, 0 = unknown
  const int8_t* trail;  // percent once a second, oldest first, 0 = not heard
  int trailLen;
  bool onWifi;        // follows a device on your WiFi
  bool eyes;          // with the cat's eyes, for a grown cat
  bool moved;         // it took another address during the hunt
  int hunting;        // seconds since the hunt began
  bool tag = false;      // speaks only now and then
  bool leading = false;  // percent is how much this place is like the one where it was heard, below 0 for no telling
  bool offer = false;    // a button to be led back
  int spot = 0;          // see Warmth
};
void hunt(Gfx& g, const Hunt& v, bool full);
int huntHit(Gfx& g, int x, int y);  // 0: left button, 1: right button, -1: elsewhere

// The menu a double tap opens.
enum class Tone : uint8_t { Plain, Good, Look, Bad };  // the colour of what is on the right
struct MenuRow { char left[40]; char right[24]; char under[48]; type::Icon icon = type::Icon::None; Tone tone = Tone::Plain; uint32_t hue = 0; int8_t bar = -1; };  // hue: colour of the icon, 0 for the usual one. bar: percent, or -1
// Up to eleven buttons under a heading. The icons come from the labels. Returns the button at a point, -1 for none, or -2 for Close at the top.
void menu(Gfx& g, const char* head, const char* note, const char* const* labels, int count);
int menuHit(Gfx& g, int count, int x, int y);
// A page of rows with Back and More at the bottom.
int listRows(Gfx& g);  // rows that fit
void list(Gfx& g, const char* head, const MenuRow* rows, int count, const char* empty, const char* right, int page = 1, int pages = 1, const char* action = nullptr, bool full = true);
enum class ListHit { None, Back, More, Row, Action };
ListHit listHit(Gfx& g, int x, int y, int& row, const char* action = nullptr);  // action: the small button at the top, if there is one

bool homeHeroHit(Gfx& g, int x, int y);
// The mini game. Only what changed is drawn. flash: the box just tapped or -1, and whether that was right.
void game(Gfx& g, const mc::Game& v, uint32_t now, int flash, bool good, bool full);
int gameHit(Gfx& g, int x, int y);  // a box, -1 for none, -2 for Stop

// Bars with a line of advice under them. upright: standing side by side, otherwise lying one under the other.
struct Bar { const char* label; int value; uint32_t colour; };
void bars(Gfx& g, const char* head, type::Icon icon, const Bar* b, int count, bool upright, const char* note, bool full);

// One page of a lesson, with Back and Next at the bottom.
void lesson(Gfx& g, const char* title, const char* part, const char* text, int page, int pages, const char* next);
void quiz(Gfx& g, const char* head, const char* question, const char* const answers[3]);
int quizHit(Gfx& g, int x, int y);  // -2 for Close

// A full sweep under way. full draws everything, otherwise only the bar.
void sweeping(Gfx& g, const char* const* steps, int count, int at, int percent, const art::Look& look, bool full);

struct Blip { float angle; int8_t rssi; uint8_t group; uint8_t calm; uint8_t pad; };  // calm: a tracker with its owner
// beam turns the sweeping line. full draws the page, otherwise only the dial, so it doesn't flicker.
void radar(Gfx& g, const Blip* b, int count, const char* const* names, const uint32_t* colours, int groups, float beam, bool full);
// The device drawn near a point, or -1. Trackers and the like come before ordinary devices.
int radarHit(Gfx& g, const Blip* b, int count, int x, int y);
void radarDone();  // gives back the memory

}  // namespace ui
