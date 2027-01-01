#include "core/name.h"
#include "ui.h"

#include "core/ble_detect.h"
#include "core/lan_detect.h"
#include "core/wifi_detect.h"

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

namespace ui {

using namespace mc;
using type::Icon;

// One palette for every screen. The first ones follow the theme that was picked, the others mean something and stay.
static uint32_t kBg = 0x0C1020u, kPanel = 0x222B50u, kRaise = 0x3A4678u, kBlue = 0x4F8DFFu, kViolet = 0xA86BFFu, kTeal = 0x5CF2E0u;
static constexpr uint32_t kSky = 0x5AB4FFu, kPink = 0xFF7BB0u, kText = 0xF7F4FFu, kDim = 0xB0B9D8u, kGold = 0xF2AE45u, kMint = 0x5CF2E0u, kLilac = 0xA86BFFu,
                          kRed = 0xC4161Cu, kAmber = 0xA85F00u, kGreen = 0x3DD68Cu, kCoral = 0xFF6B5Eu, kDarkRed = 0x6E0B10u, kDarkAmber = 0x5C3400u, kInk = 0x1A1206u;

void paint(const uint16_t c[5]) {
  auto wide = [](uint16_t v) { return uint32_t(v >> 11) * 255 / 31 << 16 | uint32_t(v >> 5 & 63) * 255 / 63 << 8 | uint32_t(v & 31) * 255 / 31; };
  kBg = wide(c[0]); kPanel = wide(c[1]); kRaise = wide(c[2]); kTeal = kBlue = wide(c[3]); kViolet = wide(c[4]);
}

static uint32_t mix(uint32_t a, uint32_t b, int pct) {
  uint32_t o = 0;
  for (int s = 0; s <= 16; s += 8) o |= uint32_t((int(a >> s & 255) * (100 - pct) + int(b >> s & 255) * pct) / 100) << s;
  return o;
}
// A panel with a fine lighter edge, so it stands out on screens that wash out dark colours.
static void card(Gfx& g, int x, int y, int w, int h, int r, uint32_t fill, uint32_t under, uint32_t edge = 0) {
  type::panel(g, x, y, w, h, r, fill, edge ? edge : mix(fill, 0x9FB2FFu, 24), under, 1, 0);
}
// A thin line that runs from blue to violet and fades away.
static void ribbon(Gfx& g, int x, int y, int w, int h) {
  static constexpr int kSteps = 32;
  for (int i = 0; i < kSteps; i++) {
    int from = x + w * i / kSteps, to = x + w * (i + 1) / kSteps;
    g.fillRect(from, y, to - from, h, mix(mix(kBlue, kViolet, std::min(100, i * 150 / kSteps)), kBg, i > kSteps / 2 ? (i - kSteps / 2) * 200 / kSteps : 0));
  }
}
static bool big(Gfx& g) { return std::min(g.width(), g.height()) >= 300; }
static const type::Font* tiny(Gfx& g) { return big(g) ? &type::Body14 : &type::Body11; }
static const type::Font* body(Gfx& g) { return big(g) ? &type::Body18 : &type::Body14; }
static const type::Font* title(Gfx& g) { return big(g) ? &type::Head30 : &type::Head21; }
static const type::Font* label(Gfx& g) { return big(g) ? &type::Head21 : &type::Head16; }
static int iconS(Gfx& g) { return big(g) ? 20 : 14; }
static int iconM(Gfx& g) { return big(g) ? 28 : 20; }
static int iconL(Gfx& g) { return big(g) ? 40 : 28; }
static int margin(Gfx& g) { return big(g) ? 14 : 10; }
static int headHeight(Gfx& g) { return big(g) ? 54 : 40; }
static int corner(Gfx& g) { return big(g) ? 12 : 9; }

// Letters are blended into the colour behind them, so it always has to be given.
static void ink(Gfx& g, const type::Font* f, uint32_t colour, uint32_t under = kBg) { g.setFont(f); g.setTextColor(colour, under); }

// Draws text inside a width, breaking at spaces. Returns the y below it.
static int wrapped(Gfx& g, const char* s, int x, int y, int w, int maxY, bool draw = true) {
  int lh = g.fontHeight();
  char line[96];
  while (*s && y + lh <= maxY) {
    size_t n = 0, lastSpace = 0;
    while (s[n] && n + 1 < sizeof(line)) {
      line[n] = s[n]; line[n + 1] = 0;
      if (g.textWidth(line) > w) break;
      if (s[n] == ' ') lastSpace = n;
      n++;
    }
    if (n == 0) n = 1;
    size_t cut = s[n] && lastSpace ? lastSpace : n;
    memcpy(line, s, cut); line[cut] = 0;
    if (draw) g.drawString(line, x, y);
    y += lh;
    s += cut;
    while (*s == ' ') s++;
  }
  return y;
}

static void fitString(Gfx& g, const char* s, int x, int y, int w) {
  char b[84];
  snprintf(b, 80, "%s", s);
  size_t n = strlen(b);
  if (g.textWidth(b) > w) {
    do { b[--n] = 0; memcpy(b + n, "\xE2\x80\xA6", 4); } while (n > 1 && g.textWidth(b) > w);
  }
  g.drawString(b, x, y);
}

static void header(Gfx& g, const char* text, Icon ic = Icon::None, const char* right = "", uint32_t colour = kGold, int inset = 0) {
  int W = g.width() - inset, m = margin(g), hh = headHeight(g), x = m;
  g.setTextDatum(top_left);
  if (ic != Icon::None) { type::icon(g, ic, m + iconM(g) / 2, hh / 2, iconM(g), colour, kBg); x += iconM(g) + 8; }
  int rw = 0;
  if (right[0]) { ink(g, body(g), kDim); rw = g.textWidth(right) + 6; g.drawString(right, W - m - rw + 6, (hh - g.fontHeight()) / 2); }
  ink(g, title(g), kText);
  if (g.textWidth(text) > W - x - m - rw) g.setFont(label(g));
  fitString(g, text, x, (hh - g.fontHeight()) / 2 - 1, W - x - m - rw);
  ribbon(g, m, hh - (big(g) ? 7 : 5), W + inset - 2 * m, 2);
}

static int listTop(Gfx& g) { return headHeight(g); }
static int listFoot(Gfx& g) { return g.height() - (big(g) ? 52 : 42); }

static void pill(Gfx& g, int x, int y, int w, int h, const char* text, Icon ic, uint32_t fill, uint32_t colour, uint32_t under, bool iconAfter = false, const type::Font* face = nullptr, bool plain = false) {
  // A darker lip under the button makes it look pressable.
  type::panel(g, x, y, w, h, corner(g), fill, mix(fill, 0x000000u, 38), under, 0, 2);
  h -= 2;
  g.drawFastHLine(x + corner(g), y, w - 2 * corner(g), mix(fill, 0xFFFFFFu, 30));
  ink(g, face ? face : label(g), colour, fill);
  int is = iconS(g), gap = 6, tw = g.textWidth(text);
  if (tw + (plain || ic == Icon::None ? 0 : is + gap) > w - 8) ink(g, body(g), colour, fill), tw = g.textWidth(text);
  bool with = !plain && ic != Icon::None && tw + is + gap <= w - 8;
  int total = tw + (with ? is + gap : 0), tx = x + (w - total) / 2;
  g.setTextDatum(top_left);
  if (with && !iconAfter) { type::icon(g, ic, tx + is / 2, y + h / 2, is, colour, fill); tx += is + gap; }
  if (tw > w - 8) fitString(g, text, x + 4, y + (h - g.fontHeight()) / 2, w - 8); else g.drawString(text, tx, y + (h - g.fontHeight()) / 2);
  if (with && iconAfter) type::icon(g, ic, tx + tw + gap + is / 2, y + h / 2, is, colour, fill);
}

// Lights up around a button for a moment, so a tap can be felt.
static void press(Gfx& g, int x, int y, int w, int h, uint32_t under = kBg) {
#ifdef ESP_PLATFORM
  const uint32_t inks[] = {0xFFFFFFu, under};
  for (uint32_t c : inks) {
    for (int i = 1; i <= 2; i++) g.drawRoundRect(x - i, y - i, w + 2 * i, h + 2 * i, corner(g) + i, c);
    if (c != under) delay(45);
  }
#else
  (void)g; (void)x; (void)y; (void)w; (void)h; (void)under;
#endif
}
static void press(Gfx& g, const Button& b) { press(g, b.x, b.y, b.w, b.h); }

// The buttons at the bottom of a page. The whole strip reacts to a tap.
static void footer(Gfx& g, const char* left, const char* right) {
  int W = g.width(), H = g.height(), m = margin(g), y = listFoot(g) + 4, h = H - y - 6;
  Icon li = !strcmp(left, "Back") ? Icon::Back : !strcmp(left, "Stop") || !strcmp(left, "Close") ? Icon::Close : Icon::None;
  if (!right) { pill(g, m, y, W - 2 * m, h, left, li, kRaise, kText, kBg); return; }
  int w = (W - 3 * m) / 2;
  pill(g, m, y, w, h, left, li, kRaise, kText, kBg);
  pill(g, W - m - w, y, w, h, right, strcmp(right, "Top") ? Icon::Next : Icon::None, kGold, kInk, kBg, true);
}

static void bar(Gfx& g, int x, int y, int w, int h, int percent, uint32_t colour, uint32_t under = kBg) {
  type::box(g, x, y, w, h, h / 2, kRaise, under);
  if (percent > 0) type::box(g, x, y, std::max(h, w * std::min(100, percent) / 100), h, h / 2, colour, kRaise);
}

// ---- home ----

// Yoru's picture gets nearly the whole screen. Upright it is 240 by 252 with a line above and the counters below. Sideways it
// loses six rows at the top and bottom, and everything else stands beside it.
struct HomePlan { bool wide, small; int pw, px, py, crop, rows, x, y, w, foot; };
static constexpr int kSmallW = 160, kSmallH = 168;
static Frame frameNow = Frame::None;
void frame(Frame f) { frameNow = f; }
static int talkTop(Gfx& g) { return std::min(g.width(), g.height()) > 300 ? 84 : 60; }  // the words of a talk
static HomePlan homePlan(Gfx& g) {
  int W = g.width(), H = g.height();
  HomePlan p = {};
  p.wide = W > H;
  p.rows = std::min(252, p.wide ? H : H - 68);
  p.crop = (252 - p.rows) / 2;
  if (p.wide) {
    p.w = W > 400 ? 150 : W - 240;
    p.x = W - p.w; p.px = (p.x - 240) / 2; p.py = (H - p.rows) / 2; p.y = p.py + 3;
  } else {
    p.px = (W - 240) / 2; p.py = 24 + (H - 68 - p.rows) / 2; p.x = p.px; p.w = 240; p.y = p.py - 21; p.foot = p.py + p.rows;
  }
  p.pw = 240;
  if (frameNow == Frame::Den && (!p.wide || W >= 480)) {  // the ceiling of the den is left out
    const int top = talkTop(g);
    p.rows = std::min(252, H - top - (p.wide ? 0 : H > 400 ? 124 : 88)); p.crop = 252 - p.rows;
    p.px = p.wide ? (W / 2 - 240) / 2 : (W - 240) / 2; p.py = top + (p.wide ? (H - top - p.rows) / 2 : 0);
    return p;
  }
  p.small = frameNow != Frame::None;
  if (p.small) p.pw = kSmallW;
  if (frameNow == Frame::Talk || frameNow == Frame::Den) { p.crop = 0; p.rows = kSmallH; p.px = p.wide ? (W / 2 - kSmallW) / 2 : (W - kSmallW) / 2; p.py = talkTop(g) + (p.wide ? (H - talkTop(g) - kSmallH) / 2 : 0); }
  else if (frameNow != Frame::None) { p.px = (W - kSmallW) / 2; p.py = (H - kSmallH) / 2; p.crop = 0; p.rows = kSmallH; }
  return p;
}
void homePicture(Gfx& g, int& x, int& y, int& crop, int& rows, bool& small) { HomePlan p = homePlan(g); x = p.px; y = p.py; crop = p.crop; small = p.small; rows = small ? 252 : p.rows; }

static Button tileBox(Gfx& g, int count, int i) {
  HomePlan p = homePlan(g);
  if (p.wide) { int top = p.y + 21, h = (p.rows - 24 - 21) / count; return {ActAllow, "", p.x + 3, top + i * h, p.w - 6, h - 3}; }
  int w = 240 / count;
  return {ActAllow, "", p.x + i * w + 1, p.foot + 6, w - 2, 32};
}
int homeTile(Gfx& g, bool joined, int x, int y) {
  int count = joined ? 6 : 5;
  for (int i = 0; i < count; i++) {
    Button b = tileBox(g, count, i);
    if (x >= b.x - 2 && x < b.x + b.w + 2 && y >= b.y - 3 && y < b.y + b.h + 3) return !joined && i >= 3 ? i + 1 : i;
  }
  return -1;
}
bool homeHeroHit(Gfx& g, int x, int y) { HomePlan p = homePlan(g); return x >= p.px && x < p.px + p.pw && y >= p.py && y < p.py + p.rows; }


// The cat's name, in the corner that is left over.
static void nameTag(Gfx& g, const HomePlan& p, const char* name) {
  ink(g, &type::Body14, kTeal);
  if (p.wide) { g.setTextDatum(middle_center); int y = p.py + p.rows - 11; if (g.textWidth(name) > p.w - 4) g.setFont(&type::Body11); g.drawString(name, p.x + p.w / 2, y); }
  else { g.setTextDatum(middle_right); g.drawString(name, p.px + 236, p.y + 9); }
  g.setTextDatum(top_left);
}

void home(Gfx& g, const Home& v, bool full) {
  HomePlan p = homePlan(g);
  g.startWrite();
  if (full) g.fillScreen(kBg);
  uint32_t state = !v.guarding ? kCoral : v.wifiOk ? kGreen : kGold;
  const type::Font* f = p.wide && p.w < 100 ? &type::Body14 : label(g);
  ink(g, f, state);
  g.setTextDatum(top_left);
  if (!full) g.fillRect(p.x, p.y, p.wide ? p.w : 120, 18, kBg);
  type::icon(g, !v.guarding ? Icon::ShieldAlert : v.wifiOk ? Icon::Shield : Icon::Wifi, p.x + 9, p.y + 9, 14, state, kBg);
  g.drawString(!v.guarding ? (p.wide && p.w < 100 ? "Off duty" : "Not guarding") : v.wifiOk ? "On guard" : "No WiFi", p.x + 18, p.y + 9 - g.fontHeight() / 2);
  if (full) nameTag(g, p, v.name);

  const struct { int n; Icon icon; bool alarm; int most; } all[] = {
    {v.hackers, Icon::ShieldAlert, true, 999}, {v.trackers, Icon::Pin, true, 999}, {v.cameras, Icon::Camera, true, 999},
    {v.devices, Icon::Router, false, mc::LanDetector::kMaxHosts}, {v.bluetooth, Icon::Bluetooth, false, mc::BleDetector::kMax}, {v.networks, Icon::Wifi, false, mc::WifiDetector::kMaxAps}};
  int count = 0, i = 0;
  for (auto& t : all) count += t.n >= 0;
  for (auto& t : all) {
    if (t.n < 0) continue;
    Button b = tileBox(g, count, i++);
    bool lit = t.alarm && t.n > 0;
    uint32_t hue = !lit ? kTeal : &t == all ? kCoral : kGold;
    card(g, b.x, b.y, b.w, b.h, 7, kPanel, kBg, lit ? mix(kPanel, hue, 60) : 0);
    char s[12];
    snprintf(s, sizeof(s), t.n >= t.most ? "%d+" : "%d", t.n);
    ink(g, &type::Head16, lit ? hue : kText, kPanel);
    if (g.textWidth(s) > b.w - 23) ink(g, &type::Body14, lit ? hue : kText, kPanel);
    int nw = g.textWidth(s), x = b.x + (b.w - nw - 18) / 2;
    type::icon(g, t.icon, x + 7, b.y + b.h / 2, 14, hue, kPanel);
    g.drawString(s, x + 18, b.y + (b.h - g.fontHeight()) / 2);
  }
  g.endWrite();
}

// ---- beside and on top of the cat ----

void screenBox(Gfx& g, const Box& b, int& x, int& y) { HomePlan p = homePlan(g); x = p.px + b.x; y = p.py + b.y - p.crop; }

// The buttons around the small picture. Upright they are above and below it, sideways to its left and right.
static Button talkBox(Gfx& g, int count, int i) {
  const HomePlan p = homePlan(g);
  const int W = g.width(), H = g.height(), top = talkTop(g), n = frameNow == Frame::Den ? count : count - 1;
  const bool wide = W > H;
  if (i == n) return wide ? Button{ActAllow, "", W - 42, 2, 40, top - 4} : Button{ActAllow, "", W - 39, top + 2, 37, 44};
  const int x0 = wide ? W / 2 + 2 : 0, y0 = wide ? top : p.py + p.rows, w = W - x0, h = H - y0;
  const int across = n < 2 ? 1 : wide ? (n < 4 ? 1 : 2) : n < 4 ? n : n == 4 ? 2 : 3, down = (n + across - 1) / across;
  int c = i % across, r = i / across, in = r == down - 1 ? n - r * across : across;  // a last row with fewer is spread out
  const int x = x0 + w * c / in, y = y0 + h * r / down;
  return {ActAllow, "", x + 2, y + 2, x0 + w * (c + 1) / in - x - 4, y0 + h * (r + 1) / down - y - 4};
}
static Button frameBox(Gfx& g, int count, int i) {
  if (frameNow == Frame::Talk || frameNow == Frame::Den) return talkBox(g, count, i);
  const int W = g.width(), H = g.height(), sx = (W - kSmallW) / 2, sy = (H - kSmallH) / 2;  // the room on each side of it
  auto cell = [&](int x, int y, int w, int h, int n, int k, bool down) -> Button {
    const int from = (down ? h : w) * k / n, to = (down ? h : w) * (k + 1) / n;
    return down ? Button{ActAllow, "", x + 2, y + from + 2, w - 4, to - from - 4} : Button{ActAllow, "", x + from + 2, y + 2, to - from - 4, h - 4};
  };
  const bool wide = W > H, last = i == count - 1;
  if (frameNow == Frame::Around) {
    if (last) return wide ? Button{ActAllow, "", W - sx - 38, 2, 36, sy - 4} : Button{ActAllow, "", W - sx + 2, sy + 2, sx - 4, 40};
    const int m = count - 1, first = (m + 1) / 2, k = i < first ? i : i - first, n = i < first ? first : m - first;
    if (wide) return cell(i < first ? 0 : W - sx, 0, sx, H, n, k, true);
    return cell(0, i < first ? 0 : H - sy, W, sy, n, k, false);
  }
  const bool dice = count > 4;
  if (wide) {  // left: previous, random, back. Right: next, use
    if (i < 2) return cell(W - sx, 0, sx, H, 2, 1 - i, true);
    return cell(0, 0, sx, H, dice ? 3 : 2, i - 2, true);
  }
  if (last) return {ActAllow, "", W - 50, 2, 48, sy - 4};
  if (i == 1 || i == 2) return {ActAllow, "", i == 1 ? W - sx + 2 : 2, sy + 2, sx - 4, kSmallH - 4};
  if (!dice) return cell(0, H - sy, W, sy, 1, 0, false);
  return i ? cell(0, H - sy, W * 2 / 5, sy, 1, 0, false) : cell(W * 2 / 5, H - sy, W - W * 2 / 5, sy, 1, 0, false);
}
static Button knobBox(Gfx& g, int count, int i) {
  HomePlan p = homePlan(g);
  if (frameNow != Frame::None) return frameBox(g, count, i);
  if (p.wide) { int top = p.y + 21, h = std::min(big(g) ? 48 : 44, (p.rows - 24) / count); return {ActAllow, "", p.x + 3, top + i * h, p.w - 6, h - 4}; }
  int x = p.px + i * 240 / count, e = p.px + (i + 1) * 240 / count;
  return {ActAllow, "", x + 1, p.foot + 3, e - x - 2, 39};
}
void knobs(Gfx& g, const char* head, Icon icon, const Knob* k, int count, bool full) {
  HomePlan p = homePlan(g);
  g.startWrite();
  const bool framed = frameNow != Frame::None;
  if (full) g.fillScreen(kBg);
  else if (framed) {
    const int W = g.width(), H = g.height();
    g.fillRect(0, 0, W, p.py, kBg); g.fillRect(0, p.py + p.rows, W, H - p.py - p.rows, kBg);
    g.fillRect(0, p.py, p.px, p.rows, kBg); g.fillRect(p.px + p.pw, p.py, W - p.px - p.pw, p.rows, kBg);
  }
  else if (p.wide) g.fillRect(p.x, p.py, p.w, p.rows, kBg);
  else { g.fillRect(p.px, p.y - 2, 240, 22, kBg); g.fillRect(p.px, p.foot, 240, 44, kBg); }
  g.setTextDatum(top_left);
  if (framed && frameNow == Frame::Around && p.wide) {
    ink(g, &type::Head16, kText);
    fitString(g, head, p.px + 4, 4, kSmallW - 46);
  } else if (!framed) {
  type::icon(g, icon, p.x + 10, p.y + 9, 14, kGold, kBg);
  const type::Font* hf = p.wide && p.w < 100 ? &type::Body14 : &type::Head16;
  ink(g, hf, kText);
  fitString(g, head, p.x + 20, p.y + 9 - g.fontHeight() / 2, p.w - 22);
  }
  for (int i = 0; i < count; i++) {
    Button b = knobBox(g, count, i);
    uint32_t fill = k[i].hot ? kGold : k[i].off ? mix(kBg, kPanel, 60) : kPanel, col = k[i].hot ? kInk : k[i].off ? mix(kDim, kBg, 50) : kText;
    const bool bare = framed && (b.w < 50 || b.h < (frameNow == Frame::Talk || frameNow == Frame::Den ? 36 : 44));  // only a picture
    if (framed && i == count - 1 && !k[i].hot) fill = kRaise, col = kText;
    card(g, b.x, b.y, b.w, b.h, 8, fill, kBg, k[i].hot ? mix(kGold, 0xFFFFFFu, 40) : mix(fill, kTeal, 30));
    ink(g, &type::Body14, col, fill);
    uint32_t ic = k[i].hot ? kInk : k[i].off ? col : kTeal;
    if (bare) type::icon(g, k[i].icon, b.x + b.w / 2, b.y + b.h / 2, 28, framed && i == count - 1 ? kText : ic, fill);
    else if (framed) {
      if (b.h >= 66 && b.w >= 70) ink(g, &type::Head16, col, fill);
      int is = b.h >= 62 ? 40 : b.h < 48 ? 20 : 28, lh = g.fontHeight(), y = b.y + (b.h - is - lh) / 2;
      type::icon(g, k[i].icon, b.x + b.w / 2, y + is / 2, is, ic, fill);
      if (int(g.textWidth(k[i].label)) > b.w - 6) g.setFont(&type::Body14);
      if (int(g.textWidth(k[i].label)) > b.w - 4) g.setFont(&type::Body11);
      g.setTextDatum(top_center);
      g.drawString(k[i].label, b.x + b.w / 2, y + is);
      g.setTextDatum(top_left);
    } else if (p.wide && b.h < 100 && !k[i].tall) {
      int tw = b.w - 25;
      if (g.textWidth(k[i].label) > tw) g.setFont(&type::Body11);
      type::icon(g, k[i].icon, b.x + 12, b.y + b.h / 2, 14, ic, fill);
      fitString(g, k[i].label, b.x + 22, b.y + (b.h - g.fontHeight()) / 2, tw + 2);
    } else {
      g.setFont(&type::Body11);
      bool room = b.h >= 36;
      type::icon(g, k[i].icon, b.x + b.w / 2, b.y + (room ? 13 : 9), room && b.w > 30 ? 20 : 14, ic, fill);
      g.setTextDatum(top_center);
      if (g.textWidth(k[i].label) <= b.w + 4) g.drawString(k[i].label, b.x + b.w / 2, b.y + b.h - 15);
      g.setTextDatum(top_left);
    }
  }
  g.endWrite();
}
int knobHit(Gfx& g, int count, int x, int y) {
  for (int i = 0; i < count; i++) { Button b = knobBox(g, count, i); if (x >= b.x - 2 && x < b.x + b.w + 2 && y >= b.y - 3 && y < b.y + b.h + 3) { press(g, b); return i; } }
  return -1;
}

static const type::Font* speech(Gfx& g, const char* text, int w, int& h) {
  const type::Font* f = &type::Body18;
  g.setFont(f);
  h = wrapped(g, text, 0, 0, w, 10000, false);
  if (h > 2 * f->line()) { f = &type::Body14; g.setFont(f); h = wrapped(g, text, 0, 0, w, 10000, false); }
  return f;
}
Box bubbleBox(Gfx& g, const char* text, bool low) {
  const int W = frameNow == Frame::None ? 240 : kSmallW;
  int h, w = W - 36 + (W < 240 ? 10 : 0);
  g.setFont(&type::Body18);
  if (int(g.textWidth(text)) < w) w = std::max<int>(90, g.textWidth(text));
  speech(g, text, w, h);
  Box b;
  b.w = int16_t(w + 22); b.h = int16_t(h + 12); b.x = int16_t((W - b.w) / 2); b.y = int16_t(W < 240 ? 3 : low ? 240 - b.h : 12); b.r = 11;
  return b;
}
void bubble(Gfx& g, const Box& b, const char* text) {
  int x, y, h;
  screenBox(g, b, x, y);
  static constexpr uint32_t kPaper = 0xFFF8EEu;
  g.startWrite();
  type::panel(g, x, y, b.w, b.h, b.r, kPaper, 0x2B1748u, kPaper, 2, 0);
  const type::Font* f = speech(g, text, b.w - 22, h);
  ink(g, f, 0x2B1748u, kPaper);
  g.setTextDatum(top_center);
  wrapped(g, text, x + b.w / 2, y + (b.h - h) / 2, b.w - 22, y + b.h);
  g.setTextDatum(top_left);
  g.endWrite();
}

static void noPicture(Gfx& g) { const HomePlan p = homePlan(g); g.fillRect(p.px, p.py, p.pw, p.rows, kBg); type::icon(g, CAT_DOG(Icon::Cat, Icon::Paw), p.px + p.pw / 2, p.py + p.rows / 2, 40, kGold, kBg); }
void frameTalk(Gfx& g, const char* text, bool picture) {
  static constexpr uint32_t kPaper = 0xFFF8EEu, kPen = 0x2B1748u;
  const int W = g.width(), top = talkTop(g), w = W > g.height() && frameNow == Frame::Talk ? W - 47 : W - 4;
  static const type::Font* const fonts[] = {&type::Body24, &type::Body18, &type::Body14, &type::Body11};
  int h = 0, k = top > 60 ? 0 : 1;
  for (; k < 4; k++) { g.setFont(fonts[k]); h = wrapped(g, text, 0, 0, w - 16, 10000, false); if (h <= top - 9 || k == 3) break; }
  g.startWrite();
  type::panel(g, 2, 2, w, top - 5, 11, kPaper, kPen, kBg, 2, 0);
  ink(g, fonts[k], kPen, kPaper);
  g.setTextDatum(top_center);
  wrapped(g, text, 2 + w / 2, 2 + (top - 5 - h) / 2, w - 16, top - 3);
  g.setTextDatum(top_left);
  if (!picture) noPicture(g);
  g.endWrite();
}
void frameNote(Gfx& g, const char* head, const char* line, uint32_t colour, int percent, bool onlyBar, bool picture) {
  const int W = g.width(), h = talkTop(g) - 5, w = W - 4;
  const uint32_t edge = colour ? colour : kTeal, fill = mix(kPanel, 0x000000u, 25);
  g.startWrite();
  if (!onlyBar) {
    type::panel(g, 2, 2, w, h, 11, fill, edge, kBg, 2, 0);
    ink(g, &type::Head21, colour ? mix(colour, 0xFFFFFFu, 35) : kText, fill);
    if ((percent >= 0 && h < 60) || int(g.textWidth(head)) > w - 16) g.setFont(&type::Head16);
    if (int(g.textWidth(head)) > w - 16) g.setFont(&type::Body14);
    g.setTextDatum(top_center);
    const int hh = g.fontHeight(), lh = line[0] ? 18 : 0, bh = percent >= 0 ? 9 : 0, y = 2 + (h - hh - lh - bh) / 2;
    g.drawString(head, 2 + w / 2, y);
    if (line[0]) {
      ink(g, &type::Body14, kText, fill);
      if (int(g.textWidth(line)) > w - 14) g.setFont(&type::Body11);
      g.drawString(line, 2 + w / 2, y + hh);
    }
    g.setTextDatum(top_left);
    if (!picture) noPicture(g);
  }
  if (percent >= 0) bar(g, 14, 2 + h - 11, w - 24, 6, percent, edge, fill);
  g.endWrite();
}

Box captionBox(bool line, bool low) { Box b; b.x = 10; b.w = 220; b.h = int16_t(line ? 50 : 32); b.y = int16_t(low ? 240 - b.h : 11); b.r = 10; return b; }
void caption(Gfx& g, const Box& b, const char* head, const char* line, uint32_t colour, int percent) {
  int x, y;
  screenBox(g, b, x, y);
  uint32_t edge = colour ? colour : kTeal, fill = mix(kPanel, 0x000000u, 25);
  g.startWrite();
  type::panel(g, x, y, b.w, b.h, b.r, fill, edge, fill, 2, 0);
  ink(g, &type::Head21, colour ? mix(colour, 0xFFFFFFu, 35) : kText, fill);
  if (int(g.textWidth(head)) > b.w - 16) g.setFont(&type::Head16);
  g.setTextDatum(top_center);
  int room = line && line[0] ? 27 : b.h - 2;
  char s[48];
  snprintf(s, sizeof(s), "%s", head);
  g.drawString(s, x + b.w / 2, y + 2 + (room - g.fontHeight()) / 2);
  if (line && line[0]) {
    ink(g, &type::Body14, kDim, fill);
    if (int(g.textWidth(line)) > b.w - 14) g.setFont(&type::Body11);
    g.drawString(line, x + b.w / 2, y + (percent >= 0 ? 25 : 28));
  }
  g.setTextDatum(top_left);
  if (percent >= 0) bar(g, x + 10, y + b.h - 8, b.w - 20, 5, percent, edge, fill);
  g.endWrite();
}

static const Icon kNeedIcon[] = {Icon::Food, Icon::Shower, Icon::Heart, Icon::Moon};
static const uint32_t kNeedHue[] = {0xFFB454u, 0x6CB8FFu, 0xFF7BB0u, 0xA98CFFu};
void frameNeeds(Gfx& g, const int v[4], int growth) {
  const int W = g.width(), H = g.height(), sx = (W - kSmallW) / 2, sy = (H - kSmallH) / 2;
  const bool wide = W > H;
  g.startWrite();
  for (int i = 0; i < 4; i++) {  // a picture each, with two rows of five blocks under it
    const int cw = wide ? kSmallW / 4 : sx, ch = wide ? sy : kSmallH / 4, x = wide ? sx + i * cw : 0, y = wide ? H - sy : sy + i * ch, s = std::min(9, (cw - 5) / 5);
    const uint32_t c = v[i] <= 3 ? kCoral : kNeedHue[i];
    const int is = ch >= 42 ? 20 : 14, x0 = x + (cw - 5 * s + 1) / 2, y0 = y + (ch - is - 15) / 2;
    type::icon(g, kNeedIcon[i], x + cw / 2, y0 + is / 2, is, c, kBg);
    for (int k = 0; k < 10; k++) g.fillRect(x0 + k % 5 * s, y0 + is + 2 + k / 5 * 7, s - 1, 6, k < v[i] ? c : kRaise);
  }
  // How far it has grown towards the next stage.
  if (growth < 0) growth = 100;
  if (wide) { type::icon(g, Icon::Star, sx + 11, sy - 8, 14, kGold, kBg); bar(g, sx + 22, sy - 11, kSmallW - 64, 6, growth, kGold); }
  else {
    const int x = W - sx / 2, y = sy + 50, h = sy + kSmallH - 6 - y - 26;
    type::icon(g, Icon::Star, x, y + 10, 20, kGold, kBg);
    type::box(g, x - 5, y + 24, 10, h, 5, kRaise, kBg);
    if (growth > 0) { const int f = std::max(10, h * growth / 100); type::box(g, x - 5, y + 24 + h - f, 10, f, 5, kGold, kRaise); }
  }
  g.endWrite();
}
void frameCaption(Gfx& g, const char* head, const char* line, uint32_t colour) {
  const int W = g.width(), H = g.height(), sx = (W - kSmallW) / 2, sy = (H - kSmallH) / 2;
  const bool wide = W > H;
  const int x = wide ? sx : 4, w = wide ? kSmallW : W - 58, mid = x + w / 2;
  g.startWrite();
  g.fillRect(x, 0, w, sy, kBg);
  if (wide) g.fillRect(x, H - sy, w, sy, kBg);
  g.setTextDatum(top_center);
  ink(g, &type::Head21, colour ? mix(colour, 0xFFFFFFu, 35) : kText);
  if (int(g.textWidth(head)) > w - 4) g.setFont(&type::Head16);
  if (int(g.textWidth(head)) > w - 4) g.setFont(&type::Body14);
  const int hh = g.fontHeight();
  g.drawString(head, mid, wide ? (sy - hh) / 2 : (sy - hh - 24) / 2);
  ink(g, &type::Body14, kDim);
  if (int(g.textWidth(line)) > w - 2) g.setFont(&type::Body11);
  g.drawString(line, mid, wide ? H - sy + (sy - g.fontHeight()) / 2 : (sy - hh - 24) / 2 + hh + 4);
  g.setTextDatum(top_left);
  g.endWrite();
}

Box needsBox() { Box b; b.x = 6; b.y = 10; b.w = 228; b.h = 44; b.r = 10; return b; }
void needs(Gfx& g, const Box& b, const int v[4]) {
  static const Icon ic[] = {Icon::Food, Icon::Shower, Icon::Heart, Icon::Moon};
  static const uint32_t hue[] = {0xFFB454u, 0x6CB8FFu, 0xFF7BB0u, 0xA98CFFu};
  int x, y;
  screenBox(g, b, x, y);
  uint32_t fill = mix(kPanel, 0x000000u, 25);
  g.startWrite();
  type::panel(g, x, y, b.w, b.h, b.r, fill, mix(fill, kTeal, 45), fill, 1, 0);
  for (int i = 0; i < 4; i++) {
    int cx = x + 8 + i % 2 * (b.w / 2 - 3), cy = y + 12 + i / 2 * 20;
    uint32_t c = v[i] <= 3 ? kCoral : hue[i];
    type::icon(g, ic[i], cx + 7, cy, 14, c, fill);
    // Ten small blocks, one for each point.
    for (int k = 0; k < 10; k++) g.fillRect(cx + 18 + k * 8, cy - 4, 7, 8, k < v[i] ? c : mix(fill, kRaise, 80));
  }
  g.endWrite();
}

// Three hearts for each side of a fight.
void score(Gfx& g, const Box& b, const char* a, const char* c, int left, int right, int most, const char* line) {
  int x, y;
  screenBox(g, b, x, y);
  uint32_t fill = mix(kPanel, 0x000000u, 25);
  g.startWrite();
  type::panel(g, x, y, b.w, b.h, b.r, fill, kViolet, fill, 2, 0);
  ink(g, &type::Body14, kText, fill);
  fitString(g, a, x + 9, y + 4, b.w / 2 - 14);
  int w = std::min<int>(b.w / 2 - 14, g.textWidth(c));
  fitString(g, c, x + b.w - 9 - w, y + 4, b.w / 2 - 12);
  for (int i = 0; i < most; i++) {
    type::icon(g, Icon::Heart, x + 16 + i * 17, y + 29, 14, i < left ? kPink : kRaise, fill);
    type::icon(g, Icon::Heart, x + b.w - 16 - i * 17, y + 29, 14, i < right ? kCoral : kRaise, fill);
  }
  ink(g, &type::Body11, kDim, fill);
  g.setTextDatum(top_center);
  g.drawString(line, x + b.w / 2, y + 23);
  g.setTextDatum(top_left);
  g.endWrite();
}

// Instead of the animations, when the card is missing or can't be read.
void homeNoCard(Gfx& g, const art::Look& l, const char* what, const char* todo) {
  HomePlan p = homePlan(g);
  g.startWrite();
  g.fillRect(p.px, p.py, 240, p.rows, kBg);
  art::hero(g, p.px + 120, p.py + 86, 84, l, kBg);
  g.setTextDatum(top_center);
  ink(g, &type::Head21, kGold);
  g.drawString(what, p.px + 120, p.py + 174);
  g.setTextDatum(top_left);
  ink(g, &type::Body14, kText);
  wrapped(g, todo, p.px + 12, p.py + 200, 218, p.py + p.rows);
  g.endWrite();
}

void splash(Gfx& g, const art::Look& l, int version) {
  int W = g.width(), H = g.height(), r = std::min(W, H) * 32 / 100;
  g.startWrite();
  g.fillScreen(kBg);
  art::hero(g, W / 2, H * 38 / 100, r, l, kBg);
  g.setTextDatum(top_center);
  ink(g, big(g) ? &type::Head30 : &type::Head30, kText);
  int y = H * 38 / 100 + r + 4;
  g.drawString("Sentry", W / 2, y);
  y += g.fontHeight() + 2;
  ink(g, tiny(g), kDim);
  char s[64];
  snprintf(s, sizeof(s), PRODUCT_NAME " Sentry " CAT_DOG("V1", "Dog") "  \xC2\xB7  build %d", version);
  g.drawString(s, W / 2, y);
  g.setTextDatum(top_left);
  g.endWrite();
}

// ---- joining and updating ----

static void qr(Gfx& g, const char* text, int x, int y, int size, int version) {
  // Quiet white border, which phone cameras need to find the code.
  type::box(g, x - 7, y - 7, size + 14, size + 14, 8, 0xFFFFFFu, kBg);
  g.qrcode(text, x, y, size, version);
}
static int fact(Gfx& g, const char* name, const char* value, int x, int y, int w) {
  ink(g, tiny(g), kDim);
  g.drawString(name, x, y); y += g.fontHeight();
  ink(g, label(g), kText);
  if (g.textWidth(value) > w) ink(g, body(g), kText);
  fitString(g, value, x, y, w);
  return y + g.fontHeight() + (big(g) ? 10 : 5);
}

void connect(Gfx& g, const char* name, const char* key, bool firstRun, const char* note) {
  int W = g.width(), H = g.height(), m = margin(g);
  bool wide = W > H;
  g.startWrite();
  g.fillScreen(kBg);
  header(g, firstRun ? "Set me up" : "Portal is open", Icon::Phone);
  int size = wide ? H * 58 / 100 : W * 52 / 100;
  int qx = wide ? W - size - m - 7 : (W - size) / 2, qy = wide ? headHeight(g) + 10 : H - size - m - 7;
  int w = (wide ? qx - 7 : W) - 2 * m, y = headHeight(g) + 4;
  char wifi[96];
  snprintf(wifi, sizeof(wifi), "WIFI:T:WPA;S:%s;P:%s;;", name, key);
  qr(g, wifi, qx, qy, size, 4);
  y = fact(g, "Join this WiFi", name, m, y, w);
  y = fact(g, "Password", key, m, y, w);
  if (wide) y = fact(g, "Then go to", "4.3.2.1", m, y, w);
  ink(g, tiny(g), kGold);
  if (wide) wrapped(g, note, m, H - g.fontHeight() * 2 - 6, w, H);
  else if (y + g.fontHeight() < qy - 8) wrapped(g, note, m, y - 2, w, qy - 8);
  g.endWrite();
}

void updating(Gfx& g, const char* address, const char* code) {
  int W = g.width(), H = g.height(), m = margin(g), foot = listFoot(g);
  bool wide = W > H;
  g.startWrite();
  g.fillScreen(kBg);
  header(g, "Update me", Icon::Download);
  int size = wide ? foot - headHeight(g) - 20 : W * 44 / 100, qx = wide ? W - size - m - 7 : (W - size) / 2, qy = wide ? headHeight(g) + 8 : foot - size - 12;
  char link[64];
  snprintf(link, sizeof(link), "%s/#%s", address, code);
  qr(g, link, qx, qy, size, 3);
  int w = (wide ? qx - 7 : W) - 2 * m, y = headHeight(g);
  ink(g, tiny(g), kDim);
  if (wide) y += 4;
  y = wrapped(g, wide ? "Download the new file on your home WiFi, then scan this" : "Download the new file on your home WiFi, then scan this or open the page.", m, y, w, H) + 5;
  y = fact(g, "Or open", strstr(address, "//") ? strstr(address, "//") + 2 : address, m, y, w);
  if (wide) fact(g, "Code", code, m, y, w);
  else { ink(g, body(g), kText); char s[24]; snprintf(s, sizeof(s), "Code %s", code); g.drawString(s, m, y - 3); }
  footer(g, "Close", nullptr);
  g.endWrite();
}

// ---- alerts and messages ----

int alertButtons(int W, int H, const Event& e, Button out[4]) {
  uint8_t a = actionsFor(e);
  bool radio = e.source != Source::Lan;
  const struct { Action act; const char* label; } all[] = {
    {ActBlock, radio ? "Defend" : "Block"}, {ActAllow, "Allow"}, {ActAllowAll, "Mute"},
    {ActHunt, "Hunt it"}, {ActDetails, "Details"}, {ActSnooze, "Snooze"}, {ActLearn, "Learn"}};
  int n = 0;
  for (auto& o : all) if ((a & o.act) && n < 4) { out[n].action = o.act; out[n].label = o.label; n++; }
  if (e.threat == Threat::TrackerFound && n > 1 && out[1].action == ActHunt) std::swap(out[0], out[1]);  // it is why it shows at once
  int m = W * 3 / 100, bh = H > W ? H * 11 / 100 : H * 17 / 100;
  int rows = n > 2 && H > W ? 2 : 1, cols = (n + rows - 1) / rows;
  for (int i = 0; i < n; i++) {
    int row = i / cols, inRow = std::min(cols, n - row * cols);
    int bw = (W - m * (inRow + 1)) / inRow;
    out[i].x = m + (i % cols) * (bw + m);
    out[i].y = H - (rows - row) * (bh + m);
    out[i].w = bw;
    out[i].h = bh;
  }
  return n;
}

static uint32_t alertDark = kDarkRed;
void pressAlert(Gfx& g, const Button& b) { press(g, b.x, b.y, b.w, b.h, alertDark); }

void alert(Gfx& g, const Alert& a, const char* name, art::Look look) {
  const ThreatInfo& t = threatInfo(a.ev.threat);
  int W = g.width(), H = g.height(), m = margin(g);
  uint32_t bg = t.critical ? kRed : kAmber, dark = t.critical ? kDarkRed : kDarkAmber;
  alertDark = dark;
  Button b[4];
  int n = alertButtons(W, H, a.ev, b);
  int bottom = n ? b[0].y - 6 : H;
  g.startWrite();
  g.fillScreen(bg);
  g.fillRect(0, bottom, W, H - bottom, dark);
  int r = W > H ? H * 13 / 100 : W * 15 / 100;
  look.alarmed = true;
  art::hero(g, W - r - 4, r + 3, r, look, bg);
  g.setTextDatum(top_left);
  int is = iconM(g), w = W - 2 * r - m - 8 - is - 8;
  type::icon(g, Icon::Warning, m + is / 2, m + g.fontHeight() / 2 + 4, is, 0xFFFFFFu, bg);
  ink(g, title(g), 0xFFFFFFu, bg);
  if (g.textWidth(t.title) > w) g.setFont(label(g));
  int y = wrapped(g, t.title, m + is + 8, m, w, 2 * r + g.fontHeight());
  y = std::max(y, 2 * r + 4) + 3;
  // What happened and what to do, on a darker card that is easy to read.
  int in = big(g) ? 14 : 9, cw = W - 2 * m - 2 * in + 6, x = m + in - 3;
  uint32_t panel = mix(bg, 0x000000u, 46);
  char line[96], macs[18];
  int n2 = 0;
  line[0] = 0;
  if (!a.ev.mac.isZero()) { a.ev.mac.str(macs); n2 = snprintf(line, sizeof(line), "%s", name && *name ? name : macs); }
  if (a.ev.rssi) n2 += snprintf(line + n2, sizeof(line) - size_t(n2), "%s%d dBm", n2 ? "  \xC2\xB7  " : "", a.ev.rssi);
  g.setFont(tiny(g));
  if (a.ev.rssi && a.ev.channel && g.textWidth(line) + 7 * g.textWidth("0") < cw) snprintf(line + n2, sizeof(line) - size_t(n2), "  \xC2\xB7  ch %u", a.ev.channel);
  int room = bottom - 5 - y;
  const type::Font *f1 = label(g), *f2 = body(g);
  auto needs = [&] {
    g.setFont(f1); int h = wrapped(g, a.ev.detail, 0, 0, cw, 10000, false) + 3;
    if (line[0]) h += tiny(g)->line() + 5;
    g.setFont(f2); return h + wrapped(g, t.advice, 0, 0, cw, 10000, false) + 14;
  };
  if (needs() > room) f1 = body(g);
  if (needs() > room) f2 = tiny(g);
  card(g, m - 3, y, W - 2 * m + 6, std::min(room, std::max(needs(), room * 3 / 5)), corner(g), panel, bg, mix(bg, 0xFFFFFFu, 26));
  y += 7;
  int end = bottom - 7;
  ink(g, f1, 0xFFFFFFu, panel);
  y = wrapped(g, a.ev.detail, x, y, cw, end) + 3;
  ink(g, tiny(g), 0xFFC9BCu, panel);
  if (line[0] && y + g.fontHeight() <= end) { fitString(g, line, x, y, cw); y += g.fontHeight() + 5; }
  ink(g, f2, 0xFFF0E6u, panel);
  wrapped(g, t.advice, x, y, cw, end);
  // The same letters on every button, and an icon on all of them or on none.
  const type::Font* face = label(g);
  auto widest = [&] { int most = 0; g.setFont(face); for (int i = 0; i < n; i++) most = std::max(most, int(g.textWidth(b[i].label))); return most; };
  int bw = n ? b[0].w - 8 : 0, extra = iconS(g) + 6;
  for (int i = 1; i < n; i++) bw = std::min(bw, b[i].w - 8);
  if (widest() + extra > bw && n > 2) face = body(g);
  bool plain = widest() + extra > bw;
  if (plain) { face = label(g); if (widest() > bw) face = body(g); }
  for (int i = 0; i < n; i++) {
    Icon ic = b[i].action == ActBlock ? Icon::Shield : b[i].action == ActAllow ? Icon::Check : b[i].action == ActAllowAll || b[i].action == ActSnooze ? Icon::Mute : b[i].action == ActHunt ? Icon::Hunt : b[i].action == ActDetails ? Icon::Eye : Icon::Learn;
    pill(g, b[i].x, b[i].y, b[i].w, b[i].h, b[i].label, ic, i ? bg : 0xFFFFFFu, i ? 0xFFFFFFu : dark, dark, false, face, plain);
  }
  g.endWrite();
}

void message(Gfx& g, const char* head, const char* text, uint32_t colour) {
  int W = g.width(), H = g.height(), m = margin(g) * 2, w = W - 2 * m;
  bool good = (colour >> 8 & 255) > (colour >> 16 & 255), bad = (colour >> 16 & 255) > 0xB0 && (colour >> 8 & 255) < 0x60;
  uint32_t c = good ? kGreen : bad ? kCoral : kGold;
  Icon ic = good ? Icon::Check : bad ? Icon::Warning : !strncmp(head, "Updat", 5) ? Icon::Download : !strncmp(head, "Power", 5) ? Icon::Power : !strcmp(head, "Not yet") ? Icon::Lock : Icon::Info;
  g.startWrite();
  g.fillScreen(kBg);
  // Everything is centred as one block.
  int badge = iconL(g) + 20;
  ink(g, title(g), kText);
  const type::Font* hf = g.textWidth(head) > w ? label(g) : title(g);
  g.setFont(hf);
  int hh = wrapped(g, head, 0, 0, w, 10000, false);
  g.setFont(body(g));
  int th = wrapped(g, text, 0, 0, w, 10000, false);
  int y = std::max(6, (H - badge - hh - th - 16) / 2);
  type::box(g, W / 2 - badge / 2, y, badge, badge, 24, mix(kBg, c, 22), kBg);
  type::icon(g, ic, W / 2, y + badge / 2, iconL(g), c, mix(kBg, c, 22));
  y += badge + 10;
  g.setTextDatum(top_center);
  ink(g, hf, kText);
  y = wrapped(g, head, W / 2, y, w, H) + 6;
  ink(g, body(g), kDim);
  wrapped(g, text, W / 2, y, w, H);
  g.setTextDatum(top_left);
  g.endWrite();
}

// ---- fox hunt ----

#ifdef SENTRY_DOG
// A dog's nose. The closer it is, the bigger the nose, and the more it smells on both sides.
static void eyes(Gfx& g, int cx, int cy, int size, int pct, uint32_t c) {
  const int all = size * 2 + 7, w = size * (70 + pct * 30 / 100) / 100, h = w * 5 / 9, y = cy - w / 5;
  g.fillRect(cx - all, cy - size - 1, 2 * all + 1, 2 * size + 2, kBg);
  // Broad on top, with a rounded tip, and a light of its own.
  for (int k = 2; k >= 0; k -= 2) {
    const uint32_t f = k ? mix(c, kBg, 45) : c;
    g.fillEllipse(cx, y, w + k - 2, h + k - 2, f);
    g.fillTriangle(cx - w * 7 / 8 - k / 2, y + h / 3, cx + w * 7 / 8 + k / 2, y + h / 3, cx, y + w + k, f);
    g.fillEllipse(cx, y + h * 4 / 5, w * 4 / 9 + k - 2, h / 2 + k, f);
  }
  g.fillEllipse(cx, y - h / 2, w / 3, std::max(1, h / 6), 0xFFFFFFu);
  for (int side = -1; side <= 1; side += 2) {
    g.fillEllipse(cx + side * w / 2, y + h / 2, std::max(2, w / 4), std::max(2, h / 4), 0x0A0714u);
    for (int i = 0; i < 3; i++) if (pct > 15 + i * 30) g.fillArc(cx, y, w + 7 + i * 6, w + 6 + i * 6, side < 0 ? 155 : 335, side < 0 ? 205 : 385, c);
  }
}
#else
// Two cat's eyes. The further open, the closer it is: slits in the dark turn into big round pupils.
static void eyes(Gfx& g, int cx, int cy, int size, int pct, uint32_t c) {
  int w = size, h = std::max(4, size * (38 + pct * 62 / 100) / 100), pw = std::max(2, w * (14 + pct * 50 / 100) / 100), ph = std::max(3, h - 4);
  for (int side = -1; side <= 1; side += 2) {
    int x = cx + side * (size + 6);
    g.fillRect(x - w - 1, cy - size - 1, 2 * w + 2, 2 * size + 2, kBg);
    g.fillEllipse(x, cy, w, h, mix(c, kBg, 55));
    g.fillEllipse(x, cy, w - 2, std::max(2, h - 2), c);
    g.fillEllipse(x, cy, pw / 2 + 1, ph - 1, 0x0A0714u);
    g.fillEllipse(x - w / 3, cy - h / 3, std::max(1, w / 6), std::max(1, h / 7), 0xFFFFFFu);
  }
}
#endif
// Cold blue, through gold, to hot pink.
static uint32_t heat(int pct) { return pct < 45 ? mix(0x36C5FFu, kGold, pct * 100 / 45) : mix(kGold, 0xFF3D7Fu, (pct - 45) * 100 / 55); }

int huntHit(Gfx& g, int x, int y) { return y < listFoot(g) ? -1 : x >= g.width() / 2; }

void hunt(Gfx& g, const Hunt& v, bool full) {
  int W = g.width(), H = g.height(), m = margin(g);
  static char lastWord[20], lastLine[56];
  static int lastEyes = -1;
  g.startWrite();
  if (full) {
    g.fillScreen(kBg);
    header(g, "Fox hunt", Icon::Hunt);
    ink(g, body(g), kDim);
    fitString(g, v.name, m, headHeight(g), W - 2 * m);
    if (v.sign == Sign::Quiet) footer(g, "Keep listening", "Take me there");
    else if (v.sign == Sign::NoPlace) footer(g, "Keep listening", nullptr);
    else footer(g, "Stop", v.offer ? "Take me there" : nullptr);
    lastWord[0] = lastLine[0] = 0;
    lastEyes = -1;
  }
  bool never = v.silentSec < 0;                      // nothing since the hunt began
  bool heard = v.leading ? v.percent >= 0 : !never && v.rssi != 0 && v.silentSec < 20;
  int pct = heard ? v.percent : 0;
  static const char* const words[] = {"Cold", "Warm", "Very warm", "Hot", "Very hot", "Right here!"};
  static const char* const away[] = {"far away", "a few metres", "about a metre", "about 2 feet", "about a foot", "within reach"};
  const char* word = v.leading ? (!heard ? "Looking\xE2\x80\xA6" : pct < 20 ? "Not here" : pct < 45 ? "Nearer" : pct < 70 ? "Close by" : "About here") : never || (!heard && v.silentSec < 60) ? "Listening\xE2\x80\xA6" : !heard ? "Lost it" : words[v.step];
  uint32_t col = !heard ? kDim : heat(pct);
  char s[56];
  if (heard) snprintf(s, sizeof(s), "%d dBm  \xC2\xB7  %s", v.rssi, v.trend > 0 ? "getting warmer" : v.trend < 0 ? "getting colder" : "steady");
  else if (v.leading) snprintf(s, sizeof(s), "Looking for the WiFi that was around it");
  else if (never && v.onWifi) snprintf(s, sizeof(s), "Asking it to say something");
  else if (never && v.hunting > 25) snprintf(s, sizeof(s), "No signal. It may have gone, or sleep");
  else if (never && v.before) snprintf(s, sizeof(s), v.before < 120 ? "Last heard %d s before" : "Last heard %d min before", v.before < 120 ? v.before : std::min(9999, v.before / 60));
  else if (never) snprintf(s, sizeof(s), v.tag ? "Tags call every few seconds. Go slowly" : "Walk around slowly");
  else if (v.silentSec < 60) snprintf(s, sizeof(s), "Quiet for %d s, wait a bit", v.silentSec);
  else if (v.onWifi) snprintf(s, sizeof(s), "Asleep, or on 5 GHz WiFi");
  else snprintf(s, sizeof(s), "Out of range, or it changed address");
  if (heard && v.leading) snprintf(s, sizeof(s), "Area match %d%%  \xC2\xB7  %s", pct, v.trend > 0 ? "getting closer" : v.trend < 0 ? "wrong way" : "walk around slowly");
  else if (heard) {  // and a guess of the distance
    snprintf(s, sizeof(s), "%d dBm, %s  \xC2\xB7  %s", v.rssi, away[v.step], v.moved && v.hunting % 6 < 2 ? "new address, same tag?" : v.trend > 0 ? "getting warmer" : v.spot > 0 ? "best spot so far" : v.trend < 0 ? "getting colder" : v.spot < 0 ? "it was stronger before" : "steady");
  }
  // A ring of lights that fills as it gets closer, with the word in the middle.
  bool wide = W > H, b = big(g);
  int foot = listFoot(g), top = headHeight(g) + body(g)->line() + 2, bh = b ? 90 : wide ? 74 : 56;
  int by = foot - bh - 8, under = 2 * body(g)->line() + 4;
  int r = wide ? (foot - top) / 2 - 6 : std::min(W * 34 / 100, (by - top - under) / 2 - 8);
  int cx = wide ? m + r + 6 : W / 2, cy = wide ? (top + foot) / 2 : top + r + 5;
  int bx = wide ? cx + r + 18 : m, tw = wide ? W - bx - m : W - 2 * m, ty = wide ? top + 4 : cy + r + 10;
  static constexpr int kLights = 36;
  static int ringLit = -1;
  if (full) ringLit = -1;
  int on = (pct * kLights + 50) / 100, dot = b ? 6 : 4;
  for (int i = 0; i < kLights; i++) {
    bool now = i < on;
    if (ringLit >= 0 && now == (i < ringLit)) continue;
    float a = (float(i) + 0.5f) * 5.0f / kLights + 2.21f;  // open at the bottom
    int px = cx + int(cosf(a) * float(r)), py = cy + int(sinf(a) * float(r));
    type::box(g, px - dot, py - dot, 2 * dot, 2 * dot, dot, now ? heat(i * 100 / kLights) : kRaise, kBg);
  }
  ringLit = on;
  int wy = v.eyes ? cy + r * 2 / 5 : cy;
  if (v.eyes && pct / 6 != lastEyes) { lastEyes = pct / 6; eyes(g, cx, cy - r / 6, std::min(r / 3, b ? 34 : 22), heard ? pct : 0, heard ? col : mix(kDim, kBg, 40)); }
  if (strcmp(word, lastWord)) {
    snprintf(lastWord, sizeof(lastWord), "%s", word);
    int in = v.eyes ? r * 4 / 5 : r - dot - 3;
    const type::Font* wf = v.eyes ? &type::Head21 : &type::Head30;
    ink(g, wf, col);
    if (g.textWidth(word) > 2 * in - 6) g.setFont(wf = &type::Head21);
    if (g.textWidth(word) > 2 * in - 6) g.setFont(wf = &type::Head16);
    if (g.textWidth(word) > 2 * in - 6) g.setFont(wf = &type::Body11);
    int half = v.eyes ? 13 : 18;
    g.fillRect(cx - in, wy - half, 2 * in, 2 * half, kBg);
    g.setTextDatum(top_center);
    g.drawString(word, cx, wy - wf->line() / 2);
    g.setTextDatum(top_left);
  }
  if (strcmp(s, lastLine)) {
    snprintf(lastLine, sizeof(lastLine), "%s", s);
    ink(g, body(g), kText);
    g.fillRect(bx, ty, tw + (wide ? m : 0), under, kBg);
    char* dot2 = wide ? strstr(s, "  \xC2\xB7  ") : nullptr;
    if (dot2) {  // the signal large, the direction under it
      *dot2 = 0;
      ink(g, label(g), kText);
      if (int(g.textWidth(s)) > tw) g.setFont(body(g));
      g.drawString(s, bx, ty);
      ink(g, body(g), v.trend > 0 ? kCoral : v.trend < 0 ? 0x6CB8FFu : kDim);
      g.drawString(dot2 + 6, bx, ty + label(g)->line());
    } else {
      if (!wide) { g.setTextDatum(top_center); if (int(g.textWidth(s)) > tw) g.setFont(tiny(g)); }
      wrapped(g, s, wide ? bx : cx, ty, tw, ty + under);
    }
    g.setTextDatum(top_left);
  }
  // Where the signal has been, like a spectrum: every column glows from cold at its foot to its own heat at the top.
  int n = v.trailLen, peak = 0;
  for (int i = 0; i < n; i++) peak = std::max(peak, int(v.trail[i]));
  uint32_t face = mix(kBg, 0x000000u, 35), lines = mix(face, kTeal, 22);
  for (int i = 0; i < n; i++) {
    int x = bx + tw * i / n, w = bx + tw * (i + 1) / n - x, q = v.trail[i], h = bh * q / 100;
    g.fillRect(x, by, w, bh - h, face);
    for (int k = 1; k < 4; k++) if (int ly = by + bh * k / 4; ly < by + bh - h) g.drawFastHLine(x, ly, w, lines);
    for (int k = 0; k < h; k += 4) { int part = std::min(4, h - k); g.fillRect(x, by + bh - k - part, w > 2 ? w - 1 : w, part, mix(heat(k * 100 / bh), face, 45 - 45 * k / std::max(1, h))); }
    if (q) g.drawFastHLine(x, by + bh - h, w, 0xFFFFFFu);
    if (peak) { int py = by + bh - bh * peak / 100; if (py < by + bh - h && i % 2) g.drawFastHLine(x, py, w, mix(face, kPink, 70)); }
  }
  g.drawRect(bx - 1, by - 1, tw + 2, bh + 2, lines);
  if (v.sign != Sign::None) {
    static const char* const kHead[] = {"", "You're on it!", "About here", "It went quiet", "It went quiet"};
    static const char* const kText[] = {"", "It's within reach. Look around you.", "Roughly where I last heard it. Walk slowly, I'm still listening.",
      "No signal any more. I can take you back to roughly where I last heard it.", "No signal any more. There was too little WiFi around it to lead you back."};
    const char *title = kHead[int(v.sign)], *text = kText[int(v.sign)];
    int h = wide ? 128 : v.sign == Sign::OnIt ? 132 : v.sign == Sign::NoPlace ? 172 : 150, y = (H - h) / 2, w = W - 2 * m;
    type::panel(g, m, y, w, h, corner(g), kGold, mix(kGold, 0x000000u, 38), kBg, 0, 2);
    type::icon(g, Icon::Hunt, W / 2, y + 24, iconL(g), kInk, kGold);
    ink(g, &type::Head30, kInk, kGold);
    if (int(g.textWidth(title)) > w - 16) g.setFont(&type::Head21);
    g.setTextDatum(top_center);
    g.drawString(title, W / 2, y + 42);
    ink(g, label(g), kInk, kGold);
    wrapped(g, text, W / 2, y + 78, w - 20, y + h - 4);
    g.setTextDatum(top_left);
  }
  g.endWrite();
}

// ---- menus and lists ----

// Every entry has its own picture and colour, the same wherever it shows up.
struct Entry { const char* s; Icon i; uint32_t c; };
static const Entry kEntries[] = {
  {"Hunt", Icon::Hunt, kGold}, {"Trackers", Icon::Pin, kCoral}, {"Nearby", Icon::Eye, kSky}, {"Radar", Icon::Radar, kMint}, {"Full sweep", Icon::Sweep, kGold}, {"Log", Icon::Log, kGold}, {"Tools", Icon::Wrench, kMint},
  {"Play", Icon::Game, 0}, {"Guard", Icon::Shield, 0}, {"Settings", Icon::Gear, 0},
  {"Care", Icon::Paw, kGold}, {"Talk", Icon::Message, kGold}, {"About you", Icon::Name, kPink}, {"Child", Icon::Paw, kSky}, {"Teen", Icon::Game, kMint}, {"Adult", Icon::Learn, kLilac}, {"Diary: on", Icon::Log, kGreen}, {"Diary: off", Icon::Log, kDim}, {"Delete diary", Icon::Close, kCoral}, {"Games", Icon::Game, kPink}, {"Friends", Icon::Friends, kSky}, {"Style", Icon::Shirt, kLilac}, {"Training", Icon::Timer, kMint}, {"Missions", Icon::Missions, kGold}, {"Learn", Icon::Learn, kGreen},
  {"Foes", Icon::Bug, kCoral}, {"Toys", Icon::Paw, kSky}, {"My " PET, CAT_DOG(Icon::Cat, Icon::Paw), kLilac}, {"Bug hunt", Icon::Bug, kCoral}, {"Battle", Icon::Swords, kGold}, {"Copy me", Icon::Music, kPink}, {"Pounce", Icon::Paw, kMint}, {"Lucky box", Icon::Gift, kLilac},
  {"Close", Icon::Close, kDim}, {"Back", Icon::Back, kDim},
  {"Portal", Icon::Phone, kSky}, {"Saved", Icon::Saved, kGreen}, {"Sound", Icon::Loud, kPink}, {"Update", Icon::Download, kMint}, {"Rotate", Icon::Rotate, kLilac}, {"Guarding", Icon::Shield, kGold}, {"Always guard", Icon::Shield, 0}, {CAT_DOG("Cat decides", "Dog decides"), CAT_DOG(Icon::Cat, Icon::Paw), 0}, {"Power off", Icon::Power, kCoral}, {"Board", Icon::Chip, kMint}, {"Light", Icon::Sun, kGold},
  {"Channel map", Icon::Wifi, kSky}, {"Bluetooth mix", Icon::Bluetooth, kLilac}, {"Badges", Icon::Trophy, kGold}, {"All sounds", Icon::Loud, 0}, {"Alerts only", Icon::Warning, 0}, {"Silent", Icon::Silent, 0},
  {"Launch portal", Icon::Phone, 0}, {"Yes, power off", Icon::Power, 0}, {"No, stay on guard", Icon::Shield, 0}, {"Yes, remove", Icon::Bin, 0}, {"No, keep it", Icon::Close, 0},
  {"Hunt it", Icon::Hunt, kGold}, {"WiFi check", Icon::Router, kTeal}, {"Check ports", Icon::Eye, kTeal}, {"Block", Icon::Shield, kTeal}, {"Allow", Icon::Check, kGreen}, {"Remove", Icon::Bin, kCoral}, {"Log and devices", Icon::Bin, 0}, {"Log only", Icon::Log, 0}, {"Keep all", Icon::Close, 0}};
static Entry entry(const char* s) {
  for (auto& k : kEntries) if (!strcmp(k.s, s)) return k;
  return {s, Icon::None, kTeal};
}

// The guard menu has nine entries: one that stands out, six tiles, and two buttons at the bottom. The play menu has ten tiles and two buttons.
static constexpr int kMainMenu = 9, kPlayMenu = 12;
static Button menuButton(Gfx& g, int count, int i) {
  int W = g.width(), H = g.height(), m = margin(g), gap = big(g) ? 10 : 7;
  bool wide = W > H, tiles = count >= 5;
  if (!tiles) {
    int cols = wide && count > 2 ? 2 : 1, rows = (count + cols - 1) / cols, top = H * (wide ? 45 : 40) / 100;
    int h = std::min((H - top - m + gap) / rows - gap, big(g) ? 64 : 46), w = (W - 2 * m - gap * (cols - 1)) / cols;
    top = H - m - rows * (h + gap) + gap;
    if (cols == 2 && count % 2 && !i) return {ActAllow, "", m, top, W - 2 * m, h};  // the first one takes a whole row
    if (cols == 2 && count % 2) i++;
    return {ActAllow, "", m + (i % cols) * (w + gap), top + (i / cols) * (h + gap), w, h};
  }
  int y = listFoot(g) + 4, fh = H - y - 6, top = headHeight(g) + 1, left = m, foot = y - gap;
  if (count == kPlayMenu) {
    int half = (W - 2 * m - gap) / 2;
    if (i >= 10) return {ActAllow, "", m + (i - 10) * (half + gap), y, half, fh};
    count = 10;
  } else if (count == kMainMenu) {
    int half = (W - 2 * m - gap) / 2;
    if (i >= 7) return {ActAllow, "", m + (i - 7) * (half + gap), y, half, fh};
    int side = big(g) ? 128 : 88, sh = big(g) ? 60 : 44;
    if (!i) return wide ? Button{ActAllow, "", m, top, side, foot - top} : Button{ActAllow, "", m, top, W - 2 * m, sh};
    if (wide) left += side + gap; else top += sh + gap;
    i--; count = 6;
  } else if (i == --count) return {ActAllow, "", m, y, W - 2 * m, fh};
  int cols = wide && count > 4 ? 3 : 2, rows = (count + cols - 1) / cols, w = (W - m - left - gap * (cols - 1)) / cols, h = (foot - top - gap * (rows - 1)) / rows;
  return {ActAllow, "", left + i % cols * (w + gap), top + i / cols * (h + gap), w, h};
}

// A tile: a coloured badge with a picture, and its name in large letters below.
static void tile(Gfx& g, const Button& b, const char* name, bool main) {
  Entry e = entry(name);
  uint32_t fill = main ? kGold : kPanel, c = main ? kInk : e.c;
  if (main) { type::panel(g, b.x, b.y, b.w, b.h, corner(g), fill, mix(fill, 0x000000u, 38), kBg, 0, 2); g.drawFastHLine(b.x + corner(g), b.y, b.w - 2 * corner(g), mix(fill, 0xFFFFFFu, 40)); }
  else card(g, b.x, b.y, b.w, b.h, corner(g), fill, kBg, mix(fill, e.c, 34));
  if (b.h < 58 && !main) {  // side by side
    int is = b.w < 110 ? 14 : iconM(g), chip = std::min(b.h - 10, is + (b.w < 110 ? 8 : 10));
    uint32_t under = mix(kPanel, e.c, 26);
    type::box(g, b.x + 5, b.y + (b.h - chip) / 2, chip, chip, chip * 3 / 10, under, fill);
    type::icon(g, e.i, b.x + 5 + chip / 2, b.y + b.h / 2, is, mix(e.c, 0xFFFFFFu, 18), under);
    int x = b.x + chip + 10, w = b.x + b.w - x - 2;
    ink(g, label(g), kText, fill);
    if (int(g.textWidth(name)) > w) g.setFont(body(g));
    if (int(g.textWidth(name)) > w) g.setFont(tiny(g));
    if (int(g.textWidth(name)) > w && strchr(name, ' ')) wrapped(g, name, x, b.y + b.h / 2 - g.fontHeight(), w, b.y + b.h);
    else fitString(g, name, x, b.y + (b.h - g.fontHeight()) / 2, w);
    return;
  }
  ink(g, label(g), main ? kInk : kText, fill);
  bool two = g.textWidth(name) > b.w - 8 && strchr(name, ' ');
  int th = g.fontHeight() * (two ? 2 : 1), room = b.h - th - 13;
  int is = room >= iconL(g) + 12 ? iconL(g) : iconM(g), chip = std::min(is + (is == iconL(g) ? 14 : 10), room), y = b.y + (b.h - chip - 3 - th) / 2;
  uint32_t under = main ? mix(kGold, 0xFFFFFFu, 28) : mix(kPanel, e.c, 26);
  type::box(g, b.x + (b.w - chip) / 2, y, chip, chip, chip * 3 / 10, under, fill);
  type::icon(g, e.i, b.x + b.w / 2, y + chip / 2, is, main ? kInk : mix(c, 0xFFFFFFu, 18), under);
  ink(g, label(g), main ? kInk : kText, fill);
  g.setTextDatum(top_center);
  if (two) wrapped(g, name, b.x + b.w / 2, y + chip + 3, b.w - 8, b.y + b.h);
  else g.drawString(name, b.x + b.w / 2, y + chip + 3);
  g.setTextDatum(top_left);
}

static void closeKnob(Gfx& g) {
  int s = headHeight(g) - 14, x = g.width() - margin(g) - s;
  type::box(g, x, 4, s, s, 8, kRaise, kBg);
  type::icon(g, Icon::Close, x + s / 2, 4 + s / 2, iconM(g), kText, kRaise);
}

void menu(Gfx& g, const char* head, const char* note, const char* const* labels, int count) {
  int W = g.width(), m = margin(g);
  bool tiles = count >= 5;
  g.startWrite();
  g.fillScreen(kBg);
  static const struct { const char* s; Icon i; } heads[] = {{"Play date?", Icon::Friends}, {"Memory card", Icon::Bin}, {"Power off?", Icon::Power}, {"Remove it?", Icon::Bin}, {"What to clear?", Icon::Bin}, {"Open the portal?", Icon::Phone}, {"Guarding", Icon::Shield}, {"Update me", Icon::Download}, {"Tools", Icon::Wrench}, {"Settings", Icon::Gear}, {"Play", Icon::Game}, {"Games", Icon::Game}, {"Sound", Icon::Loud}};
  Icon hi = tiles ? Icon::Shield : Icon::Info;
  for (auto& k : heads) if (!strcmp(k.s, head)) hi = k.i;
  header(g, head, hi, "", tiles ? hi == Icon::Shield ? kGreen : kTeal : kGold);
  if (count == kMainMenu || count == kPlayMenu) {
    closeKnob(g);
  } else if (tiles && W > 300) { ink(g, tiny(g), kDim); g.setTextDatum(middle_right); g.drawString("Still listening", W - m, headHeight(g) / 2 - 2); g.setTextDatum(top_left); }
  if (!tiles) {  // as large as there is room for
    const int top = headHeight(g) + 4, end = menuButton(g, count, 0).y - 2;
    const type::Font* const fonts[] = {&type::Body24, &type::Body18, body(g)};
    for (auto* f : fonts) { ink(g, f, kText); if (f == body(g) || wrapped(g, note, 0, 0, W - 2 * m, 10000, false) <= end - top) break; }
    wrapped(g, note, m, top, W - 2 * m, end);
  }
  for (int i = 0; i < count; i++) {
    Button b = menuButton(g, count, i);
    bool sweep = count == kMainMenu && !i, main = !tiles && !i && (count > 2 || !strcmp(labels[0], "Launch portal") || !strcmp(head, "Play date?"));
    if (tiles && i < (count == kMainMenu ? 7 : count == kPlayMenu ? 10 : count - 1) && !(sweep && b.w > 2 * b.h)) tile(g, b, labels[i], sweep);
    else pill(g, b.x, b.y, b.w, b.h, labels[i], entry(labels[i]).i, main || sweep ? kGold : kRaise, main || sweep ? kInk : kText, kBg);
  }
  g.endWrite();
}

int menuHit(Gfx& g, int count, int x, int y) {
  if ((count == kMainMenu || count == kPlayMenu) && y < headHeight(g) - 4) return x > g.width() - margin(g) - headHeight(g) ? -2 : -1;
  for (int i = 0; i < count; i++) {
    Button b = menuButton(g, count, i);
    if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) { press(g, b); return i; }
  }
  return -1;
}

