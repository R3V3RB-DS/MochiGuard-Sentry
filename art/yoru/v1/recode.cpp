// The last step for a clip on its way to the card: g++ -O3 -march=native -fopenmp -o /tmp/recode recode.cpp; recode OUT files...
// Takes what encode.cpp made, finds the shortest way through each row, and keeps bands of 16 rows that come back only once. Nothing
// changes in the pictures. The layout it writes is in src/core/stage.h.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
typedef uint8_t u8;
static bool opaque(const string& p) { auto n = p.substr(p.rfind('/') + 1); return n.rfind("bg_", 0) == 0 || n.rfind("sp_", 0) == 0; }
static vector<u8> readAll(const string& p) { FILE* f = fopen(p.c_str(), "rb"); vector<u8> b; if (!f) return b; fseek(f, 0, SEEK_END); b.resize(size_t(ftell(f))); fseek(f, 0, SEEK_SET); if (fread(b.data(), 1, b.size(), f) != b.size()) b.clear(); fclose(f); return b; }
struct Clip { int v[8]; vector<u8> pal; vector<vector<u8>> pic; };
static bool decode(const vector<u8>& b, bool op, Clip& c) {
  if (b.size() < 32) return false;
  memcpy(c.v, b.data(), 32);
  int w = c.v[2], h = c.v[3], n = c.v[4], k = c.v[6];
  c.pal.assign(b.begin() + 32, b.begin() + 32 + 484 * k);
  const u8 *d = b.data() + 32 + 484 * k, *end = b.data() + b.size();
  for (int i = 0; i < n; i++) {
    size_t len = d[0] | d[1] << 8 | d[2] << 16; const u8* e = d + 3 + len; d += 5 + 2 * ((h + 15) / 16);
    vector<u8> im(size_t(w) * h), ab(w);
    for (int y = 0; y < h; y++) {
      if (y % 16 == 0) fill(ab.begin(), ab.end(), op ? 0 : 255);
      if (*d++ != 255) d++;
      for (int x = 0; x < w;) { int o = *d++; if (o == 0x3F) break; if (o < 0x40) x += o + 1; else if (o < 0x80) { memcpy(&ab[x], d, o - 0x3F); d += o - 0x3F; x += o - 0x3F; } else { memset(&ab[x], *d++, o - 0x7E); x += o - 0x7E; } }
      memcpy(&im[size_t(y) * w], ab.data(), w);
    }
    if (d != e || d > end) return false;
    c.pic.push_back(move(im));
  }
  return true;
}
// The other way round, as the board does it
static bool check(const vector<u8>& all, bool op, const Clip& c) {
  const int w = c.v[2], h = c.v[3], n = c.v[4], nb = (h + 15) / 16; const u8 *d = all.data() + 32 + c.pal.size(), *p = d;
  for (int i = 0; i < n; i++) {
    const uint32_t len = p[0] | p[1] << 8 | p[2] << 16; const u8* z = p + 5;
    for (int b = 0; b < nb; b++) { const u8* q = d + (z[b * 3] | z[b * 3 + 1] << 8 | z[b * 3 + 2] << 16); vector<u8> ab(w, op ? 0 : 255);
      for (int y = b * 16; y < min(h, b * 16 + 16); y++) {
        for (int x = 0; x < w;) { int o = *q++; if (o == 0x7F) break; if (o < 0x40) { x += o >> 2; for (int m = 0; m <= (o & 3); m++) ab[x++] = *q++; } else if (o < 0x7F) x += o - 0x3F; else if (o < 0xC0) { for (int m = 0; m < o - 0x7F; m++) ab[x++] = *q++; } else { memset(&ab[x], *q++, o - 0xBE); x += o - 0xBE; } if (x > w) return false; }
        if (memcmp(ab.data(), &c.pic[i][size_t(y) * w], w)) return false; } }
    p += 3 + len; }
  return p == all.data() + all.size();
}
int main(int c, char** a) {
  const string out = a[1]; long was = 0, is = 0; int bad = 0;
  #pragma omp parallel for schedule(dynamic) reduction(+:was,is,bad)
  for (int f = 2; f < c; f++) {
    const bool op = opaque(a[f]); auto b = readAll(a[f]); Clip q;
    if (!decode(b, op, q)) { fprintf(stderr, "damaged: %s\n", a[f]); bad++; continue; }
    const int w = q.v[2], h = q.v[3], n = q.v[4], nb = (h + 15) / 16;
    vector<int> cost(w + 1), to(w), kind(w);
    // The cheapest way to the end of a row, from the right. In 1/16 bytes, so that fewer steps win a tie.
    auto rowOf = [&](const u8* r, const u8* ab, vector<u8>& o) {
      cost[w] = 0; int same = 0; bool tail = true;
      for (int x = w - 1; x >= 0; x--) {
        const bool s = r[x] == ab[x]; same = s ? same + 1 : 0; tail = tail && s;
        int best = 1 << 30, t = 0, kd = 0;
        auto tryIt = [&](int z, int m, int k) { if (z < best) { best = z; t = x + m; kd = k; } };
        if (tail) tryIt(17, w - x, 0);
        for (int m = 1; m <= min(same, 63); m++) tryIt(cost[x + m] + 17, m, 1);
        for (int m = 0; m <= min(same, 15); m++) for (int l = 1; l <= 4 && x + m + l <= w; l++) tryIt(cost[x + m + l] + 17 + 16 * l, m + l, 4 + l - 1);
        for (int m = 5; m <= min(64, w - x); m++) tryIt(cost[x + m] + 17 + 16 * m, m, 2);
        for (int m = 2; m <= 65 && x + m <= w && r[x] == r[x + m - 1]; m++) tryIt(cost[x + m] + 33, m, 3);
        cost[x] = best; to[x] = t; kind[x] = kd;
      }
      for (int x = 0; x < w; x = to[x]) { const int t = to[x], m = t - x, k = kind[x];
        if (k == 0) { o.push_back(0x7F); break; }
        if (k == 1) o.push_back(u8(0x3F + m));
        else if (k == 2) { o.push_back(u8(0x7F + m)); o.insert(o.end(), r + x, r + t); }
        else if (k == 3) { o.push_back(u8(0xBE + m)); o.push_back(r[x]); }
        else { const int l = k - 3; o.push_back(u8((m - l) << 2 | (l - 1))); o.insert(o.end(), r + t - l, r + t); } }
    };
    vector<u8> res, none(w, op ? 0 : 255); unordered_map<string, uint32_t> known;
    for (int i = 0; i < n; i++) {
      const size_t at = res.size(); res.resize(at + 5 + 3 * nb); uint32_t moved = 0;
      const auto &now = q.pic[i], &old = q.pic[(i + n - 1) % n];
      for (int g = 0; g < nb; g++) {  // the columns that changed, for every four rows
        u8 e[8] = {255, 0, 255, 0, 255, 0, 255, 0};
        for (int y = g * 16; y < min(h, g * 16 + 16); y++) for (int x = 0; x < w; x++) if (now[size_t(y) * w + x] != old[size_t(y) * w + x]) { u8* z = e + (y % 16 / 4) * 2; z[0] = min<u8>(z[0], u8(x)); z[1] = max<u8>(z[1], u8(x)); moved |= 1u << g; }
        if (moved >> g & 1) res.insert(res.end(), e, e + 8);
      }
      for (int g = 0; g < nb; g++) {
        const u8* from = &now[size_t(g) * 16 * w]; const int rows = min(16, h - g * 16);
        string key(reinterpret_cast<const char*>(from), size_t(rows) * w); key += char(rows);
        auto k = known.find(key); uint32_t where = uint32_t(res.size());
        if (k != known.end()) where = k->second;
        else { known[key] = where; for (int y = 0; y < rows; y++) rowOf(from + y * w, y ? from + (y - 1) * w : none.data(), res); }
        u8* z = &res[at + 5 + size_t(g) * 3]; z[0] = u8(where); z[1] = u8(where >> 8); z[2] = u8(where >> 16);
      }
      const size_t len = res.size() - at - 3; res[at] = u8(len); res[at + 1] = u8(len >> 8); res[at + 2] = u8(len >> 16); res[at + 3] = u8(moved); res[at + 4] = u8(moved >> 8);
    }
    q.v[7] = int(res.size());
    vector<u8> all(32); memcpy(all.data(), q.v, 32); all.insert(all.end(), q.pal.begin(), q.pal.end()); all.insert(all.end(), res.begin(), res.end());
    if (res.size() >> 24 || !check(all, op, q)) { fprintf(stderr, "wrong: %s\n", a[f]); bad++; continue; }
    was += long(b.size()); is += long(all.size());
    if (out != "-") { string p = a[f]; p = out + "/" + p.substr(p.rfind('/') + 1); FILE* g = fopen(p.c_str(), "wb"); if (!g || fwrite(all.data(), 1, all.size(), g) != all.size()) { bad++; } if (g) fclose(g); }
  }
  printf("%d clips, %ld bytes, was %ld, %.1f%%, %d bad\n", c - 2, is, was, was ? 100. * double(is) / double(was) : 0., bad);
  return bad != 0;
}
