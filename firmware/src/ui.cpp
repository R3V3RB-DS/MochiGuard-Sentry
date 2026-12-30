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

// One palette for every screen.
static constexpr uint32_t kBg = 0x0C1020u, kPanel = 0x222B50u, kRaise = 0x3A4678u, kSky = 0x5AB4FFu, kPink = 0xFF7BB0u, kText = 0xF7F4FFu, kDim = 0xB0B9D8u, kBlue = 0x4F8DFFu, kViolet = 0xA86BFFu, kGold = 0xF2AE45u, kTeal = 0x5CF2E0u,
                          kRed = 0xC4161Cu, kAmber = 0xA85F00u, kGreen = 0x3DD68Cu, kCoral = 0xFF6B5Eu, kDarkRed = 0x6E0B10u, kDarkAmber = 0x5C3400u, kInk = 0x1A1206u;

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
struct HomePlan { bool wide; int px, py, crop, rows, x, y, w, foot; };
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
  return p;
}
void homePicture(Gfx& g, int& x, int& y, int& crop, int& rows) { HomePlan p = homePlan(g); x = p.px; y = p.py; crop = p.crop; rows = p.rows; }

static Button tileBox(Gfx& g, int count, int i) {
  HomePlan p = homePlan(g);
  if (p.wide) { int top = p.y + 21, h = (p.rows - 24 - 55) / count; return {ActAllow, "", p.x + 3, top + i * h, p.w - 6, h - 3}; }
  int w = 240 / count;
  return {ActAllow, "", p.x + i * w + 1, p.foot + 3, w - 2, 24};
}
int homeTile(Gfx& g, bool joined, int x, int y) {
  int count = joined ? 6 : 5;
  for (int i = 0; i < count; i++) {
    Button b = tileBox(g, count, i);
    if (x >= b.x - 2 && x < b.x + b.w + 2 && y >= b.y - 3 && y < b.y + b.h + 3) return !joined && i >= 3 ? i + 1 : i;
  }
  return -1;
}
bool homeHeroHit(Gfx& g, int x, int y) { HomePlan p = homePlan(g); return x >= p.px && x < p.px + 240 && y >= p.py && y < p.py + p.rows; }