static int rowHeight(Gfx& g) { return big(g) ? 53 : 39; }
int listRows(Gfx& g) { return std::min<int>(8, (listFoot(g) - listTop(g)) / rowHeight(g)); }

// A small button beside the heading.
static Button actionBox(Gfx& g) { int w = big(g) ? 110 : 78, h = headHeight(g) - (big(g) ? 14 : 10); return {ActAllow, "", g.width() - margin(g) - w, 3, w, h}; }

void list(Gfx& g, const char* head, const MenuRow* rows, int count, const char* empty, const char* right, int page, int pages, const char* action, bool full) {
  int W = g.width(), H = g.height(), m = margin(g);
  // Without full, only the rows that changed are drawn again, so a live list doesn't flicker.
  static uint32_t was[8], frame = 0;
  uint32_t f = fnv1a(head, strlen(head)) + uint32_t(count) * 31 + uint32_t(page) * 1009 + uint32_t(pages) * 7919 + (right ? right[0] : 0);
  if (action) f += fnv1a(action, strlen(action));
  if (f != frame || !count) full = true;
  frame = f;
  static const struct { const char* s; Icon i; } heads[] = {{"Nearby", Icon::Eye}, {"Hunt", Icon::Hunt}, {"My " PET, CAT_DOG(Icon::Cat, Icon::Paw)}, {"Missions", Icon::Missions}, {"Board", Icon::Chip}, {"Bluetooth", Icon::Bluetooth}, {"Other Bluetooth", Icon::Bluetooth}, {"Look-alikes", Icon::Bluetooth}, {"On your WiFi", Icon::Router}, {"WiFi check", Icon::Router}, {"Device", Icon::Chip}, {"WiFi networks", Icon::Wifi}, {"Cameras", Icon::Camera}, {"Learn", Icon::Learn}, {"Badges", Icon::Trophy}, {"Log", Icon::Log}, {"Saved devices", Icon::Saved}, {"All clear", Icon::Shield}, {"Worth a look", Icon::ShieldAlert}, {"Hackers", Icon::ShieldAlert}, {"Flipper Zeros", Icon::Chip}, {"Skimmer parts", Icon::CreditCard}, {"Suspicious gadgets", Icon::Wrench}};
  Icon hi = Icon::Pin;
  for (auto& k : heads) if (!strcmp(k.s, head)) hi = k.i;
  g.startWrite();
  char at[12] = "";
  if (full) {
  g.fillScreen(kBg);
  if (pages > 1) snprintf(at, sizeof(at), "%d/%d", page % 1000, pages % 1000);
  Button top = actionBox(g);
  header(g, head, hi, at, hi == Icon::Shield ? kGreen : kGold, action ? top.w + 8 : 0);
  if (action) pill(g, top.x, top.y, top.w, top.h, action, !strcmp(action, "Clear") ? Icon::Bin : !strcmp(action, "Stop") ? Icon::Close : Icon::Next, kRaise, kText, kBg);
  }
  int rh = rowHeight(g), y = listTop(g), bl = body(g)->line(), tl = tiny(g)->line();
  if (!count) {
    type::icon(g, Icon::Shield, W / 2, H * 38 / 100, iconL(g), kDim, kBg);
    ink(g, body(g), kDim);
    g.setTextDatum(top_center);
    wrapped(g, empty, W / 2, H * 38 / 100 + iconL(g), W - 4 * m, listFoot(g));
    g.setTextDatum(top_left);
  }
  for (int i = 0; i < count; i++, y += rh) {
    const MenuRow& r = rows[i];
    uint32_t h = fnv1a(&r, sizeof(r));
    if (!full && i < 8 && was[i] == h) continue;
    if (i < 8) was[i] = h;
    if (!full) g.fillRect(0, y, W, rh - 1, kBg);
    if (i) g.drawFastHLine(m + (r.icon != Icon::None ? iconM(g) + 9 : 0), y - 1, W - 2 * m - (r.icon != Icon::None ? iconM(g) + 9 : 0), mix(kBg, kRaise, 80));
    int x = m, ty = y + (rh - bl - tl) / 2 - 1;
    uint32_t tone = r.tone == Tone::Good ? kGreen : r.tone == Tone::Look ? kGold : r.tone == Tone::Bad ? kCoral : kDim;
    if (r.icon != Icon::None) { type::icon(g, r.icon, x + iconM(g) / 2, y + rh / 2 - 1, iconM(g), r.hue ? r.hue : r.tone == Tone::Look || r.tone == Tone::Bad ? tone : kTeal, kBg); x += iconM(g) + 9; }
    int rw = 0;
    if (r.right[0]) {
      g.setFont(tiny(g));
      int pw = std::max<int>(g.textWidth(r.right) + 14, tl + 8), ph = tl + 5, px = W - m - pw, py = y + (rh - ph) / 2 - 1;
      uint32_t fill = mix(kBg, tone, 24);
      type::box(g, px, py, pw, ph, ph / 2, fill, kBg);
      ink(g, tiny(g), tone == kDim ? kText : tone, fill);
      g.setTextDatum(middle_center);
      g.drawString(r.right, px + pw / 2, py + ph / 2);
      g.setTextDatum(top_left);
      rw = pw + 8;
    }
    ink(g, body(g), kText);
    fitString(g, r.left, x, ty, W - m - x - rw);
    ink(g, tiny(g), kDim);
    fitString(g, r.under, x, ty + bl - (r.bar >= 0 ? 1 : 0), W - m - x - rw);
    if (r.bar >= 0) bar(g, x, y + rh - 5, W - m - x, 4, r.bar, r.hue ? r.hue : tone == kDim ? kTeal : tone);
  }
  if (full) footer(g, "Back", right);
  g.endWrite();
}

