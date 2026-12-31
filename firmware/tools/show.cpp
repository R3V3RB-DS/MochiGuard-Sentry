// Puts one picture together on a computer, from a real card file, with the same code as the board.
// g++ -std=c++17 -O2 -o /tmp/show tools/show.cpp src/core/stage.cpp && /tmp/show FILE OUT.ppm NUMBER:COAT:PICTURE[:DX:DY:FLIP] ...
// NUMBER is in hexadecimal, from src/core/art.h. Also checks that drawing only what changed gives the same as drawing it all.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
#include "../src/core/stage.h"
using namespace mc;
struct File : Pack::Source { FILE* f; long reads = 0, bytes = 0; bool read(uint32_t s, void* to, int n) override { reads++; bytes += n * 512; fseek(f, long(s) * 512, SEEK_SET); size_t k = fread(to, 1, size_t(n) * 512, f); return k > 0; } };
struct Out : Stage::Canvas { std::vector<uint16_t> px = std::vector<uint16_t>(240 * 252, 0xF81F); long sent = 0; void line(int x, int y, int n, const uint16_t* p) override { if (x < 0 || y < 0 || x + n > 240 || y >= 252) abort(); memcpy(&px[size_t(y * 240 + x)], p, size_t(n) * 2); sent += n; } };
int main(int c, char** v) {
  File f; f.f = fopen(v[1], "rb"); Pack p;
  if (!f.f || !p.open(f)) { puts("no pack"); return 1; }
  std::vector<std::unique_ptr<Layer>> l; std::vector<std::unique_ptr<uint8_t[]>> mem; Stage s; Out o;
  std::vector<int> at;
  for (int i = 3; i < c; i++) {
    unsigned id; int coat = 0, pic = 0, dx = 0, dy = 0, flip = 0; sscanf(v[i], "%x:%d:%d:%d:%d:%d", &id, &coat, &pic, &dx, &dy, &flip);
    uint32_t sec = p.find(id); if (!sec) { printf("not there: %x\n", id); return 1; }
    mem.emplace_back(new uint8_t[1024]); l.emplace_back(new Layer(mem.back().get(), 2));
    if (!l.back()->open(f, sec, coat, Tint(), pic)) { printf("cannot open %x\n", id); return 1; }
    l.back()->put(dx, dy, flip); s.layer[i - 3] = l.back().get(); at.push_back(0);
  }
  auto draw = [&](Out& to) { s.begin(); Stage::Step q; while ((q = s.step(to)) == Stage::Step::More) {} return q == Stage::Step::Done; };
  s.all(); if (!draw(o)) { puts("failed"); return 1; }
  FILE* w = fopen(v[2], "wb"); fprintf(w, "P6\n240 252\n255\n"); for (uint16_t x : o.px) { fputc((x >> 11) * 255 / 31, w); fputc((x >> 5 & 63) * 255 / 63, w); fputc((x & 31) * 255 / 31, w); } fclose(w);
  long b0 = f.bytes, s0 = o.sent, r0 = f.reads; int n = 60;
  for (int k = 0; k < n; k++) {
    for (size_t i = 0; i < l.size(); i++) if (!l[i]->next(k % (i + 1) ? 0 : 1 + (k % 7 == 3))) { puts("next failed"); return 1; }
    if (!draw(o)) { puts("failed later"); return 1; }
    if (k % 5 == 0) { Out t; s.all(); for (auto& q : l) q->next(0); if (!draw(t)) return 1; if (t.px != o.px) { printf("picture %d is not the same\n", k); return 1; } }
  }
  printf("ok: %ld bytes in %ld reads and %ld pixels a picture\n", (f.bytes - b0) / n, (f.reads - r0) / n, (o.sent - s0) / n);
}