void home(Gfx& g, const Home& v, bool full) {
  HomePlan p = homePlan(g);
  g.startWrite();
  if (full) g.fillScreen(kBg);
  uint32_t state = v.wifiOk ? kGreen : kGold;
  const type::Font* f = p.wide && p.w < 100 ? &type::Body14 : label(g);
  ink(g, f, state);
  g.setTextDatum(top_left);
  if (!full) g.fillRect(p.x, p.y, p.wide ? p.w : 130, 18, kBg);
  type::icon(g, v.wifiOk ? Icon::Shield : Icon::Wifi, p.x + 9, p.y + 9, 14, state, kBg);
  g.drawString(v.wifiOk ? "On guard" : "Watching", p.x + 18, p.y + 9 - g.fontHeight() / 2);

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

// What this test version measures: four short texts, and which clip is playing.
void homeTest(Gfx& g, const char* const text[4], const char* clip) {
  HomePlan p = homePlan(g);
  g.startWrite();
  g.setTextDatum(top_left);
  ink(g, &type::Body11, kDim);
  if (p.wide) {
    int y = p.py + p.rows - 54;
    g.fillRect(p.x, y, p.w, 54, kBg);
    for (int i = 0; i < 4; i++) fitString(g, text[i], p.x + 5, y + i * 13, p.w - 6);
  } else {
    char all[96];
    snprintf(all, sizeof(all), "%s \xC2\xB7 %s \xC2\xB7 %s \xC2\xB7 %s", text[0], text[1], text[2], text[3]);
    g.fillRect(p.px, p.foot + 29, 240, 15, kBg);
    fitString(g, all, p.px + std::max<int>(0, (240 - g.textWidth(all)) / 2), p.foot + 29, 240);
    g.fillRect(p.px + 130, p.y, 110, 18, kBg);
    ink(g, &type::Body14, kDim);
    int w = std::min<int>(108, g.textWidth(clip));
    fitString(g, clip, p.px + 238 - w, p.y + 9 - g.fontHeight() / 2, 109);
  }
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
  snprintf(s, sizeof(s), PRODUCT_NAME " Sentry V1  \xC2\xB7  test %d", version - 17);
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
    {ActHunt, "Hunt it"}, {ActSnooze, "Snooze"}, {ActLearn, "Learn"}};
  int n = 0;
  for (auto& o : all) if ((a & o.act) && n < 4) { out[n].action = o.act; out[n].label = o.label; n++; }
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
    Icon ic = b[i].action == ActBlock ? Icon::Shield : b[i].action == ActAllow ? Icon::Check : b[i].action == ActAllowAll || b[i].action == ActSnooze ? Icon::Mute : b[i].action == ActHunt ? Icon::Hunt : Icon::Learn;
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

void hunt(Gfx& g, const Hunt& v, bool full) {
  int W = g.width(), H = g.height(), m = margin(g);
  static char lastWord[20], lastLine[48];
  g.startWrite();
  if (full) {
    g.fillScreen(kBg);
    header(g, "Fox hunt", Icon::Hunt);
    ink(g, body(g), kDim);
    fitString(g, v.name, m, headHeight(g), W - 2 * m);
    footer(g, "Stop", nullptr);
    lastWord[0] = lastLine[0] = 0;
  }
  bool heard = v.rssi != 0 && v.silentSec < 20;
  int pct = heard ? std::max(3, std::min(100, (v.rssi + 95) * 100 / 60)) : 0;  // -95 far, -35 touching
  const char* word = !heard ? (v.silentSec < 60 ? "Listening\xE2\x80\xA6" : "Can't hear it") : pct > 80 ? "Right here!" : pct > 60 ? "Hot" : pct > 35 ? "Warm" : "Cold";
  uint32_t col = !heard ? kDim : pct > 60 ? kCoral : pct > 35 ? kGold : 0x6CB8FFu;
  char s[48];
  if (heard) snprintf(s, sizeof(s), "%d dBm  \xC2\xB7  %s", v.rssi, v.trend > 0 ? "getting warmer" : v.trend < 0 ? "getting colder" : "steady");
  else if (v.silentSec < 60) snprintf(s, sizeof(s), "Walk around slowly");
  else if (v.onWifi) snprintf(s, sizeof(s), W > H ? "Asleep, or on 5 GHz where I can't hear" : "Asleep, or on 5 GHz WiFi");
  else snprintf(s, sizeof(s), W > H ? "Lost it: out of range or new address" : "Out of range or new address");
  if (heard && v.trail) {  // the tracking tool also guesses the distance
    float d = powf(10, float(-59 - v.rssi) / 25);
    char at[12];
    if (d < 1) snprintf(at, sizeof(at), "under 1 m"); else snprintf(at, sizeof(at), "~%u m", unsigned(std::min(99, int(d + 0.5f))) % 100u);
    snprintf(s, sizeof(s), "%s  \xC2\xB7  %s", at, v.trend > 0 ? "getting warmer" : v.trend < 0 ? "getting colder" : "steady");
  }
  // A ring of lights that fills as it gets closer, with the word in the middle.
  bool wide = W > H, b = big(g);
  int foot = listFoot(g), top = headHeight(g) + body(g)->line() + 2, bh = v.trail ? (b ? 70 : wide ? 62 : 46) : (b ? 54 : 38);
  int by = foot - bh - 8, under = 2 * body(g)->line() + 4;
  int r = wide ? (foot - top) / 2 - 6 : std::min(W * 34 / 100, (by - top - under) / 2 - 8);
  int cx = wide ? m + r + 6 : W / 2, cy = wide ? (top + foot) / 2 : top + r + 5;
  int bx = wide ? cx + r + 18 : m, tw = wide ? W - bx - m : W - 2 * m, ty = wide ? top + 4 : cy + r + 10;
  static constexpr int kLights = 30;
  static int ringLit = -1;
  if (full) ringLit = -1;
  int on = (pct * kLights + 50) / 100, dot = b ? 6 : 4;
  for (int i = 0; i < kLights; i++) {
    bool now = i < on;
    if (ringLit >= 0 && now == (i < ringLit)) continue;
    float a = (float(i) + 0.5f) * 5.0f / kLights + 2.21f;  // open at the bottom
    uint32_t c = i < 11 ? mix(0x6CB8FFu, kGold, i * 9) : mix(kGold, kCoral, std::min(100, (i - 11) * 9));
    int px = cx + int(cosf(a) * float(r)), py = cy + int(sinf(a) * float(r));
    type::box(g, px - dot, py - dot, 2 * dot, 2 * dot, dot, now ? c : kRaise, kBg);
  }
  ringLit = on;
  if (strcmp(word, lastWord)) {
    snprintf(lastWord, sizeof(lastWord), "%s", word);
    int in = r - dot - 3;
    const type::Font* wf = &type::Head30;
    ink(g, wf, col);
    if (g.textWidth(word) > 2 * in - 6) g.setFont(wf = &type::Head21);
    if (g.textWidth(word) > 2 * in - 6) g.setFont(wf = &type::Head16);
    if (g.textWidth(word) > 2 * in - 6) g.setFont(wf = &type::Body11);
    g.fillRect(cx - in, cy - 18, 2 * in, 36, kBg);
    g.setTextDatum(top_center);
    g.drawString(word, cx, cy - wf->line() / 2);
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
      g.drawString(s, bx, ty);
      ink(g, body(g), v.trend > 0 ? kCoral : v.trend < 0 ? 0x6CB8FFu : kDim);
      g.drawString(dot2 + 6, bx, ty + label(g)->line());
    } else {
      if (!wide) g.setTextDatum(top_center);
      wrapped(g, s, wide ? bx : cx, ty, tw, ty + under);
    }
    g.setTextDatum(top_left);
  }
  if (v.trail) {  // where the signal has been, newest on the right
    int n = v.trailLen, x0 = bx, x1 = bx + tw;
    for (int i = 0; i < n; i++) {
      int x = x0 + (x1 - x0) * i / n, w = x0 + (x1 - x0) * (i + 1) / n - x, q = v.trail[i] ? std::max(4, std::min(100, (v.trail[i] + 95) * 100 / 60)) : 0;
      int h = q ? std::max(3, bh * q / 100) : 2;
      g.fillRect(x, by, w, bh - h, kBg);
      g.fillRect(x, by + bh - h, w > 2 ? w - 1 : w, h, !q ? kRaise : q < 35 ? 0x6CB8FFu : q < 60 ? kGold : kCoral);
    }
    g.endWrite();
    return;
  }
  g.endWrite();
}