ListHit listHit(Gfx& g, int x, int y, int& row, const char* action) {
  if (Button b = actionBox(g); action && x >= b.x - 4 && y < headHeight(g)) { press(g, b); return ListHit::Action; }
  if (y >= listFoot(g)) return x < g.width() / 2 ? ListHit::Back : ListHit::More;
  if (y < listTop(g)) return ListHit::None;
  row = (y - listTop(g)) / rowHeight(g);
  return row < listRows(g) ? ListHit::Row : ListHit::None;
}

// ---- the bug hunt ----

static Button gameBox(Gfx& g, int i) {
  int W = g.width(), m = margin(g), gap = big(g) ? 8 : 5, top = headHeight(g) + 2, foot = listFoot(g);
  int w = (W - 2 * m - 2 * gap) / 3, h = (foot - top - 2 * gap) / 3;
  return {ActAllow, "", m + i % 3 * (w + gap), top + i / 3 * (h + gap), w, h};
}
void game(Gfx& g, const Game& v, uint32_t now, int flash, bool good, bool full) {
  static const Icon kThing[] = {Icon::Wifi, Icon::Pin, Icon::Camera, Icon::CreditCard, Icon::Phone, Icon::Chip, Icon::Message, Icon::Download, Icon::Key};
  static int8_t shown[Game::kBoxes];
  static int score, shields, left;
  static bool tinted[Game::kBoxes];
  int W = g.width(), m = margin(g), hh = headHeight(g);
  g.startWrite();
  if (full) {
    g.fillScreen(kBg);
    footer(g, "Stop", nullptr);
    memset(shown, 0x7F, sizeof(shown));
    score = shields = left = -1;
  }
  if (score != v.score()) {
    score = v.score();
    char s[16];
    snprintf(s, sizeof(s), "%d", score);
    g.fillRect(m, 0, W / 2 - m, hh - 8, kBg);
    type::icon(g, Icon::Star, m + iconM(g) / 2, (hh - 8) / 2 + 1, iconM(g), kGold, kBg);
    ink(g, title(g), kText);
    g.drawString(s, m + iconM(g) + 7, (hh - 8 - g.fontHeight()) / 2 + 1);
  }
  if (shields != v.shields()) {
    shields = v.shields();
    for (int i = 0; i < Game::kShields; i++) type::icon(g, Icon::Shield, W - m - iconM(g) / 2 - i * (iconM(g) + 5), (hh - 8) / 2 + 1, iconM(g), i < shields ? kGreen : kRaise, kBg);
  }
  int pct = v.percentLeft(now);
  if (left != pct) { left = pct; bar(g, m, hh - 8, W - 2 * m, 5, pct, pct > 20 ? kViolet : kCoral); }
  for (int i = 0; i < Game::kBoxes; i++) {
    const GameItem* it = v.at(i);
    int id = i == flash ? (good ? 100 : 101) : it ? v.id(i) : -1;
    bool tint = it && v.coloured();
    if (shown[i] == id && (id < 0 || id >= 100 || tinted[i] == tint)) continue;
    shown[i] = int8_t(id); tinted[i] = tint;
    Button b = gameBox(g, i);
    if (i == flash) {
      uint32_t c = good ? kGreen : kCoral, fill = mix(kPanel, c, 45);
      card(g, b.x, b.y, b.w, b.h, corner(g), fill, kBg, c);
      type::icon(g, good ? Icon::Check : Icon::Close, b.x + b.w / 2, b.y + b.h / 2, iconL(g), 0xFFFFFFu, fill);
      continue;
    }
    uint32_t fill = it ? kRaise : mix(kBg, kPanel, 55);
    card(g, b.x, b.y, b.w, b.h, corner(g), fill, kBg, it ? mix(kRaise, kViolet, 70) : 0);
    if (!it) continue;
    uint32_t c = !tint ? 0xC9B8FFu : it->threat ? kCoral : kTeal;
    int is = b.h >= 54 ? iconL(g) : iconM(g), th = tiny(g)->line(), y = b.y + (b.h - is - th - 3) / 2;
    type::icon(g, kThing[int(it->thing)], b.x + b.w / 2, y + is / 2, is, c, fill);
    ink(g, tiny(g), kText, fill);
    g.setTextDatum(top_center);
    g.drawString(it->name, b.x + b.w / 2, y + is + 3);
    g.setTextDatum(top_left);
  }
  g.endWrite();
}
int gameHit(Gfx& g, int x, int y) {
  // The lowest boxes reach down to the Stop button, which only counts when it is clearly the one meant.
  for (int i = 0; i < Game::kBoxes; i++) { Button b = gameBox(g, i); if (x >= b.x - 2 && x < b.x + b.w + 3 && y >= b.y - 2 && y < b.y + b.h + (i >= 6 ? 14 : 3)) return i; }
  if (y >= listFoot(g) + 12) return -2;
  return -1;
}

