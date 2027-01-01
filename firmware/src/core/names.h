// The names a cat or a dog can have. Sentries only send the number of a name, so nobody can send words of their own. Add new ones at the end.
#pragma once
#include <cstdint>

#include "animal.h"

namespace mc {

static constexpr const char* const kNames[] = {
    "Yoru", "Luna", "Shadow", "Midnight", "Nova", "Comet", "Orion", "Eclipse", "Stardust", "Storm", "Star", "Sky",
    "Moonbeam", "Twilight", "Dusk", "Aurora", "Cosmo", "Galaxy", "Astro", "Jupiter", "Saturn", "Neptune", "Mars",
    "Meteor", "Thunder", "Bolt", "Cloud", "Raven", "Onyx", "Ember", "Smokey", "Felix", "Tiger", "Willow", "Misty",
    "Socks", "Whiskers", "Tigger", "Oscar", "Charlie", "Milo", "Leo", "Max", "Simba", "Jasper", "Ziggy", "Bella",
    "Daisy", "Poppy", "Rosie", "Lily", "Ruby", "Molly", "Millie", "Coco", "Cleo", "Chloe", "Lucky", "Patch", "Boots",
    "Mittens", "Tabby", "Ginger", "Marmalade", "Fluffy", "Fuzzy", "Velvet", "Silver", "Smudge", "Domino", "Bandit",
    "Scout", "Rascal", "Duchess", "Prince", "Miso", "Kiki", "Nori", "Tofu", "Sora", "Hana", "Kuro", "Yuki", "Haru",
    "Kumo", "Momo", "Suki", "Taro", "Ren", "Hoshi", "Tsuki", "Kaze", "Neko", "Tora", "Riku", "Aki", "Natsu", "Fuyu",
    "Sakura", "Kohaku", "Biscuit", "Pickle", "Boba", "Waffle", "Peanut", "Noodle", "Nacho", "Pepper", "Mimi",
    "Crumpet", "Muffin", "Cupcake", "Pancake", "Pudding", "Dumpling", "Ramen", "Sushi", "Mango", "Peaches", "Olive",
    "Truffle", "Toffee", "Fudge", "Caramel", "Honey", "Maple", "Nutmeg", "Cinnamon", "Basil", "Popcorn", "Pretzel",
    "Churro", "Taco", "Jellybean", "Marshmallow", "Pumpkin", "Chestnut", "Cocoa", "Latte", "Matcha", "Glitch",
    "Pixel", "Byte", "Cipher", "Ping", "Firewall", "Turbo", "Ghost", "Binary", "Cookie", "Kernel", "Router", "Proxy",
    "Widget", "Gizmo", "Laser", "Radar", "Sonar", "Cyber", "Vector", "Matrix", "Zero", "Echo", "Agent", "Sir Pounce",
    "Captain Toast", "Lord Fluff", "Agent Meow", "Chairman Paw", "Kevin", "Big Dave", "Professor Nap", "Beans",
    "Not A Dog", "Mr Business", "Doctor Purr", "Baron Biscuit", "Queen Zoomies", "Sergeant Sofa", "Chonk", "Steve",
    "Barry", "Brenda", "Potato", "Sausage", "Wobbles", "Spoon", "Gravy", "Lady Loaf", "Count Catula", "Tax Return",
    "Error 404", "The Boss", "Disco Nan", "Sir Naps", "Boop", "Clawdia",
};
static constexpr int kNameCount = int(sizeof(kNames) / sizeof(kNames[0]));
static_assert(kNameCount <= 250, "the number is sent in one byte");

// A dog that picks one of the cats' names goes by this one. Both versions know it, so a play date shows the right name.
struct DogName { uint8_t at; const char* name; };
static constexpr DogName kDogNames[] = {
    {0, "Hoshi"}, {31, "Fido"}, {32, "Bear"}, {36, "Duke"}, {37, "Rover"}, {43, "Buster"}, {44, "Major"}, {55, "Kita"}, {60, "Ace"}, {61, "Hunter"}, {63, "Sunny"},
    {66, "Bruiser"}, {76, "Bruno"}, {81, "Buddy"}, {86, "Tank"}, {89, "Shiro"}, {92, "Inu"}, {93, "Rex"}, {94, "Fang"}, {95, "Dash"}, {96, "Skye"}, {97, "Remy"},
    {108, "Fifi"}, {164, "Sir Fetch"}, {167, "Agent Woof"}, {173, "Not A Cat"}, {175, "Doctor Bark"}, {189, "Count Dogula"}, {196, "Barkley"}};
constexpr const char* petName(int n, bool dog) {
  n = n >= 0 && n < kNameCount ? n : 0;
  if (dog) for (const DogName& d : kDogNames) if (d.at == n) return d.name;
  return kNames[n];
}

}  // namespace mc