// ---- menus and lists ----

// Every entry has its own picture and colour, the same wherever it shows up.
struct Entry { const char* s; Icon i; uint32_t c; };
static const Entry kEntries[] = {
  {"Full sweep", Icon::Sweep, kGold}, {"Nearby", Icon::Pin, kSky}, {"Tools", Icon::Wrench, kTeal}, {"Test", Icon::Game, kPink}, {"Heroes", Icon::Star, kViolet}, {"Play", Icon::Game, kPink}, {"Learn", Icon::Learn, kGreen}, {"Log", Icon::Log, kGold},
  {"Settings", Icon::Gear, kDim}, {"Close", Icon::Close, kDim}, {"Back", Icon::Back, kDim},
  {"Portal", Icon::Phone, kSky}, {"Saved", Icon::Saved, kGreen}, {"Update", Icon::Download, kTeal}, {"Rotate", Icon::Rotate, kViolet}, {"Grown-ups", Icon::Key, kGold}, {"Power off", Icon::Power, kCoral},
  {"Radar", Icon::Radar, kTeal}, {"Channel map", Icon::Wifi, kSky}, {"Bluetooth mix", Icon::Bluetooth, kViolet}, {"Badges", Icon::Trophy, kGold},
  {"Launch portal", Icon::Phone, 0}, {"Yes, power off", Icon::Power, 0}, {"No, stay on guard", Icon::Shield, 0}, {"Yes, remove", Icon::Bin, 0}, {"No, keep it", Icon::Close, 0},
  {"Hunt it", Icon::Hunt, 0}, {"Allow", Icon::Check, 0}, {"Remove", Icon::Bin, 0}, {"Log and devices", Icon::Bin, 0}, {"Log only", Icon::Log, 0}, {"Keep all", Icon::Close, 0}};
static Entry entry(const char* s) {
  for (auto& k : kEntries) if (!strcmp(k.s, s)) return k;
  return {s, Icon::None, kTeal};
}