// ---- hero tools ----

void bars(Gfx& g, const char* head, Icon icon, const Bar* b, int count, bool upright, const char* note, bool full) {
  int W = g.width(), H = g.height(), m = margin(g), foot = listFoot(g), top = headHeight(g) + 2;
  g.startWrite();
  if (full) { g.fillScreen(kBg); header(g, head, icon); footer(g, "Back", nullptr); }
  g.setFont(body(g));
  int nh = 2 * g.fontHeight() + (W > H ? 2 : g.fontHeight()), end = foot - nh - 4, most = 1;
  for (int i = 0; i < count; i++) most = std::max(most, b[i].value);
  char s[12];
  int th = tiny(g)->line();
  if (upright) {
    int h = end - top - 2 * th - 4;
    for (int i = 0; i < count; i++) {
      int x = m + (W - 2 * m) * i / count, w = m + (W - 2 * m) * (i + 1) / count - x, q = b[i].value ? std::max(6, h * b[i].value / most) : 4, mid = x + w / 2, bw = std::max(6, w - (big(g) ? 8 : 5));
      g.fillRect(x, top, w, th + h, kBg);
      type::box(g, mid - bw / 2, top + th + h - q, bw, q, std::min(4, q / 2), b[i].value ? b[i].colour : kRaise, kBg);
      g.setTextDatum(top_center);
      ink(g, tiny(g), kText);
      snprintf(s, sizeof(s), "%d", b[i].value);
      if (b[i].value) g.drawString(s, mid, top + h - q);
      ink(g, tiny(g), b[i].colour);
      g.drawString(b[i].label, mid, top + th + h + 3);
    }
  } else if (W > H) {  // the word, its bar and the number on one line
    int rh = (end - top) / count, bh = big(g) ? 14 : 10, x = m + (big(g) ? 190 : 144), w = W - m - (big(g) ? 34 : 24) - x;
    for (int i = 0; i < count; i++) {
      int y = top + i * rh + (rh - th) / 2, by = top + i * rh + (rh - bh) / 2;
      g.fillRect(W - m - 24, y, 24 + m, th, kBg);
      g.setTextDatum(top_left);
      ink(g, tiny(g), kText);
      g.drawString(b[i].label, m, y);
      g.setTextDatum(top_right);
      snprintf(s, sizeof(s), "%d", b[i].value);
      ink(g, tiny(g), b[i].colour);
      g.drawString(s, W - m, y);
      type::box(g, x, by, w, bh, bh / 2, kPanel, kBg);
      if (b[i].value) type::box(g, x, by, std::max(bh, w * b[i].value / most), bh, bh / 2, b[i].colour, kPanel);
    }
  } else {
    int rh = (end - top) / count, bh = big(g) ? 10 : 7;
    for (int i = 0; i < count; i++) {
      int y = top + i * rh;
      g.fillRect(0, y, W, th, kBg);
      g.setTextDatum(top_left);
      ink(g, tiny(g), kText);
      g.drawString(b[i].label, m, y);
      g.setTextDatum(top_right);
      snprintf(s, sizeof(s), "%d", b[i].value);
      ink(g, tiny(g), b[i].colour);
      g.drawString(s, W - m, y);
      type::box(g, m, y + th + 1, W - 2 * m, bh, bh / 2, kRaise, kBg);
      if (b[i].value) type::box(g, m, y + th + 1, std::max(bh, (W - 2 * m) * b[i].value / most), bh, bh / 2, b[i].colour, kRaise);
    }
  }
  g.setTextDatum(top_left);
  g.fillRect(0, foot - nh, W, nh, kBg);
  ink(g, body(g), kDim);
  wrapped(g, note, m, foot - nh, W - 2 * m, foot);
  g.endWrite();
}

