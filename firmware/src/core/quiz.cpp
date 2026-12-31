#include "quiz.h"

namespace mc {

static constexpr Question kQuestions[] = {
  // Level 1
  {"Which password is hardest to guess?", {"Four random words", "P@ssw0rd!", "Your birthday"}, "Length beats funny symbols. Swapping a for @ is one of the first things guessing programs try."},
  {"What does the lock in a web browser tell you?", {"Messages are scrambled", "The site is honest", "You have no viruses"}, "Fake shops can have a lock too. It only means nobody on the way can read along."},
  {"How far does everyday Bluetooth usually reach?", {"About 10 metres", "About 10 kilometres", "About 10 centimetres"}, "Often a room or a small house. Special long range gadgets can do more."},
  {"The cafe WiFi has no password. Who might listen in?", {"Anyone nearby", "Only the cafe owner", "Nobody at all"}, "Open WiFi is mostly not scrambled in the air. Websites with a lock still are."},
  {"Two-step login asks for your password and...", {"A code or key you have", "The same password again", "Your favourite colour"}, "A thief with only your password still can't get in."},
  {"A text says your parcel is stuck. Tap here! What now?", {"Look in the shop's own app", "Tap it quickly", "Reply with your address"}, "Go there yourself instead of using their link. Then it can't take you to a fake page."},
  {"Why install updates soon?", {"They close known holes", "They only change colours", "They make batteries grow"}, "Once a hole is public, attackers look for everyone who hasn't closed it yet."},
  {"What is a good way to keep fifty passwords?", {"A password manager", "One password for all", "A note on the screen"}, "It remembers a different long one for every site, so one leak stays one leak."},
  {"You find a USB stick in the car park. What is best?", {"Hand it in, unplugged", "Plug it in to see", "Give it to a friend"}, "Sticks are sometimes dropped on purpose, hoping somebody is curious."},
  {"What is a router's main job?", {"Link home to the internet", "Store your photos", "Charge your phone"}, "It passes messages between your home network and the rest of the world."},
  // Level 2
  {"What is an SSID?", {"The name of a WiFi", "A router's password", "A kind of cable"}, "It is the name in your phone's list. Anyone can pick any name they like."},
  {"Which WiFi gets through walls best?", {"2.4 GHz", "5 GHz", "6 GHz"}, "Lower radio waves pass through walls better. Higher ones are faster but reach less far."},
  {"Which of these locks a WiFi best?", {"WPA3", "WPA2", "WEP"}, "WPA3 is the newest. WPA2 with a long password is still good. WEP is broken."},
  {"What is a MAC address?", {"A device's radio label", "A street address", "A type of burger"}, "Every WiFi and Bluetooth part has one, and shows it when it speaks."},
  {"Why do phones keep changing their MAC address?", {"To be harder to follow", "To go faster", "To save battery"}, "With one fixed address, shops or strangers could notice the same phone again and again."},
  {"Does hiding your WiFi's name keep attackers out?", {"No, it can still be found", "Yes, completely", "Yes, from laptops only"}, "Your own devices call the name out when they join. A strong password protects you, not hiding."},
  {"Which signal is stronger?", {"-45 dBm", "-90 dBm", "They are the same"}, "Closer to zero is stronger. That is why the hunt number shrinks as you get near."},
  {"What is a guest WiFi good for?", {"Keeping visitors separate", "Making WiFi faster", "Hiding the router"}, "Visitors and smart gadgets get online without seeing your own computers."},
  {"Why should nobody use WEP any more?", {"It cracks in minutes", "It needs a cable", "It is too loud"}, "Its scrambling has a mistake in it, so even a long password doesn't help."},
  {"What is phishing?", {"Tricking you with a fake", "Catching weak signals", "Copying a hard disk"}, "A message or page pretends to be someone you trust, to get your login or money."},
  // Level 3
  {"A hotspot has the right name. What does that prove?", {"Nothing, names are copied", "It is the real one", "It is safe to bank on"}, "A name is only text. That is all an evil twin needs."},
  {"Someone knocks a phone off WiFi. What may they wait for?", {"For it to join again", "For its battery to die", "For the router to cool"}, "Joining again sends a handshake to record, or takes the phone to a fake copy."},
  {"What does a recorded WiFi handshake give an attacker?", {"Something to guess against", "The password itself", "All your photos"}, "They can try passwords at home. A long random one would take far too long."},
  {"Which port do safe websites normally use?", {"443", "80", "22"}, "443 is https. 80 is old http without scrambling, and 22 is for remote control of computers."},
  {"What does DNS do?", {"Turns names into addresses", "Locks your files", "Speeds up Bluetooth"}, "It is the phone book of the internet. A false entry sends you to the wrong place."},
  {"What does DHCP hand out?", {"IP addresses", "Passwords", "Updates"}, "A new device also hears who the router is. That is why a false DHCP server is a danger."},
  {"Which address belongs inside a home network?", {"192.168.1.20", "8.8.8.8", "1.1.1.1"}, "Addresses starting with 192.168 are private. The other two are public DNS servers."},
  {"What does a VPN hide from the cafe's WiFi?", {"Which sites you visit", "That you are connected", "That WiFi is used"}, "The cafe only sees one scrambled tunnel. The VPN company could see more, so choose with care."},
  {"One tag shows up at home, at work and on the bus. So?", {"It may travel with you", "All tags look the same", "The bus is broken"}, "The same tag in different places is the clue. One in a single place is often just a neighbour's."},
  {"What harm does a denial of service attack do?", {"Nobody can use it", "It changes passwords", "It copies bank cards"}, "Nothing is stolen, but the service is too busy for real visitors."},
  // Level 4
  {"What do Protected Management Frames check?", {"That goodbyes are genuine", "How long passwords are", "That websites are real"}, "The standard is 802.11w. WPA3 always uses it, which stops simple knock-off attacks."},
  {"What does WPA3 stop that WPA2 allows?", {"Guessing from a recording", "Seeing the WiFi's name", "Jamming the radio"}, "With WPA3 every guess has to be tried live at the router, which is slow and easy to notice."},
  {"What is ARP for?", {"Finding who has an IP", "Finding a website", "Scrambling the WiFi"}, "A device asks who has an address, and believes the answer. Spoofing misuses that trust."},
  {"Two devices both claim the router's IP. What is likely?", {"ARP spoofing", "A weak battery", "Too many channels"}, "It can also be a mistake in the settings, but always check it."},
  {"Which port does SSH use?", {"22", "443", "53"}, "SSH controls computers from afar. 53 is DNS. Leave 22 closed to the internet if you can."},
  {"Why is Telnet a bad idea?", {"It sends logins unhidden", "It only works at night", "It needs two routers"}, "Anyone on the way can read the password. SSH does the same job, scrambled."},
  {"A BadUSB stick pretends to be a...", {"Keyboard", "Printer", "Router"}, "Computers trust keyboards at once, so it can type commands in a blink."},
  {"Why add salt to stored passwords?", {"Equal ones look different", "They become shorter", "They are sent faster"}, "Salt is a bit of random text. It makes ready-made lists of cracked passwords useless."},
  {"What does least privilege mean?", {"Only the access you need", "Everyone is an admin", "No passwords needed"}, "If one account or gadget is taken over, the damage stays small."},
  {"What can the start of a MAC address tell you?", {"Who made the device", "Where it is now", "How old it is"}, "It is called the OUI. Random addresses don't have a real one, so phones often stay unknown."},
  // Level 5
  {"What did the KRACK attack on WPA2 misuse?", {"Setting a used key again", "Short network names", "Weak antennas"}, "Repeating one handshake message made devices reuse a key. Updates fixed it."},
  {"What is WPA3's new handshake called?", {"SAE", "TKIP", "WEP"}, "Simultaneous Authentication of Equals, also known as Dragonfly."},
  {"Which Bluetooth pairing can't spot a middleman?", {"Just Works", "Number comparison", "Passkey entry"}, "Just Works shows nothing to check. Comparing numbers proves both sides are talking to each other."},
  {"Switching off LLMNR and NetBIOS helps against...", {"Password traps", "Knock-off attacks", "Card skimmers"}, "Then Windows no longer asks strangers for names, so nobody can lie to it."},
  {"What does HSTS make a browser do?", {"Insist on https", "Hide your address", "Block all pop-ups"}, "It refuses the unscrambled version of a site, so nobody can quietly downgrade you."},
  {"Why does a forged deauth work on older WiFi?", {"Goodbyes aren't signed", "The password is known", "The router restarts"}, "Data was protected, but the messages that manage the link were not."},
  {"What does 802.1X give an office WiFi?", {"A login for each person", "A longer range", "A password on the wall"}, "When someone leaves, only their login ends. Nobody shares one password."},
  {"An old, real message is sent again. What stops that?", {"A counter or a nonce", "A longer cable", "A louder signal"}, "It is called a replay attack. A number used only once shows the message is stale."},
  {"What does DNSSEC add to DNS answers?", {"A signature", "Scrambling", "More speed"}, "You can tell the answer is genuine, but others can still read it. DNS over https hides it."},
  {"Who can recognise a changing Bluetooth address?", {"Paired devices with a key", "Everyone nearby", "Nobody at all"}, "When pairing they swap an identity key, the IRK, which solves the puzzle in each new address."},
};
static_assert(sizeof(kQuestions) / sizeof(kQuestions[0]) == kQuizLevels * kQuizEach, "ten for each level");

const Question& question(int i) { return kQuestions[i >= 0 && i < kQuizLevels * kQuizEach ? i : 0]; }
const char* quizLevelName(int l) { static const char* const n[] = {"Explorer", "Scout", "Guard", "Expert", "Master"}; return n[l < 0 ? 0 : l >= kQuizLevels ? kQuizLevels - 1 : l]; }

}  // namespace mc
