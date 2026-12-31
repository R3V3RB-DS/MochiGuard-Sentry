// Everything the cat does: how it feels, what it says, its care, its clothes and places, its games, and the scenes that play when
// something happens. It draws on the home screen only. Detection and alerts never wait for it.
#pragma once
#include "core/pet.h"
#include "core/types.h"
#include "ui.h"

namespace yoru {

enum class Scr : uint8_t { Home, Care, Food, Toys, Style, Cats, Fits, Themes, Names, Train, Dex, Duel, Copy, Pounce, Boxes, Friends, Talk };
extern mc::Pet pet;

void begin();                    // after the settings were read
void tick(uint32_t now);         // time goes by for it, whatever is on the screen
void enter(Scr s);
void about();                    // Talk, starting with whatever it doesn't know yet: the age group and the diary
Scr at();
ui::Frame around();              // its own screens have a smaller picture with buttons around it
bool busy();                     // a scene is playing, which a tap ends
void draw(bool full);            // the buttons beside the picture. The home screen has counters there instead, see main.cpp
void frame(uint32_t now);        // moves the picture on. Call it as often as possible while it is on screen
void away();                     // something else is on the screen now
// A tap on one of its own screens, or one that ends a scene. False when it means nothing here, so the home screen may use it.
bool tap(int x, int y);
bool onCat(int x, int y);        // whether a tap landed on the cat itself, rather than beside it
void stroke();
void rub(int x, int y);          // a finger strokes over the screen
bool answer();                   // the cat had asked for something, and this tap is the answer
void here();                     // someone touched the board. After a long time away the cat says what happened
void attackSeen();               // counted for that
bool wantsPlay();                // Play was pressed beside the cat, or left its toys: open the Play menu. True once
void say(const char* text, uint32_t ms = 6000);
void drive(bool on);             // it sits in the car, whatever place was chosen
void paint();                    // gives every screen the colours of the theme

// Things that happened.
void caught(const mc::Mac& m);   // a hunt ended right beside it
void fought(mc::Threat t);       // an attack was dealt with
void found(int kind, int total); // something new nearby, 0 to 4 as in mc::Find: a tracker, a camera, a Flipper, a skimmer, a gadget
void offline(bool lost);
int foeOf(mc::Threat t);
const char* foeLine(int foe);
int wears();                     // the outfit it has on, which can be its own choice
void sleepNow(bool on);
void save();
void did(mc::Mission m);         // one of the daily jobs, done elsewhere
bool stale();                    // the buttons or counters have to be drawn again
void friendMet(uint32_t id, int name);
}  // namespace yoru