// ---- lessons ----

// The biggest letters that fit, for easy reading.
static int readable(Gfx& g, const char* s, int x, int y, int w, int maxY) {
  static const type::Font* const fonts[] = {&type::Body24, &type::Body18, &type::Body14, &type::Body11};
  for (auto* f : fonts) {
    g.setFont(f);
    if (y + wrapped(g, s, x, 0, w, 10000, false) <= maxY || f == fonts[3]) return wrapped(g, s, x, y, w, maxY);
  }
  return y;
}

void lesson(Gfx& g, const char* head, const char* part, const char* text, int page, int pages, const char* next) {
  int W = g.width(), m = margin(g), y = headHeight(g);
  g.startWrite();
  g.fillScreen(kBg);
  header(g, head, Icon::Learn);
  int gap = 4, sw = (W - 2 * m - gap * (pages - 1)) / pages;
  for (int i = 0; i < pages; i++) type::box(g, m + i * (sw + gap), y, sw, 5, 2, i < page ? kGold : kRaise, kBg);
  y += 12;
  ink(g, label(g), kGold);
  g.drawString(part, m, y);
  y += g.fontHeight() + 4;
  ink(g, body(g), kText);
  readable(g, text, m, y, W - 2 * m, listFoot(g) - 2);
  footer(g, "Back", next);
  g.endWrite();
}

