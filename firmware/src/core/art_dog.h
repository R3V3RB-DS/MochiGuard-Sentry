// Made by DOG=1 art/yoru/v1/pack.js. The numbers of everything on the memory card, and what it is called.
#pragma once
// The dog version. Moves, things and outfits have the same numbers as in art.h.
#include <cstdint>

namespace mc {
namespace cast {

static constexpr uint32_t kArt = 0x36CF4BC;
static constexpr uint32_t kGuests = 0x47535431;  // the art number of every guests.pak
static constexpr int kDogs = 24;
static constexpr const char* kDog[kDogs] = {"Bulldog", "French bulldog", "Greyhound", "Doberman", "Shiba", "Husky", "Corgi", "Labrador", "Poodle", "Dalmatian", "Pug", "Dachshund", "German shepherd", "Border collie", "Golden retriever", "Cocker spaniel", "Beagle", "Chihuahua", "Yorkshire terrier", "Jack Russell", "Rottweiler", "Staffie", "Robot dog", "Cyber wolf"};
enum class Act : uint8_t { Idle, Look, Happy, Eat, Play, Cheer, Wave, Alert, Fight, Dizzy, Angry, Sad, Tired, Dance, Scan, Hunt, Sleep, Bath, Poorly, Jab, Dirty, Sulk, Yawn, Groom, Sneeze, Tumble, Roll, Chase, Pounce, Zoom, Peek, Knead, Blep, Hiccup, Shake, Stretch, Spin, Jump, Flip, Clap, Laugh, Cry, Shy, Love, Think, Idea, Snooze, Float, Kungfu, Rock, Salute, Bow, Scared, Sneak, Sniff, Bubble, Juggle, Magic, Facepalm, Pushup, Skate, Point, Shrug };
enum class Fx : uint8_t { Hearts, Healing, Stars, Notes, Zzz, Dizzystars, Slashes, Puffs, Waves, Qmarks, Bangs, Confetti, Sweat, FoodFish, FoodRamen, FoodSushi, FoodMilk, FoodCake, FoodBoba, FoodBurger, FoodMelon, FoodPizza, FoodDonut, ToyBall, ToyYarn, ToyMouse, ToyStar, ToyFishy, Butterfly, Cupfall, Laptop, Book, Gamepad, Box, Umbrella, Balloon, Camera, Guitar, Dumbbell, Magnify, Gem, Legend, SignFood, SignWash, SignPlay, SignIll, SignJab, SignAngry, SignZzz, SignHeart, SignBang, SignQ, SignStar, SignGift, SignWifi, SignNowifi, SignBt, SignCam, SignTag, SignHack, SignFriends, SignSad, SignMoon, SignSos, SignRoom, Sparkle, Coinflip, FoeBug, OutBug, FoeTwin, OutTwin, FoeKeys, OutKeys, FoeScissors, OutScissors, FoeSkimmer, OutSkimmer, FoeCamera, OutCamera, FoeFlood, OutFlood, FoeTracker, OutTracker, FoeOcto, OutOcto, FoeGotchi, OutGotchi, BrokeGuitar, BrokeWindow, BrokeGamepad, BrokeLaptop, BrokeBalloon, BrokeCamera, BrokeUmbrella, BrokeCup, BrokeYarn };
enum class Set : uint8_t { BurstGold, BurstBlue, BurstGreen, BurstViolet, BurstRed, Arena, Den, Bathroom, Clinic };

struct Coat { const char *name, *about; uint16_t fur, shine; };
static constexpr int kCoats = 24;  // the breeds
static constexpr Coat kCoat[kCoats] = {
    {"Bulldog", "Big heart, loud snore", 0xCC4A, 0xDC05},
    {"French bulldog", "Small, round and proud", 0x6BB1, 0xE505},
    {"Greyhound", "Fast. Blink and gone", 0x9D17, 0x8AFE},
    {"Doberman", "Sharp ears, soft heart", 0x2946, 0xEAA5},
    {"Shiba", "Fox face, clever mind", 0xECC7, 0x3BDF},
    {"Husky", "Talks back. Loves snow", 0x4B31, 0x1CFF},
    {"Corgi", "Short legs, big plans", 0xF509, 0x8A44},
    {"Labrador", "Your best friend, always", 0xF671, 0x8A65},
    {"Poodle", "Fancy and fearless", 0xFF5E, 0xC251},
    {"Dalmatian", "Counts its own spots", 0xFFDF, 0x2C7D},
    {"Pug", "Snorts when it laughs", 0xEE32, 0x69C4},
    {"Dachshund", "Long dog, longer naps", 0x8A46, 0xE505},
    {"German shepherd", "Born to guard", 0xBBC7, 0xDC44},
    {"Border collie", "Clever. Maybe too clever", 0x2126, 0x2CF1},
    {"Golden retriever", "Sunshine with a tail", 0xED49, 0x7A24},
    {"Cocker spaniel", "Ears like velvet", 0xC2A5, 0x8A43},
    {"Beagle", "Follows every smell", 0xDC49, 0x7A45},
    {"Chihuahua", "Tiny, but the boss", 0xE56F, 0x4944},
    {"Yorkshire terrier", "Hair goals, big bark", 0xCC49, 0x4964},
    {"Jack Russell", "Never, ever sits still", 0xFFFF, 0x59A4},
    {"Rottweiler", "Gentle giant", 0x2105, 0xBB23},
    {"Staffie", "All muscle, all cuddles", 0x5B51, 0x3CFA},
    {"Robot dog", "Runs on batteries", 0x8D17, 0x05DF},
    {"Cyber wolf", "Howls at the router", 0x18C7, 0xF8F1},
};

static constexpr int kFits = 102;  // 0 is no clothes at all, for sleep and the bath
static constexpr const char* kFit[kFits] = {"Nothing", "No outfit", "Thunder", "Shadow ninja", "Hacker", "Galaxy", "Ronin", "Boba barista", "Samurai", "Shrine guardian", "Astronaut", "Detective", "Dragon onesie", "Pirate", "Chef", "Superhero", "Robot suit", "Vampire", "King", "Doctor", "Police officer", "Firefighter", "Cowboy", "Viking", "Bumblebee", "Frog onesie", "Panda onesie", "Shark onesie", "Bunny onesie", "Unicorn onesie", "Chick onesie", "Angel", "Little devil", "Raincoat", "Sailor", "Secret agent", "Salmon sushi", "Strawberry", "Santa", "Pumpkin", "Mummy", "Skeleton", "Gardener", "Night pilot", "Street runner", "Neon DJ", "Street mech", "Hologram mask", "Neon visor", "Sun hat", "Diving mask", "Bat headband", "Cream cap", "Arcade headset", "Flower crown", "Lava horns", "Blossom clip", "Bobble hat", "Party hat", "Gamer headset", "Captain", "Pilot", "Sunglasses", "Biker helmet", "Cycle helmet", "Scout cap", "Conductor", "Cupcake", "Pharaoh", "Explorer", "Crown", "Champion band", "Rock star", "Code goggles", "Wizard", "Ribbon and bell", "Milk bib", "Woolly hat", "Dummy", "Cosy blanket", "Duckling", "Star pyjamas", "Hoodie and headphones", "Cap and tee", "School day", "Skater", "Rock band", "Match day", "Street bandana", "Gamer headset", "Denim jacket", "Golden headphones", "Silver headphones", "Golden sunglasses", "Silver sunglasses", "Superstar", "Crown of the moon", "Golden dragon armour", "Crystal wings", "Phoenix wings", "Cloak of the void", "Golden visor"};
// Which stages of the cat wear it, a bit each. Those with both 4 and 8 are drawn on the grown cat only.
static constexpr uint8_t kFitStage[kFits] = {15, 15, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};

// The five colours of a theme's screens: background, card, raised card, main colour, second colour.
struct Theme { const char *name, *line; uint16_t colour[5]; bool over; int8_t hat; };
static constexpr int kThemes = 52;
static constexpr Theme kTheme[kThemes] = {
    {"Cyberpunk", "Neon suits me.", {0x0844, 0x1088, 0x288C, 0x06DD, 0xF974}, true, 48},
    {"Caribbean", "Sun, sea, sausages.", {0x09C9, 0x0A6C, 0x1391, 0x5F19, 0xFC4B}, false, 49},
    {"Underwater", "Bubbles! Chase them!", {0x0127, 0x09AA, 0x0A6F, 0x3E9D, 0xFD8B}, true, 50},
    {"Graveyard", "Here lies a bug.", {0x10A3, 0x1906, 0x21A9, 0x5C4F, 0xABDF}, true, 51},
    {"Boba cafe", "Extra pearls, please.", {0x28A4, 0x4106, 0x5969, 0xFCD8, 0xFE2B}, false, 52},
    {"Retro arcade", "High score! Mine.", {0x0843, 0x10A7, 0x210B, 0x5F95, 0xFECD}, false, 53},
    {"Magic forest", "Shh. Fairies.", {0x08E3, 0x1185, 0x1A48, 0x5F15, 0xCCDF}, true, 54},
    {"Volcano", "Who turned up the heating?", {0x2042, 0x3883, 0x58E3, 0xFC47, 0xFECD}, true, 55},
    {"Spring", "Achoo! Petals!", {0x28C6, 0x4949, 0x69CD, 0xFCDA, 0x9F11}, true, 56},
    {"Autumn", "Leaves! Jump in!", {0x28A1, 0x4122, 0x69A3, 0xFD09, 0xFECD}, true, -1},
    {"Winter", "My paws are cold.", {0x10E7, 0x196A, 0x222F, 0x8EDF, 0x007F}, true, 57},
    {"New Year", "Happy New Year!", {0x0865, 0x10A9, 0x212F, 0xFECD, 0xFB78}, true, 58},
    {"Gamer bedroom", "One more round. Woof.", {0x0864, 0x18A8, 0x290D, 0xFA7B, 0x5F9F}, true, 59},
    {"Blossom night", "Pretty. Still guarding.", {0x1886, 0x28EA, 0x496E, 0xFC79, 0xFECD}, true, -1},
    {"On a boat", "Your captain is on deck.", {0x0928, 0x11CB, 0x1A8F, 0x5E9F, 0xFECD}, true, 60},
    {"On a plane", "Head out of the window? No?", {0x1128, 0x19AC, 0x2A50, 0x8E9F, 0xFD8B}, true, 61},
    {"Road trip", "Window down, ears out!", {0x18A6, 0x3109, 0x518D, 0xFCCB, 0x5F19}, true, 62},
    {"Motorbike", "Vroom. Obviously.", {0x1064, 0x28C6, 0x4129, 0xFAEB, 0xFECD}, true, 63},
    {"Bike ride", "Pedal faster, human.", {0x1183, 0x1A46, 0x2B48, 0xFECD, 0xFC77}, true, 64},
    {"Train journey", "Next stop, snacks.", {0x1944, 0x2A06, 0x3AE9, 0xFE2B, 0x8F16}, true, 66},
    {"Camping", "Where are the marshmallows?", {0x08E5, 0x1968, 0x222B, 0xFD8B, 0x8F16}, true, 65},
    {"Candy land", "Sugar. Lots of sugar.", {0x38C7, 0x594B, 0x79EF, 0xFC7A, 0x8F5F}, false, 67},
    {"Dino jungle", "Big lizard. Big bones.", {0x1123, 0x19E5, 0x2AC7, 0xAF0B, 0xFCCB}, false, 69},
    {"Dragon castle", "My castle. My rules.", {0x18C6, 0x2949, 0x41ED, 0xFD8B, 0x8DBF}, false, 70},
    {"Pyramids", "So much sand to dig.", {0x3101, 0x4983, 0x6A44, 0xFE2B, 0x4E9B}, true, 68},
    {"Football night", "Best goalie in the league.", {0x0943, 0x1205, 0x2307, 0x8FF1, 0xFECD}, true, 71},
    {"Rock stage", "Thank you, goodnight!", {0x1064, 0x20A8, 0x38EC, 0xFA75, 0xFECD}, true, 72},
    {"Server room", "I speak fluent beep.", {0x00A3, 0x0926, 0x09E9, 0x3FF5, 0x5E9F}, false, 73},
    {"Wizard library", "I read minds. And routers.", {0x1886, 0x28E9, 0x498E, 0xBC7F, 0xFECD}, true, 74},
    {"Night city", "My favourite window.", {0x1085, 0x20E9, 0x292C, 0x5F19, 0xFE2B}, false, -1},
    {"Space station", "New planet spotted!", {0x0864, 0x10E8, 0x216B, 0x5F1F, 0xFB73}, false, -1},
    {"Ninja dojo", "I sniff in silence.", {0x18A2, 0x3123, 0x51C5, 0xBC5F, 0xFECD}, false, -1},
    {"Christmas", "Is that one for me?", {0x1886, 0x28C9, 0x414D, 0xFB73, 0xFECD}, false, -1},
    {"Halloween", "Boo! Did I scare you?", {0x1063, 0x20A6, 0x390A, 0xFCA8, 0xBCDF}, false, -1},
    {"Thunderstorm", "I don't like thunder!", {0x10A6, 0x1909, 0x298D, 0x8DBF, 0xFF51}, false, -1},
    {"Moon base", "One small step for a dog.", {0x0863, 0x18E7, 0x298B, 0x8E9F, 0xFECD}, false, -1},
    {"London rooftop", "Mind the gap.", {0x1085, 0x1908, 0x298C, 0xFE2B, 0xFAED}, false, -1},
    {"Disco", "Watch these paws.", {0x1845, 0x2889, 0x410D, 0xFA7B, 0x5F9F}, false, -1},
    {"Ice cave", "My nose is frozen.", {0x08E7, 0x118A, 0x1A4F, 0x8F9F, 0xDE3F}, true, -1},
    {"Tree house", "No squirrels allowed.", {0x1121, 0x21C3, 0x32A5, 0x9F11, 0xFE2B}, false, -1},
    {"Sushi bar", "Just sniffing. Honest.", {0x2882, 0x40E3, 0x6164, 0xFC4B, 0x9F18}, false, -1},
    {"Rainy window", "Listen to that rain.", {0x10C5, 0x1948, 0x29EC, 0x8DBF, 0xFE2B}, false, -1},
    {"Hot-air balloons", "Up, up and a-woof.", {0x1929, 0x29AD, 0x3A71, 0xFCEB, 0x8E9F}, false, -1},
    {"Skate park", "Four paws, one board.", {0x18A6, 0x290A, 0x41AF, 0xFC47, 0x5F99}, false, -1},
    {"Farm", "Hello, sheep!", {0x1121, 0x21E3, 0x3AC5, 0xFECD, 0xFB4B}, false, -1},
    {"Deep space", "So many stars to nap on.", {0x1043, 0x2087, 0x38EB, 0xFC7C, 0x8F5F}, false, -1},
    {"Sky castle", "Do not look down.", {0x2109, 0x318D, 0x4A32, 0xFECD, 0xFCDA}, false, -1},
    {"Jungle waterfall", "Can I jump in?", {0x0924, 0x11C6, 0x22A9, 0x5F5A, 0xFD8B}, false, -1},
    {"Shrine at sunset", "Peace and quiet.", {0x2083, 0x38C5, 0x5948, 0xFB4B, 0xFECD}, true, -1},
    {"Fun fair", "One more go on the wheel!", {0x1066, 0x20CA, 0x396F, 0xFECD, 0xFAF1}, false, -1},
    {"Snowy cabin", "Wake me in spring.", {0x20A1, 0x3922, 0x59C4, 0xFCEB, 0x9EDF}, false, -1},
    {"Sunflower field", "So much to sniff!", {0x2922, 0x41C3, 0x62A4, 0xFEC7, 0x8E91}, false, -1},
};

static constexpr int kFoods = 10, kToys = 5, kFoes = 10;
static constexpr const char* kFood[kFoods] = {"Juicy bone", "Ramen", "Sausages", "Dog biscuits", "Birthday cake", "Bubble tea", "Burger", "Watermelon", "Pizza", "Doughnut"};
static constexpr const char* kToy[kToys] = {"Tennis ball", "Rope toy", "Squeaky bird", "Frisbee", "Good stick"};
static constexpr const char* kFoe[kFoes] = {"Glitch bug", "Copycat hotspot", "Sneaky keyboard", "Signal snipper", "Card snatcher", "Peeping camera", "Pop-up swarm", "Follower tag", "Door knocker", "Handshake thief"};

// A dog is two clips: the breed without clothes (sizes 0 to 2, a legend is as big as a grown dog), and on top of it what it wears.
constexpr uint32_t pup(int breed, int stage, Act a) { return 0x01000000u | uint32_t(breed) << 16 | uint32_t(stage > 2 ? 2 : stage) << 8 | uint32_t(a); }
// drawing: an outfit or the drawing of a collar. cut: clothes are there for slim dogs (0) and all others (1), see art/yoru/v1/dress.js.
constexpr uint32_t wear(int drawing, int stage, int cut, Act a) { return 0x07000000u | uint32_t(drawing) << 16 | uint32_t(cut << 2 | stage) << 8 | uint32_t(a); }
static constexpr uint8_t kCut[kDogs] = {1, 1, 0, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1};
static constexpr int8_t kDrop[kDogs][4] = {{3, 4, 5, 5}, {4, 6, 7, 7}, {-4, -6, -7, -7}, {-3, -4, -5, -5}, {0, 0, 0, 0}, {0, 0, 0, 0}, {6, 9, 10, 10}, {0, 0, 0, 0}, {-1, -1, -1, -1}, {0, 0, 0, 0}, {5, 7, 8, 8}, {6, 10, 11, 11}, {-2, -2, -3, -3}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {7, 10, 12, 12}, {4, 6, 7, 7}, {2, 3, 4, 4}, {-1, -1, -1, -1}, {1, 2, 2, 2}, {0, 0, 0, 0}, {-2, -2, -3, -3}};  // how far down its clothes go, for each stage
static constexpr int kBreedAt = 128;  // where the breeds start in the list of what a card file holds, after the outfits
// A cat on a play date, from guests.pak. Its coat is a palette of the clip. All outfits, size 0 or 1, those of a legend in size 3.
constexpr uint32_t guest(int, int, int fit, int size, Act a) { return 0x06000000u | uint32_t(fit) << 16 | uint32_t(size) << 8 | uint32_t(a); }
// Collars are the outfit numbers from kCollarAt on: one drawing for each kind, and its colours have a number each.
struct Collar { const char* name; uint8_t drawing, colour; };
static constexpr int kCollarAt = 112, kCollars = 14;
static constexpr Collar kCollar[kCollars] = {{"Red", 112, 0}, {"Blue", 112, 1}, {"Green", 112, 2}, {"Pink", 112, 3}, {"Purple", 112, 4}, {"Gold", 112, 5}, {"Orange", 112, 6}, {"Black", 112, 7}, {"Black spiked", 120, 0}, {"Red spiked", 120, 1}, {"Purple spiked", 120, 2}, {"Neon spiked", 120, 3}, {"White spiked", 120, 4}, {"Gold spiked", 120, 5}};
// What a visiting dog can be seen in. The others show as the one that looks most like it, or as its bandana (1).
static constexpr uint8_t kDogWear[] = {1, 59, 62, 70, 57, 13, 15};
constexpr uint32_t place(int theme) { return 0x02000000u | uint32_t(theme) << 8; }
constexpr uint32_t over(int theme) { return place(theme) | 1; }
constexpr uint32_t set(Set s) { return 0x03000000u | uint32_t(s) << 8; }
constexpr uint32_t fx(Fx f, int stage) { return 0x04000000u | uint32_t(f) << 8 | uint32_t(stage); }  // stage 0 for those that are not the cat's own
constexpr Fx food(int i) { return Fx(int(Fx::FoodFish) + i); }
constexpr Fx toy(int i) { return Fx(int(Fx::ToyBall) + i); }
constexpr Fx foe(int i) { return Fx(int(Fx::FoeBug) + 2 * i); }
constexpr Fx beaten(int i) { return Fx(int(foe(i)) + 1); }
constexpr bool bare(Act a) { return a >= Act::Sleep && a <= Act::Sneeze; }

}  // namespace cast
}  // namespace mc