// The main menu has nine entries: a full sweep that stands out, six tiles, and two buttons at the bottom.
static constexpr int kMainMenu = 9;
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
  if (count == kMainMenu) {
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

void menu(Gfx& g, const char* head, const char* note, const char* const* labels, int count) {
  int W = g.width(), m = margin(g);
  bool tiles = count >= 5;
  g.startWrite();
  g.fillScreen(kBg);
  static const struct { const char* s; Icon i; } heads[] = {{"Power off?", Icon::Power}, {"Remove it?", Icon::Bin}, {"What to clear?", Icon::Bin}, {"Open the portal?", Icon::Phone}, {"Grown-ups", Icon::Key}, {"Update me", Icon::Download}, {"Hero tools", Icon::Wrench}, {"Settings", Icon::Gear}};
  Icon hi = tiles ? Icon::Shield : Icon::Info;
  for (auto& k : heads) if (!strcmp(k.s, head)) hi = k.i;
  header(g, head, hi, "", tiles ? hi == Icon::Shield ? kGreen : kTeal : kGold);
  if (tiles && (W > 300 || count == kMainMenu)) { ink(g, tiny(g), kDim); g.setTextDatum(middle_right); g.drawString("Still on guard", W - m, headHeight(g) / 2 - 2); g.setTextDatum(top_left); }
  if (!tiles) { ink(g, body(g), kDim); wrapped(g, note, m, headHeight(g) + 4, W - 2 * m, menuButton(g, count, 0).y - 2); }
  for (int i = 0; i < count; i++) {
    Button b = menuButton(g, count, i);
    bool sweep = count == kMainMenu && !i, main = !tiles && !i && (count > 2 || !strcmp(labels[0], "Launch portal"));
    if (tiles && i < (count == kMainMenu ? 7 : count - 1) && !(sweep && b.w > 2 * b.h)) tile(g, b, labels[i], sweep);
    else pill(g, b.x, b.y, b.w, b.h, labels[i], entry(labels[i]).i, main || sweep ? kGold : kRaise, main || sweep ? kInk : kText, kBg);
  }
  g.endWrite();
}

int menuHit(Gfx& g, int count, int x, int y) {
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

void list(Gfx& g, const char* head, const MenuRow* rows, int count, const char* empty, const char* right, int page, int pages, const char* action) {
  int W = g.width(), H = g.height(), m = margin(g);
  static const struct { const char* s; Icon i; } heads[] = {{"Nearby", Icon::Pin}, {"Bluetooth", Icon::Bluetooth}, {"Other Bluetooth", Icon::Bluetooth}, {"Look-alikes", Icon::Bluetooth}, {"On your WiFi", Icon::Router}, {"WiFi networks", Icon::Wifi}, {"Cameras", Icon::Camera}, {"Learn", Icon::Learn}, {"Badges", Icon::Trophy}, {"Log", Icon::Log}, {"Saved devices", Icon::Saved}, {"All clear", Icon::Shield}, {"Worth a look", Icon::ShieldAlert}, {"Hackers", Icon::ShieldAlert}, {"Flipper Zeros", Icon::Chip}, {"Skimmer parts", Icon::CreditCard}, {"Suspicious gadgets", Icon::Wrench}};
  Icon hi = Icon::Pin;
  for (auto& k : heads) if (!strcmp(k.s, head)) hi = k.i;
  g.startWrite();
  g.fillScreen(kBg);
  char at[12] = "";
  if (pages > 1) snprintf(at, sizeof(at), "%d/%d", page % 1000, pages % 1000);
  Button top = actionBox(g);
  header(g, head, hi, at, hi == Icon::Shield ? kGreen : kGold, action ? top.w + 8 : 0);
  if (action) pill(g, top.x, top.y, top.w, top.h, action, Icon::Bin, kRaise, kText, kBg);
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
    if (i) g.drawFastHLine(m + (r.icon != Icon::None ? iconM(g) + 9 : 0), y - 1, W - 2 * m - (r.icon != Icon::None ? iconM(g) + 9 : 0), mix(kBg, kRaise, 80));
    int x = m, ty = y + (rh - bl - tl) / 2 - 1;
    uint32_t tone = r.tone == Tone::Good ? kGreen : r.tone == Tone::Look ? kGold : r.tone == Tone::Bad ? kCoral : kDim;
    if (r.icon != Icon::None) { type::icon(g, r.icon, x + iconM(g) / 2, y + rh / 2 - 1, iconM(g), r.tone == Tone::Look || r.tone == Tone::Bad ? tone : kTeal, kBg); x += iconM(g) + 9; }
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
    fitString(g, r.under, x, ty + bl, W - m - x - rw);
  }
  footer(g, "Back", right);
  g.endWrite();
}

ListHit listHit(Gfx& g, int x, int y, int& row, const char* action) {
  if (Button b = actionBox(g); action && x >= b.x - 4 && y < headHeight(g)) { press(g, b); return ListHit::Action; }
  if (y >= listFoot(g)) return x < g.width() / 2 ? ListHit::Back : ListHit::More;
  if (y < listTop(g)) return ListHit::None;
  row = (y - listTop(g)) / rowHeight(g);
  return row < listRows(g) ? ListHit::Row : ListHit::None;
}

// ---- heroes ----

void heroCard(Gfx& g, const HeroCard& c) {
  int W = g.width(), H = g.height(), m = margin(g), foot = listFoot(g);
  bool wide = W > H, b = big(g);
  g.startWrite();
  g.fillScreen(kBg);
  int r = wide ? std::min(foot * 47 / 100, W * 23 / 100) : H * 17 / 100;
  int cx = wide ? r + 3 : W / 2, cy = wide ? foot / 2 : r + 3;
  art::hero(g, cx, cy, r, c.look, kBg);
  int x = wide ? cx + r + m : m, w = W - x - m, y = wide ? (b ? 14 : 8) : cy + r + 3;
  g.setTextDatum(top_left);
  ink(g, title(g), kGold);
  int hh = g.fontHeight();
  if (g.textWidth(c.head) > w) { g.setFont(label(g)); if (g.textWidth(c.head) > w) g.setFont(body(g)); }
  g.drawString(c.head, x, y + (hh - g.fontHeight()) / 2);
  y += hh + 1;
  ink(g, body(g), kText);
  if (g.textWidth(c.remark) > w) g.setFont(tiny(g));
  y = wrapped(g, c.remark, x, y, w, y + 2 * g.fontHeight()) + (b ? 8 : 5);
  bar(g, x, y, w, b ? 12 : 8, c.percent, kGreen);
  y += (b ? 12 : 8) + 4;
  char s[64];
  if (c.next) snprintf(s, sizeof(s), "%u of %u points", unsigned(c.points), unsigned(c.next));
  else snprintf(s, sizeof(s), "Fully grown, %u points", unsigned(c.points));
  ink(g, tiny(g), kDim);
  g.drawString(s, x, y);
  y += g.fontHeight() + 1;
  g.setTextColor(kTeal, kBg);
  if (c.unlock[0]) y = wrapped(g, c.unlock, x, y, w, y + 2 * g.fontHeight());
  // Skills, five steps each.
  static const Icon icons[] = {Icon::Wifi, Icon::Bluetooth, Icon::Pin};
  int rh = std::min(b ? 34 : 24, (foot - y - 4) / 3), pip = b ? 16 : 10, px = W - m - 5 * (pip + 3) + 3;
  y = foot - 3 * rh - 1;
  for (int i = 0; i < 3 && rh >= 14; i++, y += rh) {
    bool best = i == c.best;
    type::icon(g, icons[i], x + iconS(g) / 2, y + rh / 2, iconS(g), best ? kGold : kTeal, kBg);
    ink(g, tiny(g), best ? kGold : kText);
    g.drawString(Team::skillName(Skill(i)), x + iconS(g) + 6, y + (rh - g.fontHeight()) / 2);
    for (int k = 0; k < 5; k++) type::box(g, px + k * (pip + 3), y + rh / 2 - 4, pip, 8, 4, k < c.skill[i] ? (best ? kGold : kTeal) : kRaise, kBg);
  }
  int bw = (W - 3 * m) / 2, fy = foot + 4, fh = H - fy - 6;
  pill(g, m, fy, bw, fh, "Back", Icon::Back, kRaise, kText, kBg);
  pill(g, W - m - bw, fy, bw, fh, c.foot, Icon::Star, c.star ? kGold : kRaise, c.star ? kInk : kText, kBg);
  g.endWrite();
}

void growing(Gfx& g, const art::Look& from, const art::Look& to, int step) {
  int W = g.width(), H = g.height(), r = std::min(W, H) * 32 / 100, cx = W / 2, cy = H * 44 / 100;
  static const uint32_t kRings[] = {0x7CF5D0u, 0xFFC93Cu, 0xFF8FB3u};
  g.startWrite();
  if (!step) {
    g.fillScreen(kBg);
    ink(g, title(g), kGold);
    g.setTextDatum(middle_center);
    char s[40];
    bool same = from.hero == to.hero;
    if (to.hero == Hero::Eclipse && !same) snprintf(s, sizeof(s), "Three become one!");
    else snprintf(s, sizeof(s), same ? "%s is evolving!" : "%s is on guard!", Team::heroName(to.hero));
    if (g.textWidth(s) > W - 8) g.setFont(label(g));
    g.drawString(s, cx, H * 91 / 100);
    g.setTextDatum(top_left);
  }
  art::Look l = step + 1 == kGrowSteps || step % 2 ? to : from;
  l.mood = Mood::Happy;
  l.frame = uint8_t(step);
  // The hero's picture is square and wipes the middle of the rings, so clear the last rings and draw them all again on top.
  auto rings = [&](int s, bool clear) {
    int out = r + 2 + s * 2;
    for (int k = 0; k < 3 && out - k * 6 > r; k++) {
      uint32_t c = clear ? kBg : mix(kRings[(s + k) % 3], kBg, k * 35);
      for (int i = 0; i < 2; i++) g.drawCircle(cx, cy, out - k * 6 + i, c);
    }
    for (int i = 0; i < 12; i++) {
      float a = float(i) * 0.5236f + float(s) * 0.26f;
      g.fillCircle(cx + int(cosf(a) * float(out + 6)), cy + int(sinf(a) * float(out + 6)), 2, clear ? kBg : kRings[s % 3]);
    }
  };
  if (step) rings(step - 1, true);
  art::hero(g, cx, cy, r, l, kBg);
  rings(step, false);
  g.endWrite();
}

static Button pickBox(Gfx& g, int count, bool back, int i) {
  int W = g.width(), H = g.height(), top = headHeight(g), m = margin(g), gap = 6, end = back ? listFoot(g) - 3 : H - m;
  Button b = {};
  if (W > H) { b.w = (W - 2 * m - (count - 1) * gap) / count; b.h = end - top; b.x = m + i * (b.w + gap); b.y = top; }
  else { b.w = W - 2 * m; b.h = (end - top - (count - 1) * gap) / count; b.x = m; b.y = top + i * (b.h + gap); }
  return b;
}

void pick(Gfx& g, const char* head, const PickCard* cards, int count, bool back) {
  int W = g.width(), H = g.height();
  bool wide = W > H;
  g.startWrite();
  g.fillScreen(kBg);
  header(g, head, Icon::Star);
  for (int i = 0; i < count; i++) {
    const PickCard& c = cards[i];
    Button b = pickBox(g, count, back, i);
    uint32_t fill = c.on ? kRaise : kPanel;
    uint32_t edge = c.on ? kGold : mix(kPanel, 0x9FB2FFu, 24);
    int e = c.on ? 2 : 1;
    type::panel(g, b.x, b.y, b.w, b.h, corner(g), fill, edge, kBg, e, 0);
    int text = body(g)->line() + tiny(g)->line(), r = wide ? std::min(b.w / 2 - 3, (b.h - text - 12) / 2) : std::min(b.h / 2 - 4, b.w / 4), up = b.y + (b.h - 2 * r - text - 4) / 2;
    art::hero(g, wide ? b.x + b.w / 2 : b.x + r + 6, wide ? up + r : b.y + b.h / 2, r, c.look, fill);
    int tx = wide ? b.x + b.w / 2 : b.x + 2 * r + 16, ty = wide ? up + 2 * r + 4 : b.y + (b.h - text) / 2;
    g.setTextDatum(wide ? top_center : top_left);
    ink(g, body(g), c.look.shadow ? kDim : kText, fill);
    if (g.textWidth(c.name) > b.w - 6) g.setFont(tiny(g));
    g.drawString(c.name, tx, ty);
    ink(g, tiny(g), c.look.shadow ? kDim : c.on ? kGold : kTeal, fill);
    g.drawString(c.tag, tx, ty + body(g)->line());
    g.setTextDatum(top_left);
  }
  if (back) footer(g, "Back", nullptr);
  g.endWrite();
}
int pickHit(Gfx& g, int count, bool back, int x, int y) {
  if (back && y >= listFoot(g)) return -2;
  for (int i = 0; i < count; i++) { Button b = pickBox(g, count, back, i); if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i; }
  return -1;
}

// ---- playing ----


struct RoomPlan { int cx, cy, r, sx, sy, sw, sh; Button b[3]; };
static RoomPlan roomPlan(Gfx& g) {
  int W = g.width(), H = g.height(), m = margin(g), foot = listFoot(g);
  bool wide = W > H, b = big(g);
  RoomPlan p = {};
  int bh = b ? 52 : 38, gap = b ? 10 : 7;
  p.sh = 2 * body(g)->line() + 16;
  if (wide) {
    p.r = std::min((foot - 16) / 2, W * (b ? 18 : 21) / 100); p.cx = m + (b ? 30 : 16) + p.r; p.cy = foot / 2 + 4;
    p.sx = p.cx + p.r + (b ? 40 : 24); p.sw = W - p.sx - m; p.sy = 8;
    p.sh += body(g)->line();
    int top = p.sy + p.sh + gap, h = std::min(bh, (foot - top - 2 * gap) / 3);
    for (int i = 0; i < 3; i++) p.b[i] = {ActAllow, "", p.sx, top + i * (h + gap), p.sw, h};
  } else {
    p.sx = m; p.sy = 8; p.sw = W - 2 * m;
    int by = foot - bh - 4, top = p.sy + p.sh + 14;
    p.r = std::min((by - bh - gap - top - 6) / 2, W * 36 / 100); p.cx = W / 2; p.cy = (top + by - bh - gap) / 2;
    int w = (W - 2 * m - gap) / 2;
    p.b[0] = {ActAllow, "", m, by - bh - gap, w, bh};
    p.b[1] = {ActAllow, "", m + w + gap, by - bh - gap, w, bh};
    p.b[2] = {ActAllow, "", m, by, W - 2 * m, bh};
  }
  return p;
}

void room(Gfx& g, const Room& v, bool full) {
  static char said[64];
  RoomPlan p = roomPlan(g);
  int W = g.width(), H = g.height();
  bool wide = W > H;
  g.startWrite();
  if (full) {
    g.fillScreen(kBg);
    pill(g, p.b[0].x, p.b[0].y, p.b[0].w, p.b[0].h, "Treat", Icon::Treat, kRaise, kText, kBg);
    pill(g, p.b[1].x, p.b[1].y, p.b[1].w, p.b[1].h, "High five", Icon::Hand, kRaise, kText, kBg);
    pill(g, p.b[2].x, p.b[2].y, p.b[2].w, p.b[2].h, wide ? "Play game" : "Play a game", Icon::Game, kGold, kInk, kBg);
    footer(g, "Back", nullptr);
    said[0] = 0;
  }
  if (strcmp(said, v.says)) {
    snprintf(said, sizeof(said), "%s", v.says);
    // A speech bubble with a small tail towards the hero.
    uint32_t edge = mix(kPanel, kViolet, 60);
    card(g, p.sx, p.sy, p.sw, p.sh, corner(g), kPanel, kBg, edge);
    if (wide) for (int i = 0; i < 9; i++) { int h = i * 2 + 1; g.drawFastVLine(p.sx - 9 + i, p.sy + p.sh / 2 - i, h, kPanel); g.drawPixel(p.sx - 9 + i, p.sy + p.sh / 2 - i, edge); g.drawPixel(p.sx - 9 + i, p.sy + p.sh / 2 + i, edge); }
    else for (int i = 0; i < 9; i++) { int h = i * 2 + 1; g.drawFastHLine(p.cx - i, p.sy + p.sh + 7 - i, h, kPanel); g.drawPixel(p.cx - i, p.sy + p.sh + 7 - i, edge); g.drawPixel(p.cx + i, p.sy + p.sh + 7 - i, edge); }
    ink(g, body(g), kText, kPanel);
    int th = wrapped(g, said, 0, 0, p.sw - 12, 10000, false);
    if (th > p.sh - 6) { g.setFont(tiny(g)); th = wrapped(g, said, 0, 0, p.sw - 12, 10000, false); }
    g.setTextDatum(top_center);
    wrapped(g, said, p.sx + p.sw / 2, p.sy + std::max(3, (p.sh - th) / 2), p.sw - 12, p.sy + p.sh);
    g.setTextDatum(top_left);
  }
  // He hops, while hearts or sparks rise beside him.
  static const int8_t kHop[kBeats] = {0, -4, -7, -4, 0, -3, -5, -3, 0, 0};
  static int lastHop = 0;
  if (full) lastHop = 0;
  int hop = v.beat >= 0 && v.beat < kBeats ? kHop[v.beat] * p.r / 80 : 0;
  art::hero(g, p.cx, p.cy + hop, p.r, v.look, kBg);
  if (hop > lastHop) g.fillRect(p.cx - p.r, p.cy - p.r + lastHop, 2 * p.r, hop - lastHop, kBg);
  if (hop < lastHop) g.fillRect(p.cx - p.r, p.cy + p.r + hop, 2 * p.r, lastHop - hop, kBg);
  lastHop = hop;
  int is = p.cx - p.r >= 24 && W - p.cx - p.r >= 24 ? iconM(g) : iconS(g);
  static const uint8_t kDelay[] = {0, 1, 3, 4};
  static const uint32_t kInks[] = {0xFF7BB0u, kViolet, kGold};
  if (v.beat >= 0) for (int side = 0; side < 2; side++) {
    int x = side ? p.cx + p.r + 1 + is / 2 : p.cx - p.r - 1 - is / 2;
    int up = p.r * 6 / 10 + is / 2 + 1;
    g.fillRect(x - is / 2, p.cy - up, is, 2 * up, kBg);
    for (int i = side; i < 4 && v.beat < kBeats - 1; i += 2) {
      int t = v.beat - kDelay[i];
      if (t < 0 || t > 6) continue;
      int y = p.cy + p.r * 6 / 10 - t * p.r / 5;
      type::icon(g, v.with, x, y, is, mix(kInks[i % 3], kBg, t * 13), kBg);
    }
  }
  g.endWrite();
}
RoomHit roomHit(Gfx& g, int x, int y) {
  RoomPlan p = roomPlan(g);
  if (y >= listFoot(g)) return RoomHit::Back;
  for (int i = 0; i < 3; i++) if (x >= p.b[i].x && x < p.b[i].x + p.b[i].w && y >= p.b[i].y && y < p.b[i].y + p.b[i].h) { press(g, p.b[i]); return RoomHit(int(RoomHit::Treat) + i); }
  return x >= p.cx - p.r && x < p.cx + p.r && y >= p.cy - p.r && y < p.cy + p.r ? RoomHit::Hero : RoomHit::None;
}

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
void quiz(Gfx& g, const char* question, const char* const answers[3]) {
  int W = g.width(), H = g.height(), m = margin(g);
  g.startWrite();
  g.fillScreen(kBg);
  header(g, "Quiz time!", Icon::Trophy);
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

static LGFX_Sprite* dial = nullptr;
void radarDone() { delete dial; dial = nullptr; }

// The dial is drawn off the screen in 16 colours, so the beam can turn without flicker.
static void drawDial(Gfx& d, int cx, int cy, int r, const Blip* b, int count, float beam, const uint32_t* pen, bool sixteen) {
  // pen: 0 background, 1 face, 2 lines, 3 to 5 the beam's tail, 6 text, 7 and up the groups.
  auto c = [&](int i) { return sixteen ? uint32_t(i) : pen[i]; };
  if (sixteen) d.fillRect(0, 0, d.width(), d.height(), 0);
  auto dot = [&](int x, int y, int q, uint32_t col) { if (sixteen) d.fillCircle(x, y, q, int(col)); else d.fillCircle(x, y, q, col); };
  auto ring = [&](int q, uint32_t col) { if (sixteen) d.drawCircle(cx, cy, q, int(col)); else d.drawCircle(cx, cy, q, col); };
  dot(cx, cy, r, c(1));
  if (sixteen) for (int i = 0; i < 3; i++) for (int k = 0; k < 4; k++) {
    float a = beam - 0.75f + float(i * 4 + k) * 0.0625f, e = a + 0.075f;
    d.fillTriangle(cx, cy, cx + int(cosf(a) * float(r - 1)), cy + int(sinf(a) * float(r - 1)), cx + int(cosf(e) * float(r - 1)), cy + int(sinf(e) * float(r - 1)), 3 + i);
  }
  for (int i = 1; i <= 3; i++) ring(r * i / 3, c(2));
  if (sixteen) { d.drawFastHLine(cx - r, cy, 2 * r, 2); d.drawFastVLine(cx, cy - r, 2 * r, 2); d.drawLine(cx, cy, cx + int(cosf(beam) * float(r)), cy + int(sinf(beam) * float(r)), 6); }
  int size = std::max(3, r / 24);
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < count; i++) {  // the important ones on top
    bool main = b[i].group < 5;
    if (main != (pass == 1)) continue;
    int x, y;
    blipAt(b[i], cx, cy, r, x, y);
    if (!main) { dot(x, y, std::max(1, size - 2), c(7 + b[i].group)); continue; }
    dot(x, y, size + 3, c(0)); dot(x, y, size + 1, c(7 + b[i].group));
    if (b[i].calm) dot(x, y, size - 1, c(0));
  }
  dot(cx, cy, 3, c(6));
}

void radar(Gfx& g, const Blip* b, int count, const char* const* names, const uint32_t* colours, int groups, float beam, bool full) {
  int W = g.width(), H = g.height(), foot = listFoot(g), m = margin(g);
  bool wide = W > H;
  DialPlan p = dialPlan(g);
  int r = p.r, cx = p.cx, cy = p.cy;
  uint32_t pen[16] = {kBg, 0x151B3Au, 0x3A4690u, 0x1F2A5Cu, 0x2C3A80u, 0x3D4FAAu, kText};
  for (int i = 0; i < 7; i++) pen[7 + i] = colours[i];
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
      type::box(g, px, py + g.fontHeight() / 2 - 4, 8, 8, 4, n[i] ? colours[i] : kRaise, kBg);
      g.setTextColor(n[i] ? kText : 0x64727Fu, kBg);
      fitString(g, names[i], px + 14, py, w - 34);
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
  if (!dial) {
    bool room = true;
#ifdef ESP_PLATFORM
    room = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) > 55000;
#endif
    if (room) {
      dial = new LGFX_Sprite();
      dial->setColorDepth(4);
      if (!dial->createSprite(2 * r + 1, 2 * r + 1)) radarDone();
    }
    if (dial) for (int i = 0; i < 16; i++) dial->setPaletteColor(size_t(i), i < 14 ? pen[i] : kBg);
  }
  if (dial) {
    drawDial(*dial, r, r, r, b, count, beam, pen, true);
    dial->pushSprite(static_cast<LovyanGFX*>(&g), cx - r, cy - r);
  } else if (full) drawDial(g, cx, cy, r, b, count, beam, pen, false);  // memory is short: a still picture
  g.endWrite();
}

}  // namespace ui