static Button quizBox(Gfx& g, int i) {
  int W = g.width(), H = g.height(), m = margin(g), top = H * 43 / 100, gap = 6, h = (H - top - m + gap) / 3 - gap;
  Button b = {};
  b.x = m; b.w = W - 2 * m; b.h = h; b.y = top + i * (h + gap);
  return b;
}
void quiz(Gfx& g, const char* head, const char* question, const char* const answers[3]) {
  int W = g.width(), H = g.height(), m = margin(g);
  g.startWrite();
  g.fillScreen(kBg);
  header(g, head, Icon::Trophy);
  closeKnob(g);
  ink(g, body(g), kText);
  readable(g, question, m, headHeight(g) + 1, W - 2 * m, H * 43 / 100 - 1);
  for (int i = 0; i < 3; i++) {
    Button b = quizBox(g, i);
    card(g, b.x, b.y, b.w, b.h, corner(g), kPanel, kBg);
    int s = std::min(b.h - 12, big(g) ? 36 : 26);
    type::box(g, b.x + 8, b.y + (b.h - s) / 2, s, s, s / 2, kTeal, kPanel);
    char letter[2] = {char('A' + i), 0};
    ink(g, label(g), kInk, kTeal);
    g.setTextDatum(middle_center);
    g.drawString(letter, b.x + 8 + s / 2, b.y + b.h / 2);
    g.setTextDatum(top_left);
    ink(g, label(g), kText, kPanel);
    if (g.textWidth(answers[i]) > b.w - s - 28) g.setFont(body(g));
    fitString(g, answers[i], b.x + s + 18, b.y + (b.h - g.fontHeight()) / 2, b.w - s - 24);
  }
  g.endWrite();
}
int quizHit(Gfx& g, int x, int y) {
  if (y < headHeight(g) - 4) return x > g.width() - margin(g) - headHeight(g) ? -2 : -1;
  for (int i = 0; i < 3; i++) { Button b = quizBox(g, i); if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) { press(g, b); return i; } }
  return -1;
}

// ---- sweep and radar ----

void sweeping(Gfx& g, const char* const* steps, int count, int at, int percent, const art::Look& look, bool full) {
  int W = g.width(), H = g.height(), m = margin(g), foot = listFoot(g);
  bool wide = W > H, b = big(g);
  int r = wide ? H * 25 / 100 : H * 13 / 100, bh = b ? 14 : 10, by = foot - bh - 8;
  static int shown = -1;
  g.startWrite();
  if (full) {
    g.fillScreen(kBg);
    header(g, "Full sweep", Icon::Sweep);
    int y = headHeight(g) + 4;
    art::hero(g, wide ? W - r - m : W / 2, wide ? headHeight(g) + r : y + r - 4, r, look, kBg);
    if (!wide) y += 2 * r;
    int is = iconS(g), w = (wide ? W - 2 * r - 3 * m : W - 2 * m) - is - 9;
    for (int i = 0; i < count; i++) {
      type::icon(g, i < at ? Icon::Check : i == at ? Icon::Next : Icon::More, m + is / 2, y + body(g)->line() / 2, is, i < at ? kGreen : i == at ? kGold : kDim, kBg);
      ink(g, body(g), i == at ? kText : kDim);
      y = wrapped(g, steps[i], m + is + 9, y, w, by) + (wide ? 5 : 3);
    }
    footer(g, "Stop", nullptr);
    shown = -1;
  }
  if (shown != percent) {
    int pw = b ? 52 : 38;
    bar(g, m, by, W - 2 * m - pw, bh, percent, kGold);
    char s[8];
    snprintf(s, sizeof(s), "%d%%", percent);
    ink(g, body(g), kText);
    g.fillRect(W - m - pw + 4, by + bh / 2 - g.fontHeight() / 2, pw, g.fontHeight(), kBg);
    g.setTextDatum(middle_right);
    g.drawString(s, W - m, by + bh / 2);
    g.setTextDatum(top_left);
    shown = percent;
  }
  g.endWrite();
}

struct DialPlan { int cx, cy, r; };
static DialPlan dialPlan(Gfx& g) {
  int W = g.width(), H = g.height(), foot = listFoot(g), r = W > H ? foot / 2 - 5 : std::min(W * 40 / 100, H * 23 / 100);
  return W > H ? DialPlan{r + 6, foot / 2, r} : DialPlan{W / 2, headHeight(g) + r, r};
}
static void blipAt(const Blip& b, int cx, int cy, int r, int& x, int& y) {
  // -35 dBm is touching, -95 is the edge.
  int far = std::max(9, std::min(95, (-35 - b.rssi) * 100 / 60)) * r / 100;
  x = cx + int(cosf(b.angle) * float(far)); y = cy + int(sinf(b.angle) * float(far));
}
int radarHit(Gfx& g, const Blip* b, int count, int x, int y) {
  DialPlan p = dialPlan(g);
  int best = -1, least = big(g) ? 26 : 20;
  for (int i = 0; i < count; i++) {
    int bx, by;
    blipAt(b[i], p.cx, p.cy, p.r, bx, by);
    int d = int(sqrtf(float((bx - x) * (bx - x) + (by - y) * (by - y)))) + (b[i].group < 5 ? 0 : 8);
    if (d < least) { least = d; best = i; }
  }
  return best;
}

// The dial is drawn off the screen a strip at a time in its own 256 colours, so the beam can turn without flicker and with little memory.
static LGFX_Sprite* strip = nullptr;
static constexpr int kStrip = 16, kSweep = 40;                      // rows in a strip, shades in the beam's tail
static int stripAt = 0;
static float beamNow = 0;
void radarDone() { delete strip; strip = nullptr; }
enum : uint8_t { PenBg, PenFace, PenLine, PenTick, PenText, PenBeam, PenDot = 8, PenGlow = 16, PenFade = 32 };  // then kSweep shades

static void drawDial(Gfx& d, int cx, int cy, int r, const Blip* b, int count, float beam) {
  auto c = [](int i) { return i; };
  d.fillRect(0, 0, d.width(), d.height(), c(PenBg));
  d.fillCircle(cx, cy, r, c(PenFace));
  int in = r - (r > 90 ? 12 : 9), top = -cy, end = d.height() - cy;  // which rows show, seen from the middle
  for (int i = 0; i < kSweep; i++) {
    float a = beam - float(kSweep - i) * 0.032f, e = a + 0.042f;
    int x1 = int(cosf(a) * float(in)), y1 = int(sinf(a) * float(in)), x2 = int(cosf(e) * float(in)), y2 = int(sinf(e) * float(in));
    if (std::max({0, y1, y2}) < top || std::min({0, y1, y2}) > end) continue;
    d.fillTriangle(cx, cy, cx + x1, cy + y1, cx + x2, cy + y2, c(PenFade + i));
  }
  for (int i = 1; i <= 3; i++) d.drawCircle(cx, cy, in * i / 3, c(PenLine));
  d.drawFastHLine(cx - in, cy, 2 * in, c(PenLine)); d.drawFastVLine(cx, cy - in, 2 * in, c(PenLine));
  d.drawCircle(cx, cy, r, c(PenTick)); d.drawCircle(cx, cy, in, c(PenTick));
  for (int i = 0; i < 72; i++) {
    float a = float(i) * 0.0872665f, q = float(r - 1), p = float(i % 6 ? r - 4 : in + 2);
    int y = int(sinf(a) * q);
    if (y < top - 12 || y > end + 12) continue;
    d.drawLine(cx + int(cosf(a) * p), cy + int(sinf(a) * p), cx + int(cosf(a) * q), cy + y, c(i % 6 ? PenLine : PenTick));
  }
  for (int k = 0; k < 2; k++) d.drawLine(cx, cy, cx + int(cosf(beam + float(k) * 0.008f) * float(in)), cy + int(sinf(beam + float(k) * 0.008f) * float(in)), c(PenBeam));
  int size = std::max(5, r / 15);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < count; i++) {  // the important ones on top
    bool main = b[i].group < 5;
    if (main != (pass == 1)) continue;
    int x, y;
    blipAt(b[i], cx, cy, in, x, y);
    if (y + size + 5 < 0 || y - size - 5 > d.height()) continue;
    // A blip shines when the beam has just passed it, as on a real radar.
    float behind = fmodf(beam - b[i].angle + 12.5664f, 6.28318f);
    int q = main ? size : size * 2 / 3, glow = behind < 1.2f ? 4 : 2;
    d.fillCircle(x, y, q + glow, c(PenGlow + b[i].group));
    d.fillCircle(x, y, q, c(PenDot + b[i].group));
    if (b[i].calm) d.fillCircle(x, y, q - 2, c(PenFace));
    else if (main || behind < 0.5f) d.fillCircle(x - q / 3, y - q / 3, std::max(1, q / 4), c(PenText));
  }
  d.fillCircle(cx, cy, 5, c(PenTick)); d.fillCircle(cx, cy, 3, c(PenText));
}

void radar(Gfx& g, const Blip* b, int count, const char* const* names, const uint32_t* colours, int groups, float beam, bool full) {
  int W = g.width(), H = g.height(), foot = listFoot(g), m = margin(g);
  bool wide = W > H;
  DialPlan p = dialPlan(g);
  int r = p.r, cx = p.cx, cy = p.cy;
  g.startWrite();
  static int last[7];
  int n[7] = {0};
  for (int i = 0; i < count; i++) n[b[i].group]++;
  if (full) {
    g.fillScreen(kBg);
    footer(g, "Back", nullptr);
    int x = wide ? cx + r + m : m;
    g.setTextDatum(top_left);
    if (wide) { ink(g, title(g), kText); g.drawString("Radar", x, 8); } else header(g, "Radar", Icon::Radar);
  }
  // The key, with how many of each. Redrawn only when a number changes.
  if (full || memcmp(n, last, sizeof(n))) {
    memcpy(last, n, sizeof(n));
    ink(g, tiny(g), kText);
    int lh = g.fontHeight() + (big(g) ? 5 : 2), x = wide ? cx + r + m : m, y = wide ? 10 + title(g)->line() : cy + r + 8, cols = wide ? 1 : 2, w = wide ? W - x - m : (W - 3 * m) / 2;
    for (int i = 0; i < groups; i++) {
      int px = x + (i % cols) * (w + m), py = y + i / cols * lh;
      if (py + lh > foot) break;
      g.fillRect(px, py, w, lh, kBg);
      type::box(g, px, py + g.fontHeight() / 2 - 5, 10, 10, 5, n[i] ? colours[i] : kRaise, kBg);
      g.setTextColor(n[i] ? kText : 0x64727Fu, kBg);
      fitString(g, names[i], px + 15, py, w - 35);
      char s[8];
      snprintf(s, sizeof(s), "%d", n[i]);
      g.setTextDatum(top_right);
      g.drawString(s, px + w, py);
      g.setTextDatum(top_left);
    }
    y += (groups + cols - 1) / cols * lh + 3;
    g.setTextColor(kDim, kBg);
    if (full) wrapped(g, wide ? "Tap a dot to hunt" : "Tap a dot to hunt it. Middle is closest.", x, y, W - x - m, foot);
  }
  if (!strip) {
    strip = new LGFX_Sprite();
    strip->setColorDepth(8);
    if (!strip->createSprite(2 * r + 1, kStrip) || !strip->createPalette()) radarDone();
    if (strip) {
      const uint32_t neon = kTeal, face = mix(kBg, neon, 7);
      auto pen = [&](int i, uint32_t c) { strip->setPaletteColor(size_t(i), c); };
      pen(PenBg, kBg); pen(PenFace, face); pen(PenLine, mix(face, neon, 30)); pen(PenTick, mix(face, neon, 75)); pen(PenText, 0xFFFFFFu); pen(PenBeam, mix(neon, 0xFFFFFFu, 45));
      for (int i = 0; i < 7; i++) { pen(PenDot + i, mix(colours[i], 0xFFFFFFu, 12)); pen(PenGlow + i, mix(face, colours[i], 42)); }
      for (int i = 0; i < kSweep; i++) pen(PenFade + i, mix(face, neon, i * i * 58 / (kSweep * kSweep)));
    }
    stripAt = 0;
  }
  // One strip each time, so that listening goes on. A whole turn of the picture uses one place of the beam.
  for (int k = 0; strip && k < (full ? 1000 : 2); k++) {
    if (!stripAt) beamNow = beam;
    drawDial(*strip, r, r - stripAt, r, b, count, beamNow);
    int rows = std::min(kStrip, 2 * r + 1 - stripAt);
    g.setClipRect(cx - r, cy - r + stripAt, 2 * r + 1, rows);
    strip->pushSprite(static_cast<LovyanGFX*>(&g), cx - r, cy - r + stripAt);
    g.clearClipRect();
    stripAt += kStrip;
    if (stripAt > 2 * r) { stripAt = 0; if (full) break; }
  }
  g.endWrite();
}

}  // namespace ui
